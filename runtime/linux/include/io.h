#pragma once
#include <sys/cdefs.h>

__BEGIN_DECLS
int open(const char *path, int flags, ...);
int close(int file);
int read(int file, void *data, unsigned int size);
int write(int file, const void *data, unsigned int size);
long lseek(int file, long offset, int origin);
long tell(int file);
__END_DECLS
