#pragma once

#include <windows.h>
#include <stdbool.h>
#include <stdlib.h>

wchar_t *widen(const char *str);

char *narrow(const wchar_t *str);

char *ws2s(const wchar_t *wstr);
