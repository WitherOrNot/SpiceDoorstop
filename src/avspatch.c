#include "avspatch.h"

#include <psapi.h>
#include <stdint.h>

// this patch adds support for characters in paths that are not allowed by default in avs
// specifically: !#%&'(),;=[]^`{}

static const uint8_t FROM_BYTES[] = {0x01, 0x00, 0x00, 0x00, 0x11, 0xE8, 0xFF, 0x07,
                                     0xFF, 0xFF, 0xFF, 0x87, 0xFE, 0xFF, 0xFF, 0x47};
static const uint8_t TO_BYTES[] = {0x01, 0x00, 0x00, 0x00, 0xFB, 0xFB, 0xFF, 0x2F,
                                   0xFF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xFF, 0x6F};

BOOL avspatch_init() {
    HMODULE module = GetModuleHandleA("avs2-core.dll");
    if (module == NULL) {
        return FALSE;
    }

    MODULEINFO moduleinfo;
    memset(&moduleinfo, 0, sizeof(MODULEINFO));
    if (!GetModuleInformation(GetCurrentProcess(), module, &moduleinfo, sizeof(MODULEINFO))) {
        return FALSE;
    }

    uint8_t *base = (uint8_t *) moduleinfo.lpBaseOfDll;
    uint8_t *end = (uint8_t *) moduleinfo.lpBaseOfDll + moduleinfo.SizeOfImage;

    for (uint8_t *cur = base; cur < end - sizeof(FROM_BYTES); cur++) {
        if (memcmp(cur, FROM_BYTES, sizeof(FROM_BYTES)) != 0) {
            continue;
        }

        DWORD flOldProtect = 0;
        BOOL result = VirtualProtect(cur, sizeof(FROM_BYTES), PAGE_EXECUTE_READWRITE, &flOldProtect);
        if (!result) {
            return FALSE;
        }

        memcpy(cur, TO_BYTES, sizeof(FROM_BYTES));
        VirtualProtect(cur, sizeof(FROM_BYTES), flOldProtect, NULL);
        return TRUE;
    }

    return FALSE;
}
