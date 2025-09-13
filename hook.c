#include "hook.h"

#include "iat.h"

#include <MinHook.h>

BOOL hook_trampoline(void *pTarget, void *pDetour, void **ppOriginal) {
    static BOOL init = FALSE;

    if (!init) {
        if (MH_Initialize() != MH_OK) {
            return FALSE;
        }
        init = TRUE;
    }

    if (MH_CreateHook(pTarget, pDetour, ppOriginal) != MH_OK) {
        return FALSE;
    }
    if (MH_EnableHook(pTarget) != MH_OK) {
        return FALSE;
    }

    return TRUE;
}

BOOL hook_iat(HMODULE module, const char *iid_name, const char *function, void *pDetour, void **ppOriginal) {
    void **func_addr = iat_find(module, iid_name, function);
    if (func_addr == NULL) {
        return FALSE;
    }

    DWORD flOldProtect = 0;
    BOOL result = VirtualProtect(func_addr, sizeof(void *), PAGE_EXECUTE_READWRITE, &flOldProtect);
    if (!result) {
        return FALSE;
    }

    *ppOriginal = *func_addr;
    *func_addr = pDetour;

    VirtualProtect(func_addr, sizeof(void *), flOldProtect, NULL);

    return TRUE;
}
