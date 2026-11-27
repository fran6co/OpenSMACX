/* c5launch: a stand-in C2.EXE for a scratch copy of the VC5 BIN directory.
 * VC5's CL.EXE starts its back end as a separate process (C2.EXE), so a
 * stand-in DLL cannot be loaded into it the way vc6trace's c2proxy is. This
 * launcher takes C2.EXE's place: it starts the real back end (renamed
 * C2REAL.EXE beside it) suspended with the same command line and inherited
 * handles, and when the environment variable VC5TRACE is set it makes the
 * new process load C5TRACE.DLL (beside it) before the back end's own entry
 * point runs: the first six bytes of the entry point are replaced by a jump
 * to a small stub that calls LoadLibraryA, puts the six bytes back and
 * returns to the entry point. It then waits and returns the child's exit
 * code. C2.EXE has no relocations and always loads at 0x00400000. It
 * contains no compiler code; build it with build.sh. */
#include <windows.h>

static int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void scpy(char *d, const char *s) { while ((*d++ = *s++) != 0) ; }

void __cdecl start(void) {
    char self[MAX_PATH], real[MAX_PATH], dll[MAX_PATH], *cmd, *rest, *line, *d;
    STARTUPINFOA si; PROCESS_INFORMATION pi; DWORD code = 1, n, old, i;
    int k;
    GetModuleFileNameA(0, self, MAX_PATH);
    k = slen(self); while (k > 0 && self[k - 1] != '\\') k--;
    scpy(real, self); scpy(real + k, "C2REAL.EXE");
    scpy(dll, self); scpy(dll + k, "C5TRACE.DLL");
    /* the command line without argv[0] */
    cmd = GetCommandLineA(); rest = cmd;
    if (*rest == '"') { rest++; while (*rest && *rest != '"') rest++; if (*rest) rest++; }
    else while (*rest && *rest != ' ' && *rest != '\t') rest++;
    line = (char *)HeapAlloc(GetProcessHeap(), 0, slen(real) + slen(rest) + 4);
    d = line; *d++ = '"'; scpy(d, real); d += slen(real); *d++ = '"'; scpy(d, rest);
    for (i = 0; i < sizeof si; i++) ((char *)&si)[i] = 0;
    si.cb = sizeof si;
    GetStartupInfoA(&si);
    if (!CreateProcessA(real, line, 0, 0, TRUE, CREATE_SUSPENDED, 0, 0, &si, &pi)) ExitProcess(97);
    if (GetEnvironmentVariableA("VC5TRACE", self, MAX_PATH)) {
        BYTE hdr[0x400], orig[6], stub[64], *rb; DWORD entry, lla, nt; int p = 0;
        ReadProcessMemory(pi.hProcess, (void *)0x400000, hdr, sizeof hdr, &n);
        nt = *(DWORD *)(hdr + 0x3c);
        entry = 0x400000 + *(DWORD *)(hdr + nt + 0x28);
        lla = (DWORD)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
        rb = (BYTE *)VirtualAllocEx(pi.hProcess, 0, 4096, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
        ReadProcessMemory(pi.hProcess, (void *)entry, orig, 6, &n);
        /* stub at rb: pushad; pushfd; push dllpath; mov eax, LoadLibraryA; call eax;
           mov esi, saved; mov edi, entry; mov ecx, 6; cld; rep movsb; popfd; popad; push entry; ret */
        stub[p++] = 0x60; stub[p++] = 0x9c;
        stub[p++] = 0x68; *(DWORD *)(stub + p) = (DWORD)(rb + 256); p += 4;
        stub[p++] = 0xb8; *(DWORD *)(stub + p) = lla; p += 4;
        stub[p++] = 0xff; stub[p++] = 0xd0;
        stub[p++] = 0xbe; *(DWORD *)(stub + p) = (DWORD)(rb + 128); p += 4;
        stub[p++] = 0xbf; *(DWORD *)(stub + p) = entry; p += 4;
        stub[p++] = 0xb9; *(DWORD *)(stub + p) = 6; p += 4;
        stub[p++] = 0xfc; stub[p++] = 0xf3; stub[p++] = 0xa4;
        stub[p++] = 0x9d; stub[p++] = 0x61;
        stub[p++] = 0x68; *(DWORD *)(stub + p) = entry; p += 4;
        stub[p++] = 0xc3;
        WriteProcessMemory(pi.hProcess, rb, stub, p, &n);
        WriteProcessMemory(pi.hProcess, rb + 128, orig, 6, &n);
        WriteProcessMemory(pi.hProcess, rb + 256, dll, slen(dll) + 1, &n);
        VirtualProtectEx(pi.hProcess, (void *)entry, 6, PAGE_EXECUTE_READWRITE, &old);
        { BYTE jmp[6]; jmp[0] = 0x68; *(DWORD *)(jmp + 1) = (DWORD)rb; jmp[5] = 0xc3;
          WriteProcessMemory(pi.hProcess, (void *)entry, jmp, 6, &n); }
        FlushInstructionCache(pi.hProcess, (void *)entry, 6);
    }
    ResumeThread(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
    ExitProcess(code);
}
