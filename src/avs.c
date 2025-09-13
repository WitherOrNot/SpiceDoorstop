#include "avs.h"

#include <windows.h>
#include <stdarg.h>
#include <stdio.h>

#define TAG "doorstop"

typedef enum {
    AVS_LOG_LEVEL_FATAL = 1,
    AVS_LOG_LEVEL_ERROR = 2,
    AVS_LOG_LEVEL_WARN = 3,
    AVS_LOG_LEVEL_INFO = 4
} AVS_LOG_LEVEL;

typedef void (AVS_LOGV_T)(AVS_LOG_LEVEL, const char *, const char *, va_list);

static AVS_LOGV_T *avs_logv = 0;

VFS_MOUNT_T *vfs_mount;

BOOL avs_init() {
    HMODULE avs = LoadLibraryA("avs2-core.dll");
    if (!avs)
        return FALSE;

    avs_logv = (AVS_LOGV_T *) GetProcAddress(avs, "XCgsqzn0000179");
    if (!avs_logv)
        return FALSE;

    vfs_mount = (VFS_MOUNT_T *) GetProcAddress(avs, "XCgsqzn000004b");
    if (!vfs_mount)
        return FALSE;

    return TRUE;
}

static inline void log_internal(AVS_LOG_LEVEL level, const char *sect, const char *format, va_list va) {
    if (avs_logv) {
        avs_logv(level, sect, format, va);
    } else {
        vprintf(format, va);
    }
}

void log_misc(const char *fmt, ...) {
    va_list va;
    va_start(va, fmt);
    log_internal(AVS_LOG_LEVEL_INFO, TAG, fmt, va);
}

void log_info(const char *fmt, ...) {
    va_list va;
    va_start(va, fmt);
    log_internal(AVS_LOG_LEVEL_WARN, TAG, fmt, va);
}

void log_error(const char *fmt, ...) {
    va_list va;
    va_start(va, fmt);
    log_internal(AVS_LOG_LEVEL_ERROR, TAG, fmt, va);
}

void log_fatal(const char *fmt, ...) {
    va_list va;
    va_start(va, fmt);
    log_internal(AVS_LOG_LEVEL_FATAL, TAG, fmt, va);
}
