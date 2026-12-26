#pragma once

struct CvrRecord;
struct CvrChunkHeader;
typedef char (__cdecl *vox_user_chunk_fn)(int, struct CvrRecord *, struct CvrChunkHeader *);
#ifdef __cplusplus
extern "C" {
#endif
extern vox_user_chunk_fn g_vox_chunk_handler_;

// Renderer rank and vendor are shared by CPU detection, preferences and
// renderer selection. They are bytes, not pointers or executable aliases.
extern unsigned char g_vox_renderer_rank;
extern unsigned char cpu_maker_;
#ifdef __cplusplus
}
#endif

#if defined(__clang__) && defined(_M_IX86) && !defined(OPENSMACX_CPU_TEST_HARDWARE)
__attribute__((no_caller_saved_registers))
#endif
void vox_detect_cpu();
