#pragma once
#include "windows.h"
#include <wchar.h>
struct PROCESSENTRY32W{DWORD dwSize;wchar_t szExeFile[260];};enum{TH32CS_SNAPPROCESS=2};inline HANDLE CreateToolhelp32Snapshot(DWORD,DWORD){return (HANDLE)5;}inline BOOL Process32FirstW(HANDLE,PROCESSENTRY32W*e){wcscpy(e->szExeFile,L"vrserver.exe");return 1;}inline BOOL Process32NextW(HANDLE,PROCESSENTRY32W*){return 0;}
#define _wcsicmp wcscasecmp
