// Threads, events, time, the registry, and what does not exist here.
#include <initguid.h>
#include <windows.h>
#include <ddraw.h>
#include <dplay.h>
#include <dplobby.h>
#include <dsound.h>
#include <mmsystem.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <unistd.h>
#include <vfw.h>

#include <condition_variable>
#include <vector>

#include "win32.h"

void WINAPI InitializeCriticalSection(CRITICAL_SECTION *section) {
    memset(section, 0, sizeof *section);
    section->LockSemaphore = new std::recursive_mutex;
}
void WINAPI EnterCriticalSection(CRITICAL_SECTION *section) {
    ((std::recursive_mutex *)section->LockSemaphore)->lock();
}
void WINAPI LeaveCriticalSection(CRITICAL_SECTION *section) {
    ((std::recursive_mutex *)section->LockSemaphore)->unlock();
}
void WINAPI DeleteCriticalSection(CRITICAL_SECTION *section) { delete (std::recursive_mutex *)section->LockSemaphore; }

namespace {
struct Event : Object {
    bool set;
    bool manual;
};
}  // namespace
static std::mutex event_lock;
static std::condition_variable event_changed;

HANDLE WINAPI CreateEventA(LPSECURITY_ATTRIBUTES, BOOL manual, BOOL set, LPCSTR) {
    Event *event = new Event;
    event->set = set;
    event->manual = manual;
    return static_cast<Object *>(event);
}
static Event *event_of(HANDLE handle) { return static_cast<Event *>((Object *)handle); }
BOOL WINAPI SetEvent(HANDLE handle) {
    std::lock_guard<std::mutex> guard(event_lock);
    event_of(handle)->set = true;
    event_changed.notify_all();
    return TRUE;
}
BOOL WINAPI ResetEvent(HANDLE handle) {
    std::lock_guard<std::mutex> guard(event_lock);
    event_of(handle)->set = false;
    return TRUE;
}
DWORD WINAPI WaitForMultipleObjects(DWORD count, const HANDLE *handles, BOOL, DWORD time) {
    std::unique_lock<std::mutex> guard(event_lock);
    DWORD result = WAIT_TIMEOUT;
    auto any = [&] {
        for (DWORD i = 0; i < count; ++i) {
            Event *event = event_of(handles[i]);
            if (!event->set) continue;
            if (!event->manual) event->set = false;
            result = WAIT_OBJECT_0 + i;
            return true;
        }
        return false;
    };
    if (time == INFINITE) event_changed.wait(guard, any);
    else event_changed.wait_for(guard, std::chrono::milliseconds(time), any);
    return result;
}

DWORD WINAPI GetCurrentThreadId() { return syscall(SYS_gettid); }
HANDLE WINAPI GetCurrentThread() { return NULL; }
BOOL WINAPI SetThreadPriority(HANDLE, INT) { return TRUE; }  // Linux needs no help here

void WINAPI GetSystemTime(LPSYSTEMTIME result) {
    timeval now;
    gettimeofday(&now, NULL);
    tm parts;
    gmtime_r(&now.tv_sec, &parts);
    result->wYear = parts.tm_year + 1900;
    result->wMonth = parts.tm_mon + 1;
    result->wDayOfWeek = parts.tm_wday;
    result->wDay = parts.tm_mday;
    result->wHour = parts.tm_hour;
    result->wMinute = parts.tm_min;
    result->wSecond = parts.tm_sec;
    result->wMilliseconds = now.tv_usec / 1000;
}

// The game's text is in Windows-1252, where these ranges have capital and small letters 32 apart.
LPSTR WINAPI CharUpperA(LPSTR text) {
    for (BYTE *at = (BYTE *)text; *at; ++at)
        if ((*at >= 'a' && *at <= 'z') || (*at >= 0xE0 && *at <= 0xFE && *at != 0xF7)) *at -= 32;
    return text;
}
LPSTR WINAPI CharLowerA(LPSTR text) {
    for (BYTE *at = (BYTE *)text; *at; ++at)
        if ((*at >= 'A' && *at <= 'Z') || (*at >= 0xC0 && *at <= 0xDE && *at != 0xD7)) *at += 32;
    return text;
}

void WINAPI OutputDebugStringA(LPCSTR text) { fprintf(stderr, "opensmacx: %s\n", text); }

HINSTANCE WINAPI ShellExecuteA(HWND, LPCSTR, LPCSTR, LPCSTR, LPCSTR, INT) { return NULL; }  // links to sites long gone
UINT WINAPI WinExec(LPCSTR, UINT) { return ERROR_FILE_NOT_FOUND; }

HMODULE WINAPI GetModuleHandleA(LPCSTR) { return (HMODULE)0x400000; }

LSTATUS WINAPI RegOpenKeyExA(HKEY, LPCSTR, DWORD, REGSAM, PHKEY) { return ERROR_FILE_NOT_FOUND; }
LSTATUS WINAPI RegCreateKeyExA(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, LPSECURITY_ATTRIBUTES, PHKEY, LPDWORD) {
    return ERROR_ACCESS_DENIED;
}
LSTATUS WINAPI RegQueryValueExA(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD) { return ERROR_FILE_NOT_FOUND; }
LSTATUS WINAPI RegSetValueExA(HKEY, LPCSTR, DWORD, DWORD, const BYTE *, DWORD) { return ERROR_ACCESS_DENIED; }
LSTATUS WINAPI RegCloseKey(HKEY) { return ERROR_SUCCESS; }

MCIERROR WINAPI mciSendCommandA(MCIDEVICEID, UINT, DWORD_PTR, DWORD_PTR) { return MCIERR_INVALID_DEVICE_NAME; }
