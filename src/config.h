#pragma once

#include <windows.h>

typedef struct {
    BOOL enabled;
    wchar_t *target_assembly;
    BOOL subst_enabled;
    char *subst_root;
    BOOL avspatch_enabled;
    BOOL debug_enable;
    BOOL debug_suspend;
    wchar_t *debug_address;
} config;

extern config cfg;

void load_config();

void init_config_defaults();
