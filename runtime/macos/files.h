// What native/wasi.cpp needs of the files here.
#pragma once

#include <mach-o/dyld.h>
#include <string.h>
#include <sys/param.h>

#include "../linux/files.h"

extern char **environ;

// The Finder starts a program in the home folder. So the game is where the program is, whatever the current folder.
static inline bool enter_game_folder() {
    char name[PATH_MAX], program[PATH_MAX];
    uint32_t size = sizeof name;
    if (_NSGetExecutablePath(name, &size) != 0 || !realpath(name, program)) return false;
    *strrchr(program, '/') = 0;
    return chdir(program) == 0;
}
static const bool in_game_folder = enter_game_folder();
