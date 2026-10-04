#ifndef UCSB_STORAGE_SQLITE_H
#define UCSB_STORAGE_SQLITE_H

#include "index.h"

void sqlite3_init(const char *db_path);// create tables if they don't exist
void loadindex2db(software sw, const char *db_path, char *json_hash);// Load data into the database
int get_index_sha256(const char *db_path, char *output_buffer);// Get the SHA256 hash of the index from the database
int update_index_sha256(const char *db_path, const char *json_hash);// Update the SHA256 hash of the index from the database
int sqlite3_clear_tables(const char *db_path);// Clear all forms in the database

#endif
