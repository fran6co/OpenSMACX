#pragma once
#ifdef __cplusplus
extern "C" {
#endif
unsigned long _beginthread(void(__cdecl *start)(void *), unsigned int stack, void *argument);
void _endthread(void);
#ifdef __cplusplus
}
#endif
