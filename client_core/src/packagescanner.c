#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ucsb.h"
#include "utils.h"
#include "packagescanner.h"


OS_ID dsystem(char *os_id, size_t os_id_size)
{
    FILE *fp = fopen(OS_RELEASE_PATH, "r");

    if (!fp)
    {
        ucs_log(LOG_FILE, LOG_ERROR,
                "PACKAGE_SCANNER",
                _("Open /etc/os-release ERROR"));

        return -1;
    }

    char line[128];

    while (fgets(line, sizeof(line), fp))
    {
        if (strncmp(line, "ID=", 3) == 0)
        {
            line[strcspn(line, "\n")] = '\0';

            if (strlen(line + 3) >= os_id_size)
            {
                fclose(fp);
                return -1;
            }

            strcpy(os_id, line + 3);

            fclose(fp);

            ucs_log(LOG_FILE, LOG_INFO,
                    "PACKAGE_SCANNER",
                    _("OS ID: %s"),
                    os_id);
            if (strcmp(os_id, "arch") == 0) {
                return ARCH;
            } else if (strcmp(os_id, "debian") == 0) {
                return DEBIAN;
            } else if (strcmp(os_id, "ubuntu") == 0) {
                return UBUNTU;
            } else if (strcmp(os_id, "centos") == 0) {
                return CENTOS;
            } else if (strcmp(os_id, "fedora") == 0) {
                return FEDORA;
            } else if (strcmp(os_id, "rhel") == 0) {
                return RHEL;
            } else if (strcmp(os_id, "suse") == 0) {
                return SUSE;
            } else {
                ucs_log(LOG_FILE, LOG_ERROR,
                        "PACKAGE_SCANNER",
                        _("Unsupported OS ID: %s"),
                        os_id);
                return -1;
            }

            return 0;
        }
    }
    

    fclose(fp);

    ucs_log(LOG_FILE, LOG_ERROR,
            "PACKAGE_SCANNER",
            _("Failed to find OS ID"));

    return -1;
}

int scan_packages(OS_ID os_id) {
    switch (os_id)
    {
    case ARCH:  

        break;
    case DEBIAN:

        break;
    case UBUNTU:

        break;
    case CENTOS:

        break;
    case FEDORA:

        break;
    case RHEL:

        break;
    case SUSE:
    
        break;

    default:
        break;
    }
   return 0; 
}
