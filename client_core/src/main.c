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

int ucsb_backup(void)
{
    return 0;
}

typedef enum {
    PACKAGE_ADDED,
    PACKAGE_REMOVED,
    PACKAGE_VERSION_CHANGED
} PackageChangeType;

static void report_package_change(
    PackageChangeType type,
    const PackageRecord *old_pkg,
    const PackageRecord *new_pkg)
{
    switch (type) {
    case PACKAGE_ADDED:
        ucs_log(LOG_FILE, LOG_INFO, "PACKAGE_CHANGE",
                _("Package added: %s %s"),
                new_pkg->id,
                new_pkg->version);
        break;
    case PACKAGE_REMOVED:
        ucs_log(LOG_FILE, LOG_INFO, "PACKAGE_CHANGE",
                _("Package removed: %s %s"),
                old_pkg->id,
                old_pkg->version);
        break;
    case PACKAGE_VERSION_CHANGED:
        ucs_log(LOG_FILE, LOG_INFO, "PACKAGE_CHANGE",
                _("Package version changed: %s: %s -> %s"),
                old_pkg->id,
                old_pkg->version,
                new_pkg->version);
        break;
    }
}

static int compare_package_id(const void *a, const void *b)
{
    const PackageRecord *pa = a;
    const PackageRecord *pb = b;

    return strcmp(pa->id, pb->id);
}

int ucsb_scanpackages(void)
{
    const char *db_path = "index.db";
    char os_id[16] = {0};
    OS_ID detected_os = dsystem(os_id, sizeof(os_id));
    PackageRecord *previous = NULL;
    PackageRecord *current = NULL;
    size_t previous_count = 0;
    size_t current_count = 0;
    size_t previous_capacity = 0;
    size_t current_capacity = 0;
    int changed = 0;
    int rc;

    sqlite3_init(db_path);

    if (detected_os < ARCH || detected_os > SUSE) {
        ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES",
                _("Failed to detect OS ID for package scan"));
        return -1;
    }

    do {
        if (previous_capacity - previous_count < 256) {
            size_t new_capacity = previous_capacity + 256;
            PackageRecord *tmp =
                realloc(previous, new_capacity * sizeof(*previous));

            if (tmp == NULL) {
                free(previous);
                ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES",
                        _("Failed to allocate memory for package records"));
                return -1;
            }
            previous = tmp;
            previous_capacity = new_capacity;
        }

        size_t batch_count = 0;
        rc = sqlite_load_package_versions(
            db_path, &previous[previous_count], 256, previous_count,
            &batch_count);
        if (rc < 0) {
            free(previous);
            ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES",
                    _("Failed to load previous package versions from %s"),
                    db_path);
            return -1;
        }
        previous_count += batch_count;
    } while (rc == 1);

    do {
        if (current_capacity - current_count < 256) {
            size_t new_capacity = current_capacity + 256;
            PackageRecord *tmp =
                realloc(current, new_capacity * sizeof(*current));

            if (tmp == NULL) {
                free(previous);
                free(current);
                ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES",
                        _("Failed to allocate memory for package records"));
                return -1;
            }
            current = tmp;
            current_capacity = new_capacity;
        }

        size_t batch_count = 0;
        rc = read_installed_packages(
            detected_os, &current[current_count], 256, current_count,
            &batch_count);
        if (rc < 0) {
            free(previous);
            free(current);
            ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES",
                    _("Failed to scan installed packages for OS ID: %s"),
                    os_id);
            return -1;
        }
        current_count += batch_count;
    } while (rc == 1);

    qsort(previous, previous_count, sizeof(*previous), compare_package_id);
    qsort(current, current_count, sizeof(*current), compare_package_id);

    size_t i = 0;
    size_t j = 0;
    while (i < previous_count && j < current_count) {
        int cmp = strcmp(previous[i].id, current[j].id);
        if (cmp < 0) {
            report_package_change(PACKAGE_REMOVED, &previous[i], NULL);
            changed = 1;
            i++;
        } else if (cmp > 0) {
            report_package_change(PACKAGE_ADDED, NULL, &current[j]);
            changed = 1;
            j++;
        } else {
            if (compare_version_strings(previous[i].version,
                                        current[j].version) != 0) {
                report_package_change(
                    PACKAGE_VERSION_CHANGED, &previous[i], &current[j]);
                changed = 1;
            }
            i++;
            j++;
        }
    }

    while (i < previous_count) {
        report_package_change(PACKAGE_REMOVED, &previous[i], NULL);
        changed = 1;
        i++;
    }
    while (j < current_count) {
        report_package_change(PACKAGE_ADDED, NULL, &current[j]);
        changed = 1;
        j++;
    }

    if (sqlite_clear_package_versions(db_path) != 0) {
        free(previous);
        free(current);
        ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES",
                _("Failed to clear old package versions from %s"), db_path);
        return -1;
    }

    if (sqlite_save_package_versions(
            db_path, current, current_count, os_id) != 0) {
        free(previous);
        free(current);
        ucs_log(LOG_FILE, LOG_ERROR, "SCAN_PACKAGES",
                _("Failed to save package versions to %s"), db_path);
        return -1;
    }

    if (changed) {
        ucs_log(LOG_FILE, LOG_INFO, "SCAN_PACKAGES",
                _("Package inventory changed for OS %s"), os_id);
    } else {
        ucs_log(LOG_FILE, LOG_INFO, "SCAN_PACKAGES",
                _("Package inventory unchanged for OS %s"), os_id);
    }

    free(previous);
    free(current);
    return 0;
}

int ucsb_restore(void)
{
    return 0;
}

int ucsb_collect(void)
{
    return 0;
}

int ucsb_loadindex(const char *filename, const char *db_path)
{
    char file_hash[65] = {0};
    char stored_hash[65] = {0};
    int hash_status;

    if (calculate_file_sha256(filename, file_hash, sizeof(file_hash)) != 0) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX",
                _("Failed to calculate SHA-256 hash for index file: %s"),
                filename);
        return -1;
    }

    sqlite3_init(db_path);
    hash_status = get_index_sha256(db_path, stored_hash);
    if (hash_status < 0) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX",
                _("SQL database err: failed to get index SHA-256 hash from %s"),
                db_path);
        return -1;
    }

    if (stored_hash[0] != '\0' && strcmp(file_hash, stored_hash) == 0) {
        return 0;
    }

    if (sqlite3_clear_tables(db_path) != 0) {
        return -1;
    }
    return loadindex(filename, db_path, file_hash);
}
