/*
 * NOT RECOVERED SOURCE. INVENTED FILLER.
 *
 * The original movie library had an object whose code the linker dropped. Only
 * its requests are known, from the order of the import slots and of the runtime
 * library in the image: __except_handler3, calloc, InterlockedExchange,
 * mmioSeek, mmioRead, mmioSetBuffer and mmioOpenA, asked for before the movie
 * player's own. These two functions make the same requests in the same order.
 * Their names, bodies and purpose are guesses, nothing calls them, and no byte
 * of them is in the executable.
 * See recovery/COMPILER_EVIDENCE.md, "Import order confirms the unseen object".
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdlib.h>

int __cdecl unrecovered_movie_stream_open(HMMIO *stream, char *path, char *buffer, long size, long offset) {
    __try {
        *stream = mmioOpenA(path, 0, MMIO_READ);
        mmioSetBuffer(*stream, 0, size, 0);
        mmioRead(*stream, buffer, size);
        mmioSeek(*stream, offset, SEEK_SET);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    return 1;
}

char *__cdecl unrecovered_movie_stream_buffer(long *busy, long size) {
    InterlockedExchange(busy, 1);
    return (char *)calloc(size, 1);
}
