#pragma once
#include <sys/cdefs.h>

__BEGIN_DECLS
unsigned long _beginthread(void(__cdecl *start)(void *), unsigned int stack, void *argument);
void _endthread(void);
__END_DECLS
