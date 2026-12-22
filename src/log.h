#pragma once
#include <windows.h>
#include <cstdarg>
#include <cstdio>

inline wchar_t g_log[MAX_PATH];

inline void Log(const char* fmt, ...) {
    HANDLE f = CreateFileW(g_log, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    char b[1024];
    SYSTEMTIME t;
    GetLocalTime(&t);
    int n = snprintf(b, sizeof b, "[%02u:%02u:%02u.%03u] ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a;
    va_start(a, fmt);
    int m = vsnprintf(b + n, sizeof b - n - 2, fmt, a);
    va_end(a);
    if (m > 0) n += m;
    if (n > (int)sizeof b - 3) n = (int)sizeof b - 3;
    b[n++] = '\r';
    b[n++] = '\n';
    DWORD w;
    WriteFile(f, b, (DWORD)n, &w, nullptr);
    CloseHandle(f);
}
