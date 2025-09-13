#pragma once

#include "windows.h"

void **iat_find(HMODULE module, const char *iid_name, const char *function);

void *iat_get_proc(HMODULE module, const char *iid_name, const char *function);
