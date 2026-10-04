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

OS_ID dsystem(char *os_id, size_t os_id_size);
int scan_packages(OS_ID os_id);

#endif