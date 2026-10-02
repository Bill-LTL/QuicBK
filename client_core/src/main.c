#include "index.h"
#include "packagescanner.h"
#include <stdbool.h>
#include <stdlib.h>
#include <sqlite3.h>
#include <string.h>
#include <stdio.h>
#include "i18n.h"
#include "utils.h"

typedef void (*LogCallback)(struct LogMessage *message);

int ucsb_backup(){
    return 0;
}

int ucsb_scansys(char *os_id, size_t os_id_size)
{
    
    if (dsystem(os_id, os_id_size) != 0)
        return -1;

    return 0;
}
int ucsb_scanpackages(char* os_id) {
    return scan_packages(os_id);
}
int ucsb_restore(){
    return 0;
}
int ucsb_collect(){
    return 0;
}

int ucsb_loadindex(const char *filename, const char *db_path) {
    sqlite3_init(db_path); // Initialize the SQLite database
    return loadindex(filename, db_path);
}
void ucs_log_set_callback(LogCallback new_callback);
