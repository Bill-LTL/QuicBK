#ifndef UCSB_STORAGE_SQLITE_H
#define UCSB_STORAGE_SQLITE_H

#include <stddef.h>

#include "index.h"
#include "packagescanner.h"

void sqlite3_init(const char *db_path);// create tables if they don't exist
void loadindex2db(software sw, const char *db_path, char *json_hash);// Load data into the database
int get_index_sha256(const char *db_path, char *output_buffer);// Get the SHA256 hash of the index from the database
int update_index_sha256(const char *db_path, const char *json_hash);// Update the SHA256 hash of the index from the database
int sqlite3_clear_tables(const char *db_path);// Clear all forms in the database
int sqlite_clear_package_versions(const char *db_path);// Clear only the installed package versions table

/* Package-version storage and comparison helpers */
int sqlite_save_package_versions(const char *db_path,
                                const PackageRecord *records,
                                size_t count,
                                const char *os_id);
int sqlite_load_package_versions(const char *db_path,
                                PackageRecord *records,
                                size_t max_records,
                                size_t offset,
                                size_t *count);
int sqlite_upsert_package_version(const char *db_path,
                                 const char *package_name,
                                 const char *raw_version,
                                 const char *os_id);
int sqlite_get_package_version(const char *db_path,
                              const char *package_name,
                              char *output_raw_version,
                              size_t output_raw_size,
                              char *output_upstream,
                              size_t output_upstream_size,
                              char *output_release,
                              size_t output_release_size);
int sqlite_match_index_range(const char *db_path,
                            const char *software_id,
                            const char *installed_version,
                            int *matched);

#endif
