#include "dirhook.h"

#include "execexe.h"
#include "hook.h"
#include "util.h"
#include "avs.h"

#include <windows.h>
#include <winternl.h>
#include <ntstatus.h>
#include <pathcch.h>
#include <strsafe.h>
#include <stdint.h>

// NtQueryDirectoryFile, NtCreateFile are used for enumerating files in a directory in mono.
// execexe doesn't hook those functions, therefore this workaround is needed.

#define FAKE_HANDLE_MASK 0x573F000000000002
#define ADDR_MASK 0x7FFFFFFFFFFC

typedef struct {
    HANDLE hFindFile;
    WIN32_FIND_DATAW findData;
    LPWSTR fileName;
    BOOL shouldGetNext;
} FAKE_HANDLE;

typedef WINAPI NTSTATUS (NtQueryDirectoryFile_t)(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine,
                                                 PVOID ApcContext, PIO_STATUS_BLOCK IoStatusBlock,
                                                 PVOID FileInformation, ULONG Length,
                                                 FILE_INFORMATION_CLASS FileInformationClass, BOOLEAN ReturnSingleEntry,
                                                 PUNICODE_STRING FileName, BOOLEAN RestartScan);

typedef WINAPI NTSTATUS (NtCreateFile_t)(PHANDLE FileHandle, ACCESS_MASK DesiredAccess,
                                         POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock,
                                         PLARGE_INTEGER AllocationSize, ULONG FileAttributes, ULONG ShareAccess,
                                         ULONG CreateDisposition, ULONG CreateOptions, PVOID EaBuffer, ULONG EaLength);

static NtQueryDirectoryFile_t *NtQueryDirectoryFile_orig = 0;
static NtCreateFile_t *NtCreateFile_orig = 0;
static CreateFileW_t *execexe_CreateFileW_orig = 0;
static CloseHandle_t *execexe_CloseHandle_orig = 0;
static GetProcAddress_t *execexe_GetProcAddress_orig = 0;

static HMODULE ntdll = 0;

static inline LARGE_INTEGER filetime_to_int64(FILETIME *ft) {
    return (LARGE_INTEGER) (((int64_t) ft->dwHighDateTime << 32) | ft->dwLowDateTime);
}

static inline BOOL is_fake_handle(HANDLE hObject) {
    return hObject != INVALID_HANDLE_VALUE && ((uintptr_t) hObject & 0xFFFF000000000003) == FAKE_HANDLE_MASK;
}

static inline FAKE_HANDLE *fake_handle_to_addr(HANDLE hObject) {
    return (FAKE_HANDLE *) ((uintptr_t) hObject & ADDR_MASK);
}

WINAPI HANDLE execexe_CreateFileW_hook(LPCWSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode,
                                       LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition,
                                       DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {

#ifdef _DEBUG
    if (lpFileName) {
        char *aFileName = ws2s(lpFileName);
        log_misc("execexe_CreateFileW: lpFileName=%s, dwDesiredAccess=0x%X, dwShareMode=0x%X, dwCreationDisposition=0x%X, dwFlagsAndAttributes=0x%X",
                 aFileName, dwDesiredAccess, dwShareMode, dwCreationDisposition, dwFlagsAndAttributes);
        if (aFileName) {
            free(aFileName);
        }
    }
#endif

    if (lpFileName != NULL && (dwDesiredAccess & FILE_LIST_DIRECTORY) != 0 &&
        dwFlagsAndAttributes == FILE_FLAG_BACKUP_SEMANTICS) {

        FAKE_HANDLE *hdl = malloc(sizeof(FAKE_HANDLE));
        memset(hdl, 0, sizeof(FAKE_HANDLE));

        wchar_t pattern[MAX_PATH];
        HRESULT hr = StringCchPrintfW(pattern, MAX_PATH, L"%s\\*", lpFileName);
        if (hr != S_OK) {
            free(hdl);
            return INVALID_HANDLE_VALUE;
        }

        hdl->hFindFile = execexe_FindFirstFileW(pattern, &hdl->findData);
        hdl->shouldGetNext = FALSE;

        size_t fileNameSize = wcslen(lpFileName) + 1;
        wchar_t *fileNameCopy = calloc(fileNameSize, sizeof(wchar_t));
        wcscpy_s(fileNameCopy, fileNameSize, lpFileName);
        hdl->fileName = fileNameCopy;

        if (hdl->hFindFile == INVALID_HANDLE_VALUE) {
            free(fileNameCopy);
            free(hdl);
            return INVALID_HANDLE_VALUE;
        }

        return (HANDLE) ((uint64_t) hdl | FAKE_HANDLE_MASK);
    }

    return execexe_CreateFileW_orig(lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes,
                                    dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}

WINAPI NTSTATUS NtQueryDirectoryFile_hook(HANDLE FileHandle, HANDLE Event, PIO_APC_ROUTINE ApcRoutine, PVOID ApcContext,
                                          PIO_STATUS_BLOCK IoStatusBlock, PVOID FileInformation, ULONG Length,
                                          FILE_INFORMATION_CLASS FileInformationClass, BOOLEAN ReturnSingleEntry,
                                          PUNICODE_STRING FileName, BOOLEAN RestartScan) {
    if (!is_fake_handle(FileHandle)) {
        return NtQueryDirectoryFile_orig(FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock, FileInformation,
                                         Length, FileInformationClass, ReturnSingleEntry, FileName, RestartScan);
    }

    FAKE_HANDLE *hdl = fake_handle_to_addr(FileHandle);

    WIN32_FIND_DATAW *findData = &hdl->findData;
    BOOL success;

    if (!hdl->shouldGetNext) {
        hdl->shouldGetNext = TRUE;
        success = TRUE;
    } else {
        success = execexe_FindNextFileW(hdl->hFindFile, findData);
    }

    if (!success) {
        if (IoStatusBlock) {
            IoStatusBlock->Status = STATUS_NO_MORE_FILES;
            IoStatusBlock->Information = 0;
        }
        return STATUS_NO_MORE_FILES;
    }

    FILE_FULL_DIR_INFORMATION *info = (FILE_FULL_DIR_INFORMATION *) FileInformation;
    memset(info, 0, Length);

    info->CreationTime = filetime_to_int64(&findData->ftCreationTime);
    info->LastWriteTime = filetime_to_int64(&findData->ftLastWriteTime);
    info->LastAccessTime = filetime_to_int64(&findData->ftLastAccessTime);
    info->ChangeTime = info->LastWriteTime;

    info->EndOfFile = (LARGE_INTEGER) (((int64_t) findData->nFileSizeHigh << 32) | findData->nFileSizeLow);
    info->AllocationSize = info->EndOfFile;

    info->FileAttributes = findData->dwFileAttributes;
    info->FileNameLength = wcslen(findData->cFileName) * sizeof(wchar_t);

    size_t available_bytes = Length - offsetof(FILE_DIRECTORY_INFORMATION, FileName);
    if (info->FileNameLength > available_bytes) {
        if (IoStatusBlock) {
            IoStatusBlock->Status = STATUS_BUFFER_OVERFLOW;
            IoStatusBlock->Information = 0;
        }

        hdl->shouldGetNext = FALSE;
        return STATUS_BUFFER_OVERFLOW;
    }
    memcpy(info->FileName, findData->cFileName, info->FileNameLength);

    if (IoStatusBlock) {
        IoStatusBlock->Status = STATUS_SUCCESS;
        IoStatusBlock->Information = Length;
    }

    return STATUS_SUCCESS;
}

WINAPI NTSTATUS NtCreateFile_hook(PHANDLE FileHandle, ACCESS_MASK DesiredAccess,
                                  POBJECT_ATTRIBUTES ObjectAttributes, PIO_STATUS_BLOCK IoStatusBlock,
                                  PLARGE_INTEGER AllocationSize, ULONG FileAttributes, ULONG ShareAccess,
                                  ULONG CreateDisposition, ULONG CreateOptions, PVOID EaBuffer, ULONG EaLength) {
    if (!ObjectAttributes || !is_fake_handle(ObjectAttributes->RootDirectory)
        || (DesiredAccess & FILE_LIST_DIRECTORY) == 0 || (CreateOptions & FILE_DIRECTORY_FILE) == 0
        || (CreateOptions & FILE_OPEN_FOR_BACKUP_INTENT) == 0) {
        return NtCreateFile_orig(FileHandle, DesiredAccess, ObjectAttributes, IoStatusBlock, AllocationSize,
                                 FileAttributes, ShareAccess, CreateDisposition, CreateOptions, EaBuffer, EaLength);
    }

    FAKE_HANDLE *hdl = fake_handle_to_addr(ObjectAttributes->RootDirectory);

    LPWSTR fullFileName = 0;
    HRESULT hr = PathAllocCombine(hdl->fileName, ObjectAttributes->ObjectName->Buffer,
                                  0, &fullFileName);
    if (hr != S_OK) {
        if (IoStatusBlock) {
            IoStatusBlock->Status = STATUS_NOT_FOUND;
            IoStatusBlock->Information = FILE_DOES_NOT_EXIST;
        }

        return STATUS_NOT_FOUND;
    }

    HANDLE openedFile = execexe_CreateFileW_hook(fullFileName, FILE_LIST_DIRECTORY,
                                                 FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                                 0, FILE_OPEN,
                                                 FILE_FLAG_BACKUP_SEMANTICS, NULL);
    LocalFree(fullFileName);

    if (openedFile == INVALID_HANDLE_VALUE) {
        if (IoStatusBlock) {
            IoStatusBlock->Status = STATUS_NOT_FOUND;
            IoStatusBlock->Information = FILE_DOES_NOT_EXIST;
        }

        return STATUS_NOT_FOUND;
    }

    if (FileHandle) {
        *FileHandle = openedFile;
    }

    if (IoStatusBlock) {
        IoStatusBlock->Status = STATUS_SUCCESS;
        IoStatusBlock->Information = FILE_OPENED;
    }

    return STATUS_SUCCESS;
}

WINAPI BOOL execexe_CloseHandle_hook(HANDLE hObject) {
    if (!is_fake_handle(hObject)) {
        return execexe_CloseHandle_orig(hObject);
    }

    FAKE_HANDLE *hdl = fake_handle_to_addr(hObject);

    if (hdl->fileName) {
        free(hdl->fileName);
    }
    free(hdl);

    return TRUE;
}

WINAPI HANDLE execexe_GetProcAddress_hook(HMODULE hModule, LPCSTR lpProcName) {
    if (hModule != ntdll) {
        return execexe_GetProcAddress_orig(hModule, lpProcName);
    }

    if (!strcmp(lpProcName, "NtQueryDirectoryFile")) {
        return &NtQueryDirectoryFile_hook;
    }

    if (!strcmp(lpProcName, "NtCreateFile")) {
        return &NtCreateFile_hook;
    }

    if (!strcmp(lpProcName, "CreateFileW")) {
        return &execexe_CreateFileW_hook;
    }

    if (!strcmp(lpProcName, "CloseHandle")) {
        return &execexe_CloseHandle_hook;
    }

    return execexe_GetProcAddress_orig(hModule, lpProcName);
}

void dirhook_init() {
    hook_trampoline(execexe_CreateFileW, &execexe_CreateFileW_hook,
                    (LPVOID *) &execexe_CreateFileW_orig);
    hook_trampoline(execexe_CloseHandle, &execexe_CloseHandle_hook,
                    (LPVOID *) &execexe_CloseHandle_orig);

    ntdll = execexe_LoadLibraryW(L"ntdll.dll");
    NtQueryDirectoryFile_orig = (NtQueryDirectoryFile_t *) execexe_GetProcAddress(ntdll, "NtQueryDirectoryFile");
    NtCreateFile_orig = (NtCreateFile_t *) execexe_GetProcAddress(ntdll, "NtCreateFile");

    hook_trampoline(execexe_GetProcAddress, &execexe_GetProcAddress_hook,
                    (LPVOID *) &execexe_GetProcAddress_orig);
}
