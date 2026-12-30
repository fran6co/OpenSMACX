// What VC6's C library has and Linux's lacks.
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

extern "C" char *ltoa(long value, char *text, int radix) {
    char digits[33];
    int count = 0;
    unsigned long rest = value < 0 && radix == 10 ? -(unsigned long)value : (unsigned long)value;
    do {
        digits[count++] = "0123456789abcdefghijklmnopqrstuvwxyz"[rest % radix];
        rest /= radix;
    } while (rest != 0);
    char *out = text;
    if (value < 0 && radix == 10) *out++ = '-';
    while (count > 0) *out++ = digits[--count];
    *out = 0;
    return text;
}

extern "C" char *itoa(int value, char *text, int radix) { return ltoa(value, text, radix); }

extern "C" char *strlwr(char *text) {
    for (char *at = text; *at != 0; ++at) *at = (char)tolower((unsigned char)*at);
    return text;
}

extern "C" char *strupr(char *text) {
    for (char *at = text; *at != 0; ++at) *at = (char)toupper((unsigned char)*at);
    return text;
}

extern "C" long tell(int file) { return lseek(file, 0, SEEK_CUR); }


namespace {
struct ThreadStart {
    void (*start)(void *);
    void *argument;
};
}  // namespace

static void *run_thread(void *data) {
    ThreadStart thread = *(ThreadStart *)data;
    free(data);
    thread.start(thread.argument);
    return NULL;
}

extern "C" unsigned long _beginthread(void (*start)(void *), unsigned int, void *argument) {
    ThreadStart *data = (ThreadStart *)malloc(sizeof(ThreadStart));
    data->start = start;
    data->argument = argument;
    pthread_t thread;
    if (pthread_create(&thread, NULL, run_thread, data) != 0) {
        free(data);
        return (unsigned long)-1;
    }
    pthread_detach(thread);
    return (unsigned long)thread;
}

extern "C" void _endthread(void) { pthread_exit(NULL); }

void *operator new(size_t size) { return malloc(size); }
void *operator new[](size_t size) { return malloc(size); }
void operator delete(void *memory) noexcept { free(memory); }
void operator delete[](void *memory) noexcept { free(memory); }
