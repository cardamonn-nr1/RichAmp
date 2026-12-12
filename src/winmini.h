/* Minimal Win32 declarations for the header-free cross build. */
#ifndef WINMINI_H
#define WINMINI_H
typedef unsigned int DWORD; typedef int BOOL; typedef unsigned int UINT; typedef unsigned short WORD; typedef unsigned short wchar_t; typedef __UINTPTR_TYPE__ ULONG_PTR; typedef ULONG_PTR WPARAM; typedef __INTPTR_TYPE__ LPARAM; typedef __INTPTR_TYPE__ LRESULT; typedef unsigned int UINT_PTR; typedef void *HANDLE; typedef HANDLE HWND; typedef HANDLE HINSTANCE; typedef HANDLE HINTERNET; typedef void *LPVOID; typedef const wchar_t *LPCWSTR; typedef struct { DWORD dwLowDateTime,dwHighDateTime; } FILETIME;
#define WINAPI __stdcall
#define CALLBACK __stdcall
#define IMP __declspec(dllimport)
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define NULL ((void*)0)
#define TRUE 1
#define FALSE 0
#define CP_UTF8 65001
#define WM_USER 1024
#define GENERIC_READ 0x80000000UL
#define GENERIC_WRITE 0x40000000UL
#define OPEN_EXISTING 3
#define PIPE_NOWAIT 1
#define ERROR_NO_DATA 232
#define WINHTTP_FLAG_ESCAPE_DISABLE 0x00000040
#define WINHTTP_FLAG_SECURE 0x00800000
#define WINHTTP_QUERY_STATUS_CODE 19
#define WINHTTP_QUERY_FLAG_NUMBER 0x20000000
IMP DWORD WINAPI GetTempPathW(DWORD,wchar_t*);
IMP DWORD WINAPI GetModuleFileNameW(HINSTANCE,wchar_t*,DWORD);
IMP DWORD WINAPI GetPrivateProfileStringW(LPCWSTR,LPCWSTR,LPCWSTR,wchar_t*,DWORD,LPCWSTR);
IMP UINT WINAPI GetPrivateProfileIntW(LPCWSTR,LPCWSTR,int,LPCWSTR);
IMP int WINAPI WideCharToMultiByte(UINT,DWORD,LPCWSTR,int,char*,int,const char*,BOOL*);
IMP int WINAPI MultiByteToWideChar(UINT,DWORD,const char*,int,wchar_t*,int);
IMP DWORD WINAPI GetCurrentProcessId(void);
IMP DWORD WINAPI GetTickCount(void);
IMP void WINAPI GetSystemTimeAsFileTime(FILETIME*);
IMP HANDLE WINAPI CreateFileW(LPCWSTR,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
IMP BOOL WINAPI SetNamedPipeHandleState(HANDLE,DWORD*,DWORD*,DWORD*);
IMP BOOL WINAPI ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
IMP BOOL WINAPI WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
IMP DWORD WINAPI GetLastError(void);
IMP BOOL WINAPI CloseHandle(HANDLE);
IMP HANDLE WINAPI CreateThread(void*,DWORD,DWORD (WINAPI*)(void*),void*,DWORD,DWORD*);
IMP DWORD WINAPI WaitForSingleObject(HANDLE,DWORD);
IMP void WINAPI Sleep(DWORD);
IMP void WINAPI OutputDebugStringA(const char*);
IMP LRESULT WINAPI SendMessageW(HWND,UINT,WPARAM,LPARAM);
IMP UINT_PTR WINAPI SetTimer(HWND,UINT_PTR,UINT,void (CALLBACK*)(HWND,UINT,UINT_PTR,DWORD));
IMP BOOL WINAPI KillTimer(HWND,UINT_PTR);
IMP int WINAPI MessageBoxW(HWND,LPCWSTR,LPCWSTR,UINT);
IMP HINSTANCE WINAPI ShellExecuteW(HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,int);
IMP HINTERNET WINAPI WinHttpOpen(LPCWSTR,DWORD,LPCWSTR,LPCWSTR,DWORD);
IMP BOOL WINAPI WinHttpSetTimeouts(HINTERNET,int,int,int,int);
IMP HINTERNET WINAPI WinHttpConnect(HINTERNET,LPCWSTR,WORD,DWORD);
IMP HINTERNET WINAPI WinHttpOpenRequest(HINTERNET,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR*,DWORD);
IMP BOOL WINAPI WinHttpSendRequest(HINTERNET,LPCWSTR,DWORD,void*,DWORD,DWORD,ULONG_PTR);
IMP BOOL WINAPI WinHttpReceiveResponse(HINTERNET,void*);
IMP BOOL WINAPI WinHttpQueryHeaders(HINTERNET,DWORD,LPCWSTR,void*,DWORD*,DWORD*);
IMP BOOL WINAPI WinHttpReadData(HINTERNET,void*,DWORD,DWORD*);
IMP BOOL WINAPI WinHttpCloseHandle(HINTERNET);
/* Windows process helper declarations; layouts match 32-bit Win32 ABI. */
typedef struct { DWORD nLength; void *lpSecurityDescriptor; BOOL bInheritHandle; } SECURITY_ATTRIBUTES;
typedef struct {DWORD cb; wchar_t *lpReserved,*lpDesktop,*lpTitle; DWORD dwX,dwY,dwXSize,dwYSize,dwXCountChars,dwYCountChars,dwFillAttribute,dwFlags; WORD wShowWindow,cbReserved2; unsigned char *lpReserved2; HANDLE hStdInput,hStdOutput,hStdError;} STARTUPINFOW;
typedef struct { STARTUPINFOW StartupInfo; void *lpAttributeList; } STARTUPINFOEXW;
typedef struct { HANDLE hProcess,hThread; DWORD dwProcessId,dwThreadId; } PROCESS_INFORMATION;
IMP BOOL WINAPI CreatePipe(HANDLE*,HANDLE*,SECURITY_ATTRIBUTES*,DWORD);
IMP BOOL WINAPI SetHandleInformation(HANDLE,DWORD,DWORD);
IMP BOOL WINAPI PeekNamedPipe(HANDLE,void*,DWORD,DWORD*,DWORD*,DWORD*);
IMP BOOL WINAPI CreateProcessW(LPCWSTR,wchar_t*,void*,void*,BOOL,DWORD,void*,LPCWSTR,STARTUPINFOW*,PROCESS_INFORMATION*);
IMP BOOL WINAPI GetExitCodeProcess(HANDLE,DWORD*);
IMP BOOL WINAPI TerminateProcess(HANDLE,UINT);
IMP DWORD WINAPI GetFileAttributesW(LPCWSTR);
IMP UINT WINAPI GetDriveTypeW(LPCWSTR);
IMP BOOL WINAPI InitializeProcThreadAttributeList(void*,DWORD,DWORD,__SIZE_TYPE__*);
IMP BOOL WINAPI UpdateProcThreadAttribute(void*,DWORD,ULONG_PTR,void*,__SIZE_TYPE__,void*,__SIZE_TYPE__*);
IMP void WINAPI DeleteProcThreadAttributeList(void*);
IMP BOOL WINAPI WinHttpSetOption(HINTERNET,DWORD,void*,DWORD);
typedef struct {DWORD dwFileAttributes;FILETIME ftCreationTime,ftLastAccessTime,ftLastWriteTime;DWORD nFileSizeHigh,nFileSizeLow;} WIN32_FILE_ATTRIBUTE_DATA;
IMP BOOL WINAPI GetFileAttributesExW(LPCWSTR,int,void*);
IMP DWORD WINAPI GetEnvironmentVariableW(LPCWSTR,wchar_t*,DWORD);
IMP BOOL WINAPI CreateDirectoryW(LPCWSTR,void*);
/* Native dialog and profile APIs. */
typedef __INTPTR_TYPE__ INT_PTR;
typedef struct {DWORD style,dwExtendedStyle;WORD cdit;short x,y,cx,cy;} DLGTEMPLATE;
typedef struct {DWORD lStructSize;HWND hwndOwner;HINSTANCE hInstance;LPCWSTR lpstrFilter;wchar_t*lpstrCustomFilter;DWORD nMaxCustFilter,nFilterIndex;wchar_t*lpstrFile;DWORD nMaxFile;wchar_t*lpstrFileTitle;DWORD nMaxFileTitle;LPCWSTR lpstrInitialDir,lpstrTitle;DWORD Flags;WORD nFileOffset,nFileExtension;LPCWSTR lpstrDefExt;LPARAM lCustData;void*lpfnHook;LPCWSTR lpTemplateName;void*pvReserved;DWORD dwReserved,FlagsEx;} OPENFILENAMEW;
IMP INT_PTR WINAPI DialogBoxIndirectParamW(HINSTANCE,const DLGTEMPLATE*,HWND,INT_PTR(CALLBACK*)(HWND,UINT,WPARAM,LPARAM),LPARAM);
IMP BOOL WINAPI EndDialog(HWND,INT_PTR);
IMP BOOL WINAPI CheckDlgButton(HWND,int,UINT);
IMP UINT WINAPI IsDlgButtonChecked(HWND,int);
IMP LRESULT WINAPI SendDlgItemMessageW(HWND,int,UINT,WPARAM,LPARAM);
IMP BOOL WINAPI SetDlgItemTextW(HWND,int,LPCWSTR);
IMP UINT WINAPI GetDlgItemTextW(HWND,int,wchar_t*,int);
IMP HWND WINAPI GetDlgItem(HWND,int);
IMP BOOL WINAPI EnableWindow(HWND,BOOL);
IMP HWND WINAPI SetFocus(HWND);
IMP HWND WINAPI GetActiveWindow(void);
IMP BOOL WINAPI GetOpenFileNameW(OPENFILENAMEW*);
IMP BOOL WINAPI WritePrivateProfileStringW(LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR);
IMP UINT WINAPI GetTempFileNameW(LPCWSTR,LPCWSTR,UINT,wchar_t*);
IMP BOOL WINAPI FlushFileBuffers(HANDLE);
IMP BOOL WINAPI MoveFileExW(LPCWSTR,LPCWSTR,DWORD);
IMP BOOL WINAPI DeleteFileW(LPCWSTR);
IMP HINSTANCE WINAPI LoadLibraryExW(LPCWSTR,HANDLE,DWORD);
IMP void* WINAPI GetProcAddress(HINSTANCE,const char*);
IMP BOOL WINAPI FreeLibrary(HINSTANCE);
IMP DWORD WINAPI SetFilePointer(HANDLE,long,long*,DWORD);
#endif
