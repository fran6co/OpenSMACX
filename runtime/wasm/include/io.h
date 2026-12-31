#pragma once
#include <fcntl.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif
long tell(int file);
#ifdef __cplusplus
}
#endif
