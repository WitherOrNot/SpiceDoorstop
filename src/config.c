#include "config.h"

#include "util.h"

#define CONFIG_NAME L"doorstop_config.ini"
#define STR_EQUAL(str1, str2) (lstrcmpiW(str1, str2) == 0)

config cfg;

static wchar_t *get_ini_string(const wchar_t *path, const wchar_t *section,
                               const wchar_t *key, const wchar_t *default_val) {
    wchar_t *buf = calloc(1024, sizeof(wchar_t));
    GetPrivateProfileStringW(section, key, default_val,
                             buf, 1024, path);

    return buf;
}

static BOOL get_ini_bool(const wchar_t *path, const wchar_t *section,
                         const wchar_t *key, BOOL default_val) {
    wchar_t *enabled = get_ini_string(path, section, key, default_val ? L"true" : L"false");

    BOOL result;
    if (STR_EQUAL(enabled, L"true")) {
        result = TRUE;
    } else {
        result = FALSE;
    }
    free(enabled);

    return result;
}

void load_config() {
    wchar_t path[1024];
    GetFullPathNameW(CONFIG_NAME, 1024, path, NULL);

    init_config_defaults();

    cfg.enabled = get_ini_bool(path, L"General", L"enabled", FALSE);
    cfg.target_assembly = get_ini_string(path, L"General", L"target_assembly", NULL);
    cfg.subst_enabled = get_ini_bool(path, L"General", L"subst_enabled", FALSE);

    wchar_t *target_root = get_ini_string(path, L"General", L"subst_root", NULL);
    char *target_root_a = ws2s(target_root);
    cfg.subst_root = target_root_a;
    free(target_root);

    cfg.avspatch_enabled = get_ini_bool(path, L"General", L"avspatch_enabled", FALSE);

    cfg.debug_enable = get_ini_bool(path, L"General", L"debug_enable", FALSE);
    cfg.debug_suspend = get_ini_bool(path, L"General", L"debug_suspend", FALSE);
    cfg.debug_address = get_ini_string(path, L"General", L"debug_address", NULL);
}

void init_config_defaults() {
    cfg.enabled = FALSE;
    cfg.target_assembly = NULL;
    cfg.subst_enabled = FALSE;
    cfg.subst_root = NULL;
    cfg.avspatch_enabled = FALSE;
}
