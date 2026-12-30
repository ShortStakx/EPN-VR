#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <math.h>
typedef uint32_t DWORD;typedef int BOOL;typedef void*HMODULE,*LPVOID,*HANDLE;typedef uint16_t WORD;typedef uint8_t BYTE;typedef int16_t SHORT;
#define APIENTRY
#define TRUE 1
#define MAX_PATH 260
#define DLL_PROCESS_DETACH 0
#define MEM_COMMIT 1
#define PAGE_NOACCESS 1
#define PAGE_GUARD 2
#define PAGE_READWRITE 4
#define __declspec(x) __attribute__((visibility("default")))
struct SYSTEMTIME{int wHour=0,wMinute=0,wSecond=0,wMilliseconds=0;};inline void GetLocalTime(SYSTEMTIME*){}
struct MEMORY_BASIC_INFORMATION{void*BaseAddress;size_t RegionSize;DWORD State,Protect;};
extern bool mockReadable(const void*p);
inline size_t VirtualQuery(const void*p,MEMORY_BASIC_INFORMATION*m,size_t){m->BaseAddress=(void*)p;m->RegionSize=1<<20;m->State=mockReadable(p);m->Protect=4;return 1;}
inline int VirtualProtect(void*,size_t,DWORD,DWORD*o){*o=4;return 1;}
extern uint8_t*mockImage;inline HMODULE GetModuleHandleW(const wchar_t*){return mockImage;}
inline DWORD GetModuleFileNameW(HMODULE,wchar_t*b,DWORD){wcscpy(b,L"C:\\Greylock-Win64-Shipping.exe");return 1;}
struct FILETIME{int64_t t=0;};struct WIN32_FILE_ATTRIBUTE_DATA{FILETIME ftLastWriteTime;};enum{GetFileExInfoStandard};
inline std::string nar(const wchar_t*w){std::string s;for(;*w;w++)s+=*w==L'\\'?'/':(char)*w;return s;}
inline int GetFileAttributesExW(const wchar_t*p,int,WIN32_FILE_ATTRIBUTE_DATA*a){struct stat s;if(stat(nar(p).c_str(),&s))return 0;a->ftLastWriteTime.t=s.st_mtim.tv_sec*1000000000ll+s.st_mtim.tv_nsec;return 1;}
inline int CompareFileTime(FILETIME*a,FILETIME*b){return a->t<b->t?-1:a->t>b->t;}
inline int DeleteFileW(const wchar_t*p){return !remove(nar(p).c_str());}
inline FILE*_wfopen(const wchar_t*p,const wchar_t*m){return fopen(nar(p).c_str(),nar(m).c_str());}
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define FILE_MAP_ALL_ACCESS 1
#define FILE_MAP_READ 4
inline unsigned long GetLastError(){return 0;}
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
inline int CreateDirectoryW(const wchar_t*p,void*){return mkdir(nar(p).c_str(),0755)==0;}
inline DWORD GetFileAttributesW(const wchar_t*p){struct stat s;return stat(nar(p).c_str(),&s)?INVALID_FILE_ATTRIBUTES:0;}
struct STARTUPINFOW{DWORD cb;};struct PROCESS_INFORMATION{HANDLE hProcess,hThread;};
#ifndef FALSE
#define FALSE 0
#endif
#define CREATE_NO_WINDOW 0
#define BELOW_NORMAL_PRIORITY_CLASS 0
inline DWORD GetCurrentProcessId(){return 1;}inline int CreateProcessW(const wchar_t*,wchar_t*,void*,void*,int,DWORD,void*,const wchar_t*,STARTUPINFOW*,PROCESS_INFORMATION*){return 0;}
inline void*mockFing=nullptr;inline HANDLE OpenFileMappingW(DWORD,int,const wchar_t*){return mockFing;}
inline void*mockShared=nullptr;inline HANDLE CreateFileMappingW(HANDLE,void*,DWORD,DWORD,DWORD n,const wchar_t*){if(!mockShared)mockShared=calloc(1,n);return mockShared;}
inline void*MapViewOfFile(HANDLE h,DWORD,DWORD,DWORD,size_t){return h;}inline int UnmapViewOfFile(void*){return 1;}inline int CloseHandle(HANDLE){return 1;}

typedef void*HWND;typedef intptr_t LPARAM;typedef uintptr_t WPARAM;struct POINT{long x,y;};struct RECT{long left,top,right,bottom;};
#define CALLBACK
enum{WM_KEYDOWN=0x100,WM_KEYUP,WM_MOUSEMOVE=0x200,WM_LBUTTONDOWN,WM_LBUTTONUP,WM_MOUSEWHEEL=0x20a,MK_LBUTTON=1,VK_ESCAPE=27};
#define MAKELPARAM(a,b) ((LPARAM)(uint32_t)(((uint16_t)(a))|((uint32_t)(uint16_t)(b)<<16)))
#define MAKEWPARAM(a,b) ((WPARAM)MAKELPARAM(a,b))
#include <vector>
struct MockMsg{int m;long w,l;};inline std::vector<MockMsg> mockMsgs;inline POINT mockCursor{0,0};
inline int IsWindow(HWND){return 1;}inline int EnumWindows(int(*f)(HWND,LPARAM),LPARAM l){f((HWND)77,l);return 1;}inline DWORD GetWindowThreadProcessId(HWND,DWORD*p){*p=1;return 1;}inline int IsWindowVisible(HWND){return 1;}inline int GetClassNameW(HWND,wchar_t*b,int){wcscpy(b,L"UnrealWindow");return 12;}
inline int PostMessageW(HWND,int m,WPARAM w,LPARAM l){mockMsgs.push_back({m,(long)w,(long)l});return 1;}inline unsigned MapVirtualKeyW(unsigned,unsigned){return 1;}inline int GetClientRect(HWND,RECT*r){*r={0,0,1920,1080};return 1;}inline int ClientToScreen(HWND,POINT*p){p->x+=100;p->y+=50;return 1;}inline int SetCursorPos(int x,int y){mockCursor={x,y};return 1;}inline HWND GetForegroundWindow(){return (HWND)77;}inline int SetForegroundWindow(HWND){return 1;}
