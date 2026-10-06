#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"
#include "index.h"
#include "storage_sqlite.h"
#include "packagescanner.h"
#include "ucsb.h"

typedef void (*LogCallback)(struct LogMessage *message);

int ucsb_backup(){
    return 0;
}

int ucsb_scansys(char *os_id, size_t os_id_size){
    
    if (dsystem(os_id, os_id_size) != 0)
        return -1;

    return 0;
}
int ucsb_scanpackages(OS_ID os_id) {
    return scan_packages(os_id);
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
    
    if(calculate_file_sha256(filename, sha256_output0, sizeof(sha256_output0)) != 0) {// Calculate the SHA-256 hash of the index file
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("Failed to calculate SHA-256 hash for index file: %s"), filename);
        return -1;
    }
    if(get_index_sha256(db_path, sha256_output1) != 0) {// Get the existing index.json SHA-256 hash from the database
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("SQL database err:failed to get index SHA-256 hash from %s"), db_path);
        return -1;
    }
    if(strcmp(sha256_output0, sha256_output1) == 0) {
        return 0;
    }
    sqlite3_init(db_path);
    sqlite3_clear_tables(db_path); // Clear the existing index data in the database    
    return loadindex(filename, db_path, sha256_output0);
}

int calculate_file_sha256(const char *file_path, char *output_buffer, size_t output_buffer_size);

void ucs_log_set_callback(LogCallback new_callback);
