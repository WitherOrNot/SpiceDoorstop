#pragma once

#include <windows.h>

BOOL hook_trampoline(void *pTarget, void *pDetour, void **ppOriginal);

BOOL hook_iat(HMODULE module, const char *iid_name, const char *function, void *pDetour, void **ppOriginal);
