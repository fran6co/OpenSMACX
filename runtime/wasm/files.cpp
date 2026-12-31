// Files, folders and .ini files. The game writes paths as Windows does, and in any case.
#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <memory>

#include "win32.h"

static thread_local DWORD last_error;

DWORD WINAPI GetLastError() { return last_error; }

static std::string current_folder() {
    char folder[PATH_MAX];
    return getcwd(folder, sizeof folder) ? folder : "/";
}

static const std::string game_folder = current_folder();

// On Windows the program outside shows drive C: as the folder "/C:".
static bool is_drive(char letter) { return access((std::string("/") + letter + ":/").c_str(), F_OK) == 0; }

// One drive that does not exist is the CD. It shows the folder of the game, so the game finds its CD.
static char free_drive() {
    char letter = 'D';
    while (is_drive(letter)) ++letter;
    return letter;
}
static const char CdDrive = free_drive();

static std::string windows_path(const std::string &path) {
    std::string result = path.size() > 2 && path[2] == ':' ? path.substr(1) : "Z:" + path;
    std::replace(result.begin(), result.end(), '/', '\\');
    return result;
}

std::string host_path(const char *path) {
    std::string wanted = path;
    std::replace(wanted.begin(), wanted.end(), '\\', '/');
    if (wanted.size() > 1 && wanted[1] == ':') {
        const char drive = (char)toupper((unsigned char)wanted[0]);
        wanted.erase(0, 2);
        if (drive == CdDrive) wanted = game_folder + "/" + wanted;
        else if (is_drive(drive)) wanted = std::string("/") + drive + ":" + wanted;
    }
    if (access(wanted.c_str(), F_OK) == 0) return wanted;

    std::string found = wanted[0] == '/' ? "/" : "";
    for (size_t start = 0; start < wanted.size();) {
        size_t end = std::min(wanted.find('/', start), wanted.size());
        std::string part = wanted.substr(start, end - start);
        start = end + 1;
        if (part.empty()) continue;
        if (access((found + part).c_str(), F_OK) != 0) {
            if (DIR *folder = opendir(found.empty() ? "." : found.c_str())) {
                while (dirent *entry = readdir(folder)) {
                    if (strcasecmp(entry->d_name, part.c_str()) == 0) {
                        part = entry->d_name;
                        break;
                    }
                }
                closedir(folder);
            }
        }
        found += part;
        if (end < wanted.size()) found += '/';
    }
    return found;
}

bool is_folder(const std::string &path) {
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
}

static std::string folder_of(const std::string &path) {
    const size_t slash = path.rfind('/');
    return slash == std::string::npos ? "" : path.substr(0, slash + 1);
}

std::vector<std::string> list_folder(const char *pattern) {
    std::string path = host_path(pattern);
    std::string mask = path.substr(folder_of(path).size());
    std::vector<std::string> names;
    if (mask.find_first_of("*?") == std::string::npos) {
        if (access(path.c_str(), F_OK) == 0) names.push_back(mask);
        return names;
    }
    const bool no_extension = mask == "*.";
    if (mask == "*.*" || no_extension) mask = "*";
    const std::string folder_name = folder_of(path);
    if (DIR *folder = opendir(folder_name.empty() ? "." : folder_name.c_str())) {
        while (dirent *entry = readdir(folder)) {
            const std::string name = entry->d_name;
            if (no_extension && name != "." && name != ".." && name.find('.') != std::string::npos) continue;
            if (fnmatch(mask.c_str(), name.c_str(), FNM_CASEFOLD) == 0) names.push_back(name);
        }
        closedir(folder);
    }
    std::sort(names.begin(), names.end(),
              [](const std::string &a, const std::string &b) { return strcasecmp(a.c_str(), b.c_str()) < 0; });
    return names;
}

// The linker sends the calls of the game's C functions here (--wrap).
extern "C" FILE *__real_fopen(const char *path, const char *mode);
extern "C" int __real_open(const char *path, int flags, ...);
extern "C" int __real_remove(const char *path);
extern "C" int __real_rename(const char *from, const char *to);

extern "C" FILE *__wrap_fopen(const char *path, const char *mode) {
    const std::string name = host_path(path);
    if (is_folder(name)) return NULL;
    FILE *file = __real_fopen(name.c_str(), mode);
    if (file == NULL || strchr(mode, 'b') || strchr(mode, '+') || mode[0] != 'r') return file;
    // Reading as text: a line ends in "\r\n" in the file and in "\n" for the game.
    std::string text;
    for (int c; (c = getc(file)) != EOF && c != 0x1A;) {
        if (c == '\n' && !text.empty() && text.back() == '\r') text.pop_back();
        text += (char)c;
    }
    if (text.empty()) return file;
    fclose(file);
    file = fmemopen(NULL, text.size() + 1, "w+");
    if (file != NULL) {
        fwrite(text.data(), 1, text.size(), file);
        rewind(file);
        // The stream now ends behind the text, not behind the spare byte.
    }
    return file;
}

extern "C" int __wrap_open(const char *path, int flags, ...) {
    // The numbers are those of VC6.
    const int own_flags = (flags & 2 ? O_RDWR : flags & 1 ? O_WRONLY : O_RDONLY) | (flags & 0x100 ? O_CREAT : 0)
                          | (flags & 0x200 ? O_TRUNC : 0) | (flags & 8 ? O_APPEND : 0);
    return __real_open(host_path(path).c_str(), own_flags, 0666);
}

extern "C" int __wrap_remove(const char *path) { return __real_remove(host_path(path).c_str()); }

extern "C" int __wrap_rename(const char *from, const char *to) {
    const std::string target = host_path(to);
    if (access(target.c_str(), F_OK) == 0) return -1;  // Windows does not replace a file
    return __real_rename(host_path(from).c_str(), target.c_str());
}

extern "C" int _mkdir(const char *path) { return mkdir(host_path(path).c_str(), 0777); }

UINT WINAPI GetCurrentDirectoryA(UINT size, LPSTR path) {
    const std::string folder = windows_path(current_folder());
    if (folder.size() >= size) return folder.size() + 1;
    strcpy(path, folder.c_str());
    return folder.size();
}

BOOL WINAPI SetCurrentDirectoryA(LPCSTR path) { return chdir(host_path(path).c_str()) == 0; }

DWORD WINAPI GetModuleFileNameA(HMODULE, LPSTR path, DWORD size) {
    snprintf(path, size, "%s\\terranx.exe", windows_path(game_folder).c_str());
    return strlen(path);
}

UINT WINAPI GetDriveTypeA(LPCSTR path) {
    return toupper((unsigned char)path[0]) == CdDrive ? DRIVE_CDROM : DRIVE_NO_ROOT_DIR;
}

namespace {
// Closed when the last user is gone: a mapping and its view stay after the file handle.
struct Descriptor {
    const int number;
    explicit Descriptor(int number) : number(number) {}
    Descriptor(const Descriptor &) = delete;
    ~Descriptor() { close(number); }
};
struct File : Object {
    std::shared_ptr<Descriptor> descriptor;
    int number() const { return descriptor->number; }
};
struct Mapping : File {
    bool writes;
};
}  // namespace

HANDLE WINAPI CreateFileA(LPCSTR path, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD creation, DWORD, HANDLE) {
    int flags = access & GENERIC_WRITE ? O_RDWR : O_RDONLY;
    if (creation == CREATE_ALWAYS) flags |= O_CREAT | O_TRUNC;
    if (creation == CREATE_NEW) flags |= O_CREAT | O_EXCL;
    if (creation == OPEN_ALWAYS) flags |= O_CREAT;
    const int descriptor = __real_open(host_path(path).c_str(), flags | O_CLOEXEC, 0666);
    if (descriptor < 0) {
        last_error = ERROR_FILE_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    File *file = new File;
    file->descriptor = std::make_shared<Descriptor>(descriptor);
    return file;
}

DWORD WINAPI GetFileSize(HANDLE handle, LPDWORD high) {
    struct stat info;
    if (high) *high = 0;
    if (handle == INVALID_HANDLE_VALUE || fstat(((File *)handle)->number(), &info) != 0) return INVALID_FILE_SIZE;
    return info.st_size;
}

DWORD WINAPI SetFilePointer(HANDLE handle, LONG distance, LONG *, DWORD origin) {
    return lseek(((File *)handle)->number(), distance, (int)origin);
}

BOOL WINAPI SetEndOfFile(HANDLE handle) {
    const int descriptor = ((File *)handle)->number();
    return ftruncate(descriptor, lseek(descriptor, 0, SEEK_CUR)) == 0;
}

HANDLE WINAPI CreateFileMappingA(HANDLE handle, LPSECURITY_ATTRIBUTES, DWORD protection, DWORD, DWORD, LPCSTR) {
    const DWORD size = GetFileSize(handle, NULL);
    if (size == 0 || size == INVALID_FILE_SIZE) return NULL;  // Windows also refuses an empty file
    Mapping *mapping = new Mapping;
    mapping->descriptor = ((File *)handle)->descriptor;
    mapping->writes = protection != PAGE_READONLY;
    return mapping;
}

// A view is a copy of the file. What the game changes there goes to the file at the end of the view.
namespace {
struct View {
    Mapping mapping;
    std::vector<char> bytes;
};
}  // namespace
static std::map<const void *, View> views;

LPVOID WINAPI MapViewOfFile(HANDLE handle, DWORD, DWORD, DWORD, SIZE_T) {
    Mapping *mapping = (Mapping *)handle;
    struct stat info;
    if (fstat(mapping->number(), &info) != 0) return NULL;
    View view = {*mapping, std::vector<char>(info.st_size)};
    if (pread(mapping->number(), view.bytes.data(), view.bytes.size(), 0) != info.st_size) return NULL;
    void *const address = view.bytes.data();
    views[address] = std::move(view);
    return address;
}

BOOL WINAPI UnmapViewOfFile(LPCVOID view) {
    auto found = views.find(view);
    if (found == views.end()) return FALSE;
    const View &old = found->second;
    if (old.mapping.writes) pwrite(old.mapping.number(), old.bytes.data(), old.bytes.size(), 0);
    views.erase(found);
    return TRUE;
}

BOOL WINAPI CloseHandle(HANDLE handle) {
    if (handle == NULL || handle == INVALID_HANDLE_VALUE) return FALSE;
    delete (Object *)handle;
    return TRUE;
}

namespace {
struct Search : Object {
    std::string folder;
    std::vector<std::string> names;
    size_t next = 0;
};
}  // namespace

static FILETIME file_time(time_t seconds) {
    const ULONGLONG ticks = (seconds + 11644473600ULL) * 10000000;
    return {(DWORD)ticks, (DWORD)(ticks >> 32)};
}

BOOL WINAPI FindNextFileA(HANDLE handle, LPWIN32_FIND_DATAA data) {
    Search *search = (Search *)handle;
    while (search->next < search->names.size()) {
        const std::string &name = search->names[search->next++];
        struct stat info;
        if (name.size() >= sizeof data->cFileName || stat((search->folder + name).c_str(), &info) != 0) continue;
        memset(data, 0, sizeof *data);
        data->dwFileAttributes = S_ISDIR(info.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_ARCHIVE;
        data->ftCreationTime = data->ftLastWriteTime = file_time(info.st_mtime);
        data->ftLastAccessTime = file_time(info.st_atime);
        data->nFileSizeLow = info.st_size;
        strcpy(data->cFileName, name.c_str());
        return TRUE;
    }
    last_error = ERROR_NO_MORE_FILES;
    return FALSE;
}

HANDLE WINAPI FindFirstFileA(LPCSTR pattern, LPWIN32_FIND_DATAA data) {
    Search *search = new Search;
    search->folder = folder_of(host_path(pattern));
    search->names = list_folder(pattern);
    if (FindNextFileA(search, data)) return search;
    delete search;
    last_error = ERROR_FILE_NOT_FOUND;
    return INVALID_HANDLE_VALUE;
}

BOOL WINAPI FindClose(HANDLE handle) { return CloseHandle(handle); }

// .ini files

static std::vector<std::string> read_lines(const std::string &path) {
    std::vector<std::string> lines;
    if (FILE *file = __real_fopen(path.c_str(), "rb")) {
        std::string line;
        for (int c; (c = getc(file)) != EOF;) {
            if (c == '\n') {
                lines.push_back(line);
                line.clear();
            } else if (c != '\r') {
                line += (char)c;
            }
        }
        if (!line.empty()) lines.push_back(line);
        fclose(file);
    }
    return lines;
}

static std::string trimmed(const std::string &text) {
    const size_t first = text.find_first_not_of(" \t");
    return first == std::string::npos ? "" : text.substr(first, text.find_last_not_of(" \t") - first + 1);
}

// The line of the key, or -1. `end` is where a new key of the section goes, or -1 without the section.
static int find_key(const std::vector<std::string> &lines, const char *section, const char *key, int *end) {
    bool inside = false;
    *end = -1;
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string line = trimmed(lines[i]);
        if (!line.empty() && line[0] == '[') {
            if (inside) break;
            inside = strcasecmp(line.c_str(), ("[" + std::string(section) + "]").c_str()) == 0;
            if (inside) *end = i + 1;
        } else if (inside && !line.empty()) {
            *end = i + 1;
            if (strcasecmp(trimmed(line.substr(0, line.find('='))).c_str(), key) == 0) return i;
        }
    }
    return -1;
}

INT WINAPI GetPrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR otherwise, LPSTR value, UINT size,
                                      LPCSTR path) {
    std::string result = otherwise ? otherwise : "";
    const std::vector<std::string> lines = read_lines(host_path(path));
    int end;
    const int line = find_key(lines, section, key, &end);
    if (line >= 0) {
        const size_t equals = lines[line].find('=');
        result = equals == std::string::npos ? "" : trimmed(lines[line].substr(equals + 1));
        if (result.size() > 1 && result[0] == result.back() && (result[0] == '"' || result[0] == '\''))
            result = result.substr(1, result.size() - 2);
    }
    // There is no DirectDraw here. The game has a second way to draw, which it uses without it.
    if (strcasecmp(key, "DirectDraw") == 0) result = "0";
    snprintf(value, size, "%s", result.c_str());
    return strlen(value);
}

UINT WINAPI GetPrivateProfileIntA(LPCSTR section, LPCSTR key, INT otherwise, LPCSTR path) {
    char value[64];
    if (GetPrivateProfileStringA(section, key, "", value, sizeof value, path) == 0) return otherwise;
    return atoi(value);
}

BOOL WINAPI WritePrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR value, LPCSTR path) {
    const std::string name = host_path(path);
    std::vector<std::string> lines = read_lines(name);
    int end;
    const int line = find_key(lines, section, key, &end);
    const std::string text = std::string(key) + "=" + (value ? value : "");
    if (line >= 0) {
        if (value) lines[line] = text;
        else lines.erase(lines.begin() + line);
    } else if (value) {
        if (end < 0) {
            lines.push_back("[" + std::string(section) + "]");
            end = lines.size();
        }
        lines.insert(lines.begin() + end, text);
    }
    FILE *file = __real_fopen(name.c_str(), "wb");
    if (file == NULL) return FALSE;
    for (const std::string &each : lines) fprintf(file, "%s\r\n", each.c_str());
    fclose(file);
    return TRUE;
}
