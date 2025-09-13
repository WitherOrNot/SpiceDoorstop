#pragma once

#include <windows.h>
#include <stdint.h>

typedef int32_t avs_error_t;
typedef avs_error_t (VFS_MOUNT_T)(const char *mntpoint, const char *fsroot, const char *fstype, const char *mntopt);

extern VFS_MOUNT_T *vfs_mount;

BOOL avs_init();

void log_misc(const char *fmt, ...);
void log_info(const char *fmt, ...);
void log_error(const char *fmt, ...);
void log_fatal(const char *fmt, ...);
