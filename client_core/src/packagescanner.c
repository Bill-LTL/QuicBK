#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ucsb.h"
#include "utils.h"
#include "packagescanner.h"


int dsystem(char *os_id, size_t os_id_size)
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

            return 0;
        }
    }

    fclose(fp);

    ucs_log(LOG_FILE, LOG_ERROR,
            "PACKAGE_SCANNER",
            _("Failed to find OS ID"));

    return -1;
}

int scan_packages(char* os_id) {
   return 0; 
}
