/* ilkeep: a pass-through back end for `cl /B2<this dll>`. Before calling the
 * real C2.DLL it copies the intermediate-language files named by the pass's
 * `-il <base>` argument (every file <base>*) into the directory named by the
 * environment variable VC6IL_KEEP (Windows path), then runs the real pass.
 * The real back end is VC6IL_C2 (Windows path of C2.DLL; default: C2.DLL
 * found by the normal DLL search). It contains no compiler code.
 * If VC6IL_SKIP is set the real back end is not run (returns 0). */
#include <windows.h>
static HMODULE real;
static int (__stdcall *real_invoke)(int, char **, void *);
static int (__stdcall *real_abort)(int);
static void load(void) {
    char p[MAX_PATH];
    if (real) return;
    if (!GetEnvironmentVariableA("VC6IL_C2", p, MAX_PATH)) lstrcpyA(p, "c2.dll");
    real = LoadLibraryA(p);
    if (!real) { MessageBoxA(0, p, "ilkeep: cannot load", 0); ExitProcess(99); }
    real_invoke = (void *)GetProcAddress(real, "_InvokeCompilerPass@12");
    real_abort = (void *)GetProcAddress(real, "_AbortCompilerPass@4");
}
static void keep(int argc, char **argv) {
    char dir[MAX_PATH], pat[MAX_PATH], src[MAX_PATH], dst[MAX_PATH], *s; int i; WIN32_FIND_DATAA fd; HANDLE h;
    if (!GetEnvironmentVariableA("VC6IL_KEEP", dir, MAX_PATH)) return;
    for (i = 0; i + 1 < argc; i++) if (!lstrcmpA(argv[i], "-il")) break;
    if (i + 1 >= argc) return;
    lstrcpyA(pat, argv[i + 1]); lstrcatA(pat, "*");
    h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        lstrcpyA(src, argv[i + 1]); s = src + lstrlenA(src); while (s > src && s[-1] != '\\') s--; lstrcpyA(s, fd.cFileName);
        lstrcpyA(dst, dir); lstrcatA(dst, "\\"); lstrcatA(dst, fd.cFileName);
        CopyFileA(src, dst, FALSE);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    /* the command line too */
    lstrcpyA(dst, dir); lstrcatA(dst, "\\c2args.txt");
    h = CreateFileA(dst, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
    if (h != INVALID_HANDLE_VALUE) { DWORD n; for (i = 0; i < argc; i++) { WriteFile(h, argv[i], lstrlenA(argv[i]), &n, 0); WriteFile(h, "\n", 1, &n, 0); } CloseHandle(h); }
}
int __stdcall Invoke(int a, char **b, void *c) {
    char t[8];
    keep(a, b);
    if (GetEnvironmentVariableA("VC6IL_SKIP", t, sizeof t)) return 0;
    load(); return real_invoke(a, b, c);
}
int __stdcall Abort(int a) { load(); return real_abort(a); }
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r) { return TRUE; }
