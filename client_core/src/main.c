#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"
#include "index.h"
#include "storage_sqlite.h"
#include "packagescanner.h"
#include "ucsb.h"
#include "versioncompare.h"

typedef void (*LogCallback)(struct LogMessage *message);

int ucsb_backup(){
    return 0;
}

int ucsb_scanpackages(void) {
    const char *db_path = "index.db";
    char os_id[16] = {0};
    OS_ID detected_os = dsystem(os_id, sizeof(os_id));
    PackageRecord previous[256] = {0};
    PackageRecord current[256] = {0};
    size_t previous_count = 0;
    size_t current_count = 0;
    int changed = 0;
    size_t i;

    if (detected_os < ARCH || detected_os > SUSE) {
        ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES", _("Failed to detect OS ID for package scan"));
        return -1;
    }

    sqlite3_init(db_path);
    sqlite_load_package_versions(db_path, previous, 256, &previous_count);

    if (read_installed_packages(detected_os, current, 256, &current_count) != 0) {
        ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES", _("Failed to scan installed packages for OS ID: %s"), os_id);
        return -1;
    }

    for (i = 0; i < current_count; i++) {
        size_t j;
        int found = 0;

        for (j = 0; j < previous_count; j++) {
            if (strcmp(current[i].id, previous[j].id) == 0) {
                found = 1;
                if (compare_version_strings(current[i].version, previous[j].version) != 0) {
                    changed = 1;
                }
                break;
            }
        }

        if (!found) {
            changed = 1;
        }
    }

    if (previous_count != current_count) {
        changed = 1;
    }

    if (sqlite_clear_package_versions(db_path) != 0) {
        ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES", _("Failed to clear old package versions from %s"), db_path);
        return -1;
    }

    if (sqlite_save_package_versions(db_path, current, current_count, os_id) != 0) {
        ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES", _("Failed to save package versions to %s"), db_path);
        return -1;
    }

    if (changed) {
        ucs_log(LOG_FILE, LOG_INFO, "SCAN_PACKAGES", _("Package inventory changed for OS %s"), os_id);
    } else {
        ucs_log(LOG_FILE, LOG_INFO, "SCAN_PACKAGES", _("Package inventory unchanged for OS %s"), os_id);
    }

    return 0;
}

int ucsb_restore(){
    return 0;
}
int ucsb_collect(){
    return 0;
}

int ucsb_loadindex(const char *filename, const char *db_path) {
    char sha256_output0[65] = {0}; // the SHA-256 hash of the index file
    char sha256_output1[65] = {0}; // the SHA-256 hash from the database
    int hash_status;

    if (calculate_file_sha256(filename, sha256_output0, sizeof(sha256_output0)) != 0) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("Failed to calculate SHA-256 hash for index file: %s"), filename);
        return -1;
    }

    sqlite3_init(db_path);
    hash_status = get_index_sha256(db_path, sha256_output1);
    if (hash_status < 0) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("SQL database err: failed to get index SHA-256 hash from %s"), db_path);
        return -1;
    }

    if (sha256_output1[0] != '\0' && strcmp(sha256_output0, sha256_output1) == 0) {
        return 0;
    }

    sqlite3_clear_tables(db_path);
    return loadindex(filename, db_path, sha256_output0);
}

int calculate_file_sha256(const char *file_path, char *output_buffer, size_t output_buffer_size);

void ucs_log_set_callback(LogCallback new_callback);
