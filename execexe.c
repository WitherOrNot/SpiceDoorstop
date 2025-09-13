#include "execexe.h"

#include "iat.h"

LoadLibraryW_t *execexe_LoadLibraryW;
GetProcAddress_t *execexe_GetProcAddress;
ReplacePathA_t *execexe_ReplacePathA;
CreateFileW_t *execexe_CreateFileW;
FindFirstFileW_t *execexe_FindFirstFileW;
FindNextFileW_t *execexe_FindNextFileW;
FindClose_t *execexe_FindClose;
CloseHandle_t *execexe_CloseHandle;

CreateFileW_t *execexe_CreateFileW_orig;

BOOL execexe_pre_init() {
    HMODULE execexe;

    execexe = LoadLibraryA("execexe.dll");
    if (!execexe)
        return FALSE;

    execexe_LoadLibraryW = (LoadLibraryW_t *) GetProcAddress(execexe, MAKEINTRESOURCE(34));
    execexe_GetProcAddress = (GetProcAddress_t *) GetProcAddress(execexe, MAKEINTRESOURCE(27));
    execexe_ReplacePathA = (ReplacePathA_t *) GetProcAddress(execexe, MAKEINTRESOURCE(36));

    return TRUE;
}

BOOL execexe_init(HMODULE module) {
    execexe_FindFirstFileW = iat_get_proc(module, "kernel32.dll", "FindFirstFileW");
    execexe_FindNextFileW = iat_get_proc(module, "kernel32.dll", "FindNextFileW");
    execexe_FindClose = iat_get_proc(module, "kernel32.dll", "FindClose");
    execexe_CreateFileW = iat_get_proc(module, "kernel32.dll", "CreateFileW");
    execexe_CloseHandle = iat_get_proc(module, "kernel32.dll", "CloseHandle");

    return execexe_FindFirstFileW && execexe_FindNextFileW && execexe_FindClose
           && execexe_CreateFileW && execexe_CloseHandle;
}
