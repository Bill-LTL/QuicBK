#ifndef UCSB_PACKAGE_SCANNER_PRIVATE_H
#define UCSB_PACKAGE_SCANNER_PRIVATE_H

/*
 * Private implementation details for OS/package detection.
 * The shared API belongs in ucsb.h.
 */

#include <stddef.h>
#include "ucsb.h"

#define OS_RELEASE_PATH "/etc/os-release"

typedef enum {
    PKG_PACMAN,
    PKG_DPKG,
    PKG_RPM,
    PKG_UNKNOWN
} PackageManager;

typedef struct {
    char id[128];
    char version[64];
} PackageRecord;

OS_ID dsystem(char *os_id, size_t os_id_size);
int read_installed_packages(OS_ID os_id,
                            PackageRecord *records,
                            size_t max_records,
                            size_t offset,
                            size_t *count);
int scan_packages(OS_ID os_id);

#endif