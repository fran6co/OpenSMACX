// What the C library inside asks of the system: the WASI functions, preview 1. Wasmtime has its own, but there each
// thread would have its own files. Here a file has the same number inside and outside, for every thread.
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include <algorithm>
#include <chrono>
#include <map>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "bridge.h"
#include "files.h"  // of the platform

using namespace bridge;

static const int BAD_FILE = 8, NOT_SUPPORTED = 58;

static int error_number() {
    switch (errno) {
    case EACCES: return 2;
    case EAGAIN: return 6;
    case EBADF: return BAD_FILE;
    case EEXIST: return 20;
    case EINTR: return 27;
    case EINVAL: return 28;
    case EISDIR: return 31;
    case ELOOP: return 32;
    case EMFILE: return 33;
    case ENAMETOOLONG: return 37;
    case ENOENT: return 44;
    case ENOSPC: return 51;
    case ENOTDIR: return 54;
    case ENOTEMPTY: return 55;
    case EPERM: return 63;
    case EPIPE: return 64;
    case EROFS: return 69;
    case ESPIPE: return 70;
    case EXDEV: return 75;
    default: return 29;  // EIO
    }
}
static int result_of(long value) { return value < 0 ? error_number() : 0; }

// Parameters and environment: a list of positions, and the texts behind each other.
static std::vector<std::string> parameters, environment;

static int put_texts(const std::vector<std::string> &texts, In<uint32_t> list, In<char> data) {
    uint32_t *positions = list.get(texts.size());
    for (const std::string &text : texts) {
        memcpy(data.get(text.size() + 1), text.c_str(), text.size() + 1);
        *positions++ = data.place;
        data.place += (uint32_t)text.size() + 1;
    }
    return 0;
}
static int put_sizes(const std::vector<std::string> &texts, In<uint32_t> count, In<uint32_t> size) {
    *count = (uint32_t)texts.size();
    *size = 0;
    for (const std::string &text : texts) *size += (uint32_t)text.size() + 1;
    return 0;
}

static uint64_t clock_now(uint32_t clock) {
    static const clockid_t clocks[] = {CLOCK_REALTIME, CLOCK_MONOTONIC, CLOCK_PROCESS_CPUTIME_ID,
                                       CLOCK_THREAD_CPUTIME_ID};
    timespec now = {};
    clock_gettime(clocks[clock & 3], &now);
    return now.tv_sec * 1000000000ull + now.tv_nsec;
}

namespace {
struct Buffer {
    In<uint8_t> data;
    uint32_t size;
};
struct FileInfo {
    uint64_t device, inode;
    uint8_t kind, unused[7];
    uint64_t links, size, accessed, modified, changed;
};
struct FileState {
    uint8_t kind, unused;
    uint16_t flags;
    uint32_t unused_too;
    uint64_t rights, inherited_rights;
};
struct FolderEntry {
    uint64_t next, inode;
    uint32_t name_size;
    uint8_t kind, unused[3];
};
struct Subscription {
    uint64_t user_data;
    uint8_t kind, unused[7];
    uint32_t clock, unused_too;
    uint64_t time, precision;
    uint16_t absolute, unused_end[3];
};
struct WaitResult {
    uint64_t user_data;
    uint16_t error;
    uint8_t kind, unused[21];
};
static_assert(sizeof(FileInfo) == 64 && sizeof(FileState) == 24 && sizeof(FolderEntry) == 24 &&
              sizeof(Subscription) == 48 && sizeof(WaitResult) == 32);
}  // namespace

// Folders have numbers that no file gets. The first one is "/", which WASI has open at the start.
static const int ROOT = 3, FIRST_FOLDER = 1 << 20;
static std::map<int, std::string> folders = {{ROOT, ""}};
static std::mutex folders_lock;

static bool is_open_folder(int number, std::string *path = nullptr) {
    std::lock_guard<std::mutex> guard(folders_lock);
    auto found = folders.find(number);
    if (found == folders.end()) return false;
    if (path != nullptr) *path = found->second;
    return true;
}

namespace {
struct Path {
    In<char> text;
    // The path inside, from "/" on
    std::string within(int folder, uint32_t size) const {
        std::string path;
        is_open_folder(folder, &path);
        return path + "/" + std::string(text.get(size), size);
    }
    std::string in(int folder, uint32_t size) const { return system_path(within(folder, size)); }
};
}  // namespace
template <>
struct bridge::Slot<Path> {
    static const wasm_valkind_t KIND = WASM_I32;
    static Path get(const wasmtime_val_raw_t &slot) { return {{(uint32_t)slot.i32}}; }
};

// Reads or writes the parts that are given, one after the other, until one is not complete.
template <class F>
static int move_parts(In<Buffer> list, int count, In<uint32_t> result, F move) {
    const Buffer *each = list.get(count);
    uint32_t total = 0;
    for (int i = 0; i < count; ++i) {
        const long moved = move(each[i].data.get(each[i].size), each[i].size, total);
        if (moved < 0 && total == 0) return error_number();
        if (moved > 0) total += (uint32_t)moved;
        if (moved != (long)each[i].size) break;
    }
    *result = total;
    return 0;
}

static uint8_t kind_of(int mode) { return S_ISDIR(mode) ? 3 : S_ISREG(mode) ? 4 : S_ISCHR(mode) ? 2 : 0; }

static int put_info(int status, const struct stat &info, In<FileInfo> result) {
    const uint64_t second = 1000000000;
    if (status == 0)
        *result = {(uint64_t)info.st_dev, (uint64_t)info.st_ino, kind_of(info.st_mode), {}, (uint64_t)info.st_nlink,
                   (uint64_t)info.st_size, info.st_atime * second, info.st_mtime * second, info.st_ctime * second};
    return result_of(status);
}

static int read_folder(int number, In<uint8_t> buffer, uint32_t size, uint64_t position, In<uint32_t> used) {
    std::string path;
    if (!is_open_folder(number, &path)) return BAD_FILE;
    DIR *folder = opendir(system_path(path + "/").c_str());
    if (folder == nullptr) return error_number();
    std::string text;
    for (uint64_t next = 1; const dirent *entry = readdir(folder); ++next) {
        if (next <= position) continue;
        const FolderEntry head = {next, next, (uint32_t)strlen(entry->d_name), 0, {}};
        text.append((const char *)&head, sizeof head).append(entry->d_name);
        if (text.size() >= size) break;  // cut off: the rest comes with the next call
    }
    closedir(folder);
    *used = std::min(size, (uint32_t)text.size());
    memcpy(buffer.get(*used), text.data(), *used);
    return 0;
}

static int open_file(int folder, uint32_t, Path path, uint32_t size, uint32_t how, uint64_t rights, uint64_t,
                     uint32_t state, In<int> result) {
    const std::string name = path.in(folder, size);
    struct stat info;
    if (stat(name.c_str(), &info) == 0 && S_ISDIR(info.st_mode)) {
        const std::string opened = path.within(folder, size);
        std::lock_guard<std::mutex> guard(folders_lock);
        const int number = std::max(FIRST_FOLDER, folders.rbegin()->first + 1);
        folders[number] = opened;
        *result = number;
        return 0;
    }
    if (how & 2) {  // it has to be a folder
        errno = ENOTDIR;
        return error_number();
    }
    const bool reads = rights & 2, writes = rights & 64;
    int flags = OPEN_ALWAYS_WITH | (writes ? reads ? O_RDWR : O_WRONLY : O_RDONLY);
    if (how & 1) flags |= O_CREAT;
    if (how & 4) flags |= O_EXCL;
    if (how & 8) flags |= O_TRUNC;
    if (state & 1) flags |= O_APPEND;
    const int file = open(name.c_str(), flags, 0666);
    if (file >= 0) *result = file;
    return result_of(file);
}

static int close_file(int number) {
    std::lock_guard<std::mutex> guard(folders_lock);
    return folders.erase(number) ? 0 : result_of(close(number));
}

// Only waits for a time: the game has no other use for it.
static int wait_for(In<Subscription> list, In<WaitResult> results, int count, In<uint32_t> result_count) {
    *result_count = 0;
    const Subscription *all = list.get(count);
    for (int i = 0; i < count; ++i) {
        const Subscription &each = all[i];
        if (each.kind != 0) continue;
        uint64_t time = each.time;
        if (each.absolute & 1) time -= std::min(time, clock_now(each.clock));
        std::this_thread::sleep_for(std::chrono::nanoseconds(time));
        *results = {each.user_data, 0, 0, {}};
        *result_count = 1;
        break;
    }
    return 0;
}

#define WASI(name, ...) BRIDGE("wasi_snapshot_preview1", name, __VA_ARGS__)

void bridge::define_wasi(int count, char **words) {
    parameters.assign(words, words + count);
    for (char **each = environ; *each; ++each)
        if (strncmp(*each, "PWD=", 4) != 0) environment.push_back(*each);
    environment.push_back("PWD=" + current_folder());
    // No file may get the number of "/".
    const int nothing = open(EMPTY_FILE, O_RDONLY);
    if (nothing != ROOT) {
        dup2(nothing, ROOT);
        close(nothing);
    }

    WASI(args_get, [](In<uint32_t> list, In<char> data) { return put_texts(parameters, list, data); });
    WASI(args_sizes_get, [](In<uint32_t> count, In<uint32_t> size) { return put_sizes(parameters, count, size); });
    WASI(environ_get, [](In<uint32_t> list, In<char> data) { return put_texts(environment, list, data); });
    WASI(environ_sizes_get, [](In<uint32_t> count, In<uint32_t> size) { return put_sizes(environment, count, size); });
    WASI(clock_time_get, [](uint32_t clock, uint64_t, In<uint64_t> time) {
        *time = clock_now(clock);
        return 0;
    });
    WASI(random_get, [](In<uint8_t> data, uint32_t size) {
        std::random_device random;
        std::generate_n(data.get(size), size, [&] { return (uint8_t)random(); });
        return 0;
    });
    WASI(sched_yield, [] {
        std::this_thread::yield();
        return 0;
    });
    WASI(poll_oneoff, wait_for);
    WASI(proc_exit, [](int status) {
        fflush(nullptr);
        _exit(status);
    });

    WASI(fd_prestat_get, [](int file, In<uint32_t> result) {
        if (file != ROOT) return BAD_FILE;
        result.get(2)[0] = 0;  // a folder
        result.get(2)[1] = 1;  // the length of its name
        return 0;
    });
    WASI(fd_prestat_dir_name, [](int, In<char> name, uint32_t) {
        *name = '/';
        return 0;
    });
    WASI(fd_close, close_file);
    WASI(fd_readdir, read_folder);
    WASI(fd_fdstat_get, [](int file, In<FileState> result) {
        struct stat info;
        if (is_open_folder(file)) info.st_mode = S_IFDIR;
        else if (fstat(file, &info) != 0) return error_number();
        *result = {kind_of(info.st_mode), 0, 0, 0, ~0ull, ~0ull};
        return 0;
    });
    WASI(fd_fdstat_set_flags, [](int, uint32_t) { return NOT_SUPPORTED; });
    WASI(fd_filestat_get, [](int file, In<FileInfo> result) {
        struct stat info;
        std::string path;
        const int status = is_open_folder(file, &path) ? stat(system_path(path + "/").c_str(), &info)
                                                       : fstat(file, &info);
        return put_info(status, info, result);
    });
    WASI(fd_filestat_set_size, [](int file, uint64_t size) { return result_of(ftruncate(file, (off_t)size)); });
    WASI(fd_read, [](int file, In<Buffer> list, int count, In<uint32_t> result) {
        return move_parts(list, count, result, [=](void *data, uint32_t size, uint32_t) {
            return (long)read(file, data, size);
        });
    });
    WASI(fd_write, [](int file, In<Buffer> list, int count, In<uint32_t> result) {
        return move_parts(list, count, result, [=](const void *data, uint32_t size, uint32_t) {
            return (long)write(file, data, size);
        });
    });
    WASI(fd_pread, [](int file, In<Buffer> list, int count, uint64_t position, In<uint32_t> result) {
        return move_parts(list, count, result, [=](void *data, uint32_t size, uint32_t before) {
            return read_at(file, data, size, position + before);
        });
    });
    WASI(fd_pwrite, [](int file, In<Buffer> list, int count, uint64_t position, In<uint32_t> result) {
        return move_parts(list, count, result, [=](const void *data, uint32_t size, uint32_t before) {
            return write_at(file, data, size, position + before);
        });
    });
    WASI(fd_seek, [](int file, uint64_t distance, int origin, In<uint64_t> result) {
        const off_t position = lseek(file, (off_t)distance, origin);
        if (position >= 0) *result = (uint64_t)position;
        return result_of(position);
    });

    WASI(path_open, open_file);
    WASI(path_filestat_get, [](int folder, uint32_t, Path path, uint32_t size, In<FileInfo> result) {
        struct stat info;
        return put_info(stat(path.in(folder, size).c_str(), &info), info, result);
    });
    WASI(path_create_directory, [](int folder, Path path, uint32_t size) {
        return result_of(make_folder(path.in(folder, size).c_str()));
    });
    WASI(path_remove_directory, [](int folder, Path path, uint32_t size) {
        return result_of(rmdir(path.in(folder, size).c_str()));
    });
    WASI(path_unlink_file, [](int folder, Path path, uint32_t size) {
        return result_of(unlink(path.in(folder, size).c_str()));
    });
    WASI(path_rename, [](int folder, Path path, uint32_t size, int new_folder, Path new_path, uint32_t new_size) {
        return result_of(rename(path.in(folder, size).c_str(), new_path.in(new_folder, new_size).c_str()));
    });
}
