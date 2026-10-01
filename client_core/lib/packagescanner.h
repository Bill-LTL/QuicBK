#ifndef PACKAGE_SCANNER_H
#define PACKAGE_SCANNER_H
#define OS_RELEASE_PATH "/etc/os-release"
typedef enum
{
    PKG_PACMAN,
    PKG_DPKG,
    PKG_RPM,
    PKG_UNKNOWN

} PackageManager;

int dsystem(char* os_id);

int scan_packages(char* os_id);

#endif

#ifndef GETTEXT_H
#define GETTEXT_H

#include <libintl.h>
#include <locale.h>

#define _(STRING) gettext(STRING)

#endif

#ifndef UCSB_LOG_H
#define UCSB_LOG_H

#include "../../common/utils.h"

#endif