/* Only for the builds with clang, not part of the original. They call this for fwrite in game.cpp.

   game_data begins a save with a header that it never sets, and then reads a version from it. VC6 finds a stack
   address there. With clang it can be a small value, and the empty header then replaces the game, both when saving
   and when loading. So the version is set in the header itself, which is a variable of game_data. Nothing else that
   game.cpp writes has the size of the header. */
#include <stdio.h>
#include <string.h>

enum { HEADER_SIZE = 0x31C, VERSION_PLACE = 0x304, VERSION = 0xC };

extern "C" size_t __cdecl fwrite_workaround(const void *data, size_t size, size_t count, FILE *file) {
    const int version = VERSION;
    if (size == HEADER_SIZE) memcpy((char *)data + VERSION_PLACE, &version, sizeof version);
    return fwrite(data, size, count, file);
}
