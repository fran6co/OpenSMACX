// What native/wasi.cpp needs of the files here.
#pragma once

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <stdint.h>
#include <stdlib.h>

#include <string>

static const int OPEN_ALWAYS_WITH = O_CLOEXEC;
static const char EMPTY_FILE[] = "/dev/null";

// The game sees the files as Linux does.
static inline std::string system_path(const std::string &path) { return path; }

static inline std::string current_folder() {
    std::string result;
    if (char *folder = getcwd(nullptr, 0)) {
        result = folder;
        free(folder);
    }
    return result.empty() ? "/" : result;
}

static inline int make_folder(const char *path) { return mkdir(path, 0777); }

static inline long read_at(int file, void *data, size_t size, uint64_t position) {
    return pread(file, data, size, (off_t)position);
}
static inline long write_at(int file, const void *data, size_t size, uint64_t position) {
    return pwrite(file, data, size, (off_t)position);
}
