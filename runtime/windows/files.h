// What native/wasi.cpp needs of the files here.
#pragma once

#include <dirent.h>
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <mutex>
#include <string>

static const int OPEN_ALWAYS_WITH = O_BINARY | O_NOINHERIT;
static const char EMPTY_FILE[] = "NUL";

// The game sees the drives as folders in "/": "/C:/Games" is C:\Games.
static inline std::string system_path(const std::string &path) {
    const size_t start = path.find_first_not_of('/');
    std::string result = start == std::string::npos ? "." : path.substr(start);
    while (result.size() > 3 && result.back() == '/') result.pop_back();  // stat() wants none here
    if (result.size() == 2 && result[1] == ':') result += '/';
    return result;
}

static inline std::string current_folder() {
    std::string result = "/";
    if (char *folder = _getcwd(nullptr, 0)) {
        result += folder;
        free(folder);
    }
    std::replace(result.begin(), result.end(), '\\', '/');
    return result;
}

static inline int make_folder(const char *path) { return _mkdir(path); }

// Windows has no such functions, so nothing else may use the position of the file meanwhile.
template <class F>
static long move_at(int file, uint64_t position, F move) {
    static std::mutex lock;
    std::lock_guard<std::mutex> guard(lock);
    const long before = _lseek(file, 0, SEEK_CUR);
    if (_lseek(file, (long)position, SEEK_SET) < 0) return -1;
    const long result = move();
    _lseek(file, before, SEEK_SET);
    return result;
}
static inline long read_at(int file, void *data, size_t size, uint64_t position) {
    return move_at(file, position, [=] { return _read(file, data, (unsigned)size); });
}
static inline long write_at(int file, const void *data, size_t size, uint64_t position) {
    return move_at(file, position, [=] { return _write(file, data, (unsigned)size); });
}
