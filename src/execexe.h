#pragma once

#include <windows.h>

typedef WINAPI HMODULE (LoadLibraryW_t)(LPCWSTR lpLibFileName);

typedef WINAPI FARPROC (GetProcAddress_t)(HMODULE hModule, LPCSTR lpProcName);

typedef WINAPI HANDLE (CreateFileW_t)(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                                      LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition,
                                      DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);

typedef WINAPI HANDLE (CreateFileA_t)(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                                      LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition,
                                      DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);

typedef void (ReplacePathA_t)(const char *target_path, const char *source_path);

typedef WINAPI HANDLE (FindFirstFileW_t)(LPCWSTR lpFileName, LPWIN32_FIND_DATAW lpFindFileData);

typedef WINAPI BOOL (FindNextFileW_t)(HANDLE hFindFile, LPWIN32_FIND_DATAW lpFindFileData);

typedef WINAPI BOOL (FindClose_t)(HANDLE hFindFile);

typedef WINAPI BOOL (CloseHandle_t)(HANDLE hObject);

extern LoadLibraryW_t *execexe_LoadLibraryW;
extern GetProcAddress_t *execexe_GetProcAddress;
extern CreateFileW_t *execexe_CreateFileW;
extern ReplacePathA_t *execexe_ReplacePathA;
extern FindFirstFileW_t *execexe_FindFirstFileW;
extern FindNextFileW_t *execexe_FindNextFileW;
extern FindClose_t *execexe_FindClose;
extern CloseHandle_t *execexe_CloseHandle;

BOOL execexe_pre_init();
BOOL execexe_init(HMODULE module);
