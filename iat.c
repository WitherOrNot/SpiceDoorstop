#include "iat.h"

#include <stdint.h>

#define RtlOffsetToPointer(B, O) ((PCHAR) (((PCHAR) (B)) + ((ULONG_PTR) (O))))

static void *pe_offset(void *ptr, size_t offset) {
    if (offset == 0) {
        return NULL;
    }

    return (uint8_t *) ptr + offset;
}

void **iat_find(HMODULE module, const char *iid_name, const char *function) {
    if (module == NULL) {
        return NULL;
    }

    const IMAGE_DOS_HEADER *pImgDosHeaders = (IMAGE_DOS_HEADER *) module;
    if (pImgDosHeaders->e_magic != IMAGE_DOS_SIGNATURE) {
        return FALSE;
    }

    // get import table
    IMAGE_NT_HEADERS *nt_headers = (IMAGE_NT_HEADERS *) (pe_offset(module, pImgDosHeaders->e_lfanew));
    IMAGE_DATA_DIRECTORY *data_dir = &nt_headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *import_table = (IMAGE_IMPORT_DESCRIPTOR *) (pe_offset(module, data_dir->VirtualAddress));

    // iterate import descriptors
    DWORD iid_count = 0;
    for (const IMAGE_IMPORT_DESCRIPTOR *iid = import_table; iid_count < data_dir->Size && iid->Name != 0; iid++) {
        iid_count++;

        // check name
        if (iid_name != NULL) {

            // get name
            const char *name = (LPCSTR) RtlOffsetToPointer(module, iid->Name);

            // skip if it's not the correct module
            if (_stricmp(name, iid_name) != 0) {
                continue;
            }
        }

        // iterate functions
        for (SIZE_T funcIdx = 0; *(funcIdx + (LPVOID *) pe_offset(module, iid->FirstThunk)) != NULL; funcIdx++) {

            // get function name
            uintptr_t *imports = (uintptr_t *)(pe_offset(module, iid->OriginalFirstThunk));
            if (imports == NULL) {
                break;
            }

            IMAGE_IMPORT_BY_NAME *import = (IMAGE_IMPORT_BY_NAME *) (pe_offset(module, imports[funcIdx]));

            volatile void *import_name = (volatile void *) import->Name;
            uintptr_t import_name_ptr = (uintptr_t) import->Name;

            // check string
            if (import_name != NULL && !IMAGE_SNAP_BY_ORDINAL(import_name_ptr)) {

                // compare function names
                if (!_stricmp(function, import->Name)) {
                    return funcIdx + (LPVOID *) pe_offset(module, iid->FirstThunk);
                }
            }
        }
    }

    // nothing found
    return NULL;
}

void *iat_get_proc(HMODULE module, const char *iid_name, const char *function) {
    void **iat_addr = iat_find(module, iid_name, function);
    if (!iat_addr) {
        return NULL;
    }

    return *iat_addr;
}
