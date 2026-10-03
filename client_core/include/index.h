#ifndef UCSB_INDEX_PRIVATE_H
#define UCSB_INDEX_PRIVATE_H

#include <stdbool.h>

typedef struct {
    char path[512];
    char type[32];
    bool required;
} BackupPath;

typedef struct {
    char id[64];
    char name[128];
    BackupPath paths[10];
    int pathCount;
} software;

void sqlite3_init(const char *db_path); // Initialize the SQLite database and create necessary tables if they don't exist
int loadindex(const char *filename, const char *db_path, char *json_hash); // Load index data from a JSON file into the database
void loadindex2db(software sw, const char *db_path, char *json_hash); // Load index data into the database
int get_index_sha256(const char *db_path, char *output_buffer); // Get the existing index.json SHA-256 hash from the database
int update_index_sha256(const char *db_path, const char *json_hash); // Update the index.json SHA-256 hash in the database
int sqlite3_clear_tables(const char *db_path); //clear all forms in the database

#endif





