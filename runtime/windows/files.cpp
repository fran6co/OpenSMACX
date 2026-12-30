// Windows finds files itself. This adds what the shared code asks for, and the one setting that the game must not see.
#include <stdio.h>

#include <algorithm>
#include <string>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

std::string host_path(const char *path) { return path; }

bool is_folder(const std::string &path) {
    const DWORD attributes = GetFileAttributesA(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

std::vector<std::string> list_folder(const char *pattern) {
    std::vector<std::string> names;
    WIN32_FIND_DATAA data;
    const HANDLE search = FindFirstFileA(pattern, &data);
    if (search == INVALID_HANDLE_VALUE) return names;
    do names.push_back(data.cFileName);
    while (FindNextFileA(search, &data));
    FindClose(search);
    std::sort(names.begin(), names.end(),
              [](const std::string &a, const std::string &b) { return lstrcmpiA(a.c_str(), b.c_str()) < 0; });
    return names;
}

// The game calls this for GetPrivateProfileStringA: CMakeLists.txt.
extern "C" DWORD WINAPI sdl_GetPrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR otherwise, LPSTR value,
                                                     DWORD size, LPCSTR path) {
    // There is no DirectDraw here. The game has a second way to draw, which it uses without it.
    if (key && lstrcmpiA(key, "DirectDraw") == 0) return snprintf(value, size, "0");
    return GetPrivateProfileStringA(section, key, otherwise, value, size, path);
}
