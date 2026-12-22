#include <windows.h>
#include <wchar.h>
#include <pathcch.h>

#include "execexe.h"
#include "mono.h"
#include "hook.h"
#include "dirhook.h"
#include "util.h"
#include "avs.h"
#include "avspatch.h"
#include "config.h"

#define MONO_DEBUG_ARG_START "--debugger-agent=transport=dt_socket,server=y,address="
#define MONO_DEBUG_NO_SUSPEND_NET35 ",suspend=n,defer=y"

static void *(*mono_jit_init_version_orig)(const char *, const char *);
static void *mono_jit_init_version_hook(const char *root_domain_name, const char *runtime_version);

static void (*mono_jit_parse_options_orig)(int, const char**);
static void mono_jit_parse_options_hook(int argc, const char** argv);

static void *(*mono_debug_init_orig)(MonoDebugFormat format);
static void *mono_debug_init_hook(MonoDebugFormat format);

static ReplacePathA_t *execexe_ReplacePathA_orig;
static void execexe_ReplacePathA_hook(const char *target_path, const char *source_path);

static LoadLibraryW_t *execexe_LoadLibraryW_orig;
static HMODULE execexe_LoadLibraryW_hook(LPCWSTR lpLibFileName);

static void doorstop_invoke(void *domain);
static BOOL init();

static bool mono_debug_init_called;

static void mono_jit_parse_options_hook(int argc, const char** argv) {
    char* debug_options = getenv(TEXT("DNSPY_UNITY_DBG2"));
    if (debug_options) {
        cfg.debug_enable = TRUE;
    }

    if (cfg.debug_enable) {
        log_info("configuring mono debug server\n");

        int size = argc + 1;
        const char** new_argv = calloc(size, sizeof(char*));
        memcpy(new_argv, argv, argc * sizeof(char*));

        //check if debug options are already set by env variable, if not, build it from config
        if (!debug_options) {
            size_t debug_args_len = strlen(MONO_DEBUG_ARG_START) +
                                    wcslen(cfg.debug_address);
            if (!cfg.debug_suspend) {
                debug_args_len += strlen(MONO_DEBUG_NO_SUSPEND_NET35);
            }

            debug_options = calloc(debug_args_len + 1, sizeof(wchar_t));
            strcat(debug_options, MONO_DEBUG_ARG_START);

            char* temp_address = narrow(cfg.debug_address);
            strcat(debug_options, temp_address);
            free(temp_address);

            if (!cfg.debug_suspend) {
                strcat(debug_options, MONO_DEBUG_NO_SUSPEND_NET35);
            }
            log_info("debug options from config: %s\n", debug_options);
        } else
            log_info("debug options from env DNSPY_UNITY_DBG2: %s\n",
                    debug_options);

        new_argv[argc] = debug_options;
        /*
        log_info("Unity: mono_jit_parse_options argc: %d\n", size);
        log_info("Unity: mono_jit_parse_options argv:\n");
        for (int i = 0; i < size; i++) {
            log_info("  %d: %s\n", i, new_argv[i]);
        }
        log_info("\n");
        */
        mono_jit_parse_options_orig(size, new_argv);
        free(debug_options);
        free(new_argv);
    } else {
        mono_jit_parse_options_orig(argc, argv);
    }
}

static void *mono_jit_init_version_hook(const char *root_domain_name, const char *runtime_version) {
    log_info("starting mono domain \"%s\"", root_domain_name);

    LPWSTR assembly_rootdir = widen(mono_assembly_getrootdir());
    SetEnvironmentVariableW(L"DOORSTOP_DLL_SEARCH_DIRS", assembly_rootdir);
    free(assembly_rootdir);
    
    mono_jit_parse_options_hook(0, NULL);
    
    bool debugger_already_enabled = mono_debug_init_called;
    if (mono_debug_enabled) {
        debugger_already_enabled |= mono_debug_enabled();
    }

    if (!debugger_already_enabled) {
        log_info("detected mono debugger is not initialized; initialized it\n");
        mono_debug_init_hook(MONO_DEBUG_FORMAT_MONO);
    }

    void *domain = mono_jit_init_version_orig(root_domain_name, runtime_version);

    doorstop_invoke(domain);
    return domain;
}

static void *mono_debug_init_hook(MonoDebugFormat format) {
    log_info("start mono debug init with format %d\n",format);
    mono_debug_init_called = true;
    void* domain = mono_debug_init_orig(format);
    return domain;
}

static void doorstop_invoke(void *domain) {
    if (GetEnvironmentVariableW(L"DOORSTOP_INITIALIZED", NULL, 0) != 0) {
        log_info("doorstop is already initialized");
        return;
    }

    SetEnvironmentVariableW(L"DOORSTOP_INITIALIZED", L"TRUE");

    mono_thread_set_main(mono_thread_current());

    if (mono_domain_set_config) {
#define CONFIG_EXT L".config"

        wchar_t config_path[MAX_PATH];
        size_t config_path_len = GetModuleFileNameW(NULL, config_path, MAX_PATH);
        wchar_t *folder_name = wcsdup(config_path);

        PathCchRemoveFileSpec(folder_name, config_path_len + 1);
        wmemcpy(config_path + config_path_len, CONFIG_EXT, sizeof(CONFIG_EXT) / sizeof(CONFIG_EXT[0]));

        char *config_path_n = narrow(config_path);
        char *folder_name_n = narrow(folder_name);

        log_info("setting config paths: base dir: %s; config path: %s", folder_name_n, config_path_n);

        mono_domain_set_config(domain, folder_name_n, config_path_n);

        free(folder_name);
        free(config_path_n);
        free(folder_name_n);

#undef CONFIG_EXT
    }

    SetEnvironmentVariableW(L"DOORSTOP_INVOKE_DLL_PATH", cfg.target_assembly);

    char *assembly_dir = mono_assembly_getrootdir();
    log_info("assembly directory: %s", assembly_dir);

    SetEnvironmentVariableA("DOORSTOP_MANAGED_FOLDER_DIR", assembly_dir);

    wchar_t app_path[MAX_PATH];
    GetModuleFileNameW(NULL, app_path, MAX_PATH);
    SetEnvironmentVariableW(L"DOORSTOP_PROCESS_PATH", app_path);

    char *dll_path = narrow(cfg.target_assembly);
    log_info("loading assembly: %s", dll_path);

    void *assembly = mono_domain_assembly_open(domain, dll_path);
    if (!assembly) {
        log_error("failed to load assembly");
        free(dll_path);
        return;
    }

    void *image = mono_assembly_get_image(assembly);

    if (!image) {
        log_error("assembly image doesn't exist");
        free(dll_path);
        return;
    }

    // BepInEx 5.4.23 has upgrade its doorstop version,
    // which forces entrypoint to Doorstop.Entrypoint:Start

    void *desc = mono_method_desc_new("Doorstop.Entrypoint:Start", TRUE);
    void *method = mono_method_desc_search_in_image(desc, image);

    if (!method) {
        // Fallback to old entrypoint definition.

        desc = mono_method_desc_new("*:Main", FALSE);
        method = mono_method_desc_search_in_image(desc, image);
    }

    if (!method) {
        log_error("assembly does not have a valid entrypoint.");
        free(dll_path);
        return;
    }

    void *signature = mono_method_signature(method);
    UINT32 params = mono_signature_get_param_count(signature);
    void **args = NULL;

    if (params == 1) {
        // If there is a parameter, it's most likely a string[].
        void *args_array = mono_array_new(domain, mono_get_string_class(), 0);
        args = malloc(sizeof(void *) * 1);
        args[0] = args_array;
    }

    log_info("invoking method %p", method);

    void *exc = NULL;
    mono_runtime_invoke(method, NULL, args, &exc);

    if (exc) {
        log_error("error invoking method!");

        void *ex_class = mono_get_exception_class();
        void *to_string_desc = mono_method_desc_new("*:ToString()", FALSE);
        void *to_string_method = mono_method_desc_search_in_class(to_string_desc, ex_class);

        mono_method_desc_free(to_string_desc);

        if (to_string_method) {
            void *real_to_string_method = mono_object_get_virtual_method(exc, to_string_method);
            void *exc2 = NULL;
            void *str = mono_runtime_invoke(real_to_string_method, exc, NULL, &exc2);

            if (!exc2) {
                char *exc_str = mono_string_to_utf8(str);
                log_error("error message: %s\n", exc_str);
            }
        }
    }

    mono_method_desc_free(desc);
    free(dll_path);

    if (args) {
        free(args);
        args = NULL;
    }
}

static HMODULE execexe_LoadLibraryW_hook(LPCWSTR lpLibFileName) {
    static BOOL hook_init = FALSE;

    HMODULE module = execexe_LoadLibraryW_orig(lpLibFileName);
    if (hook_init || !module)
        return module;

    FARPROC mono_jit_init_version_proc = execexe_GetProcAddress(module, "mono_jit_init_version");
    FARPROC mono_jit_parse_options_proc = execexe_GetProcAddress(module, "mono_jit_parse_options");
    FARPROC mono_debug_init_proc = execexe_GetProcAddress(module, "mono_debug_init");
    
    if (mono_jit_init_version_proc && mono_jit_parse_options_proc && mono_debug_init_proc) {
        hook_init = TRUE;

        load_mono_functions(module);
        execexe_init(module);
        dirhook_init();

        if (cfg.avspatch_enabled) {
            if (avspatch_init()) {
                log_info("avs patched successfully");
            } else {
                log_error("avs patch failed");
            }
        }

        hook_trampoline(mono_jit_init_version_proc, &mono_jit_init_version_hook,
                        (LPVOID *) &mono_jit_init_version_orig);
        hook_trampoline(mono_jit_parse_options_proc, &mono_jit_parse_options_hook,
                        (LPVOID *) &mono_jit_parse_options_orig);
        hook_trampoline(mono_debug_init_proc, &mono_debug_init_hook,
                        (LPVOID *) &mono_debug_init_orig);
    }

    return module;
}

static void execexe_ReplacePathA_hook(const char *target_path, const char *source_path) {
    static BOOL init = FALSE;
    if (!init) {
        init = TRUE;

        avs_error_t result = vfs_mount("/doorstop_root", cfg.subst_root, "fs", NULL);
        if (result <= 0) {
            log_error("failed to init path substitution");
        } else {
            execexe_ReplacePathA_orig("doorstop_root/", cfg.subst_root);
            log_info("path substitution initialized: %s", cfg.subst_root);
        }
    }

    return execexe_ReplacePathA_orig(target_path, source_path);
}

static BOOL init() {
    BOOL result;

    if (cfg.subst_enabled) {
        result = hook_trampoline(execexe_ReplacePathA, &execexe_ReplacePathA_hook,
                                 (LPVOID *) &execexe_ReplacePathA_orig);
        if (!result) {
            return FALSE;
        }
    }

    result = hook_trampoline(execexe_LoadLibraryW, &execexe_LoadLibraryW_hook,
                             (LPVOID *) &execexe_LoadLibraryW_orig);
    return result;
}

BOOL APIENTRY DllMain(HMODULE hModule,
                      DWORD ul_reason_for_call,
                      LPVOID lpReserved) {
    if (ul_reason_for_call != DLL_PROCESS_ATTACH)
        return FALSE;

    load_config();
    if (!cfg.enabled) {
        return TRUE;
    }

    if (!avs_init() || !execexe_pre_init())
        return FALSE;

    return init();
}
