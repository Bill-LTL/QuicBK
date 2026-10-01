#include "index.h"
#include "packagescanner.h"
#include <stdbool.h>
#include <stdlib.h>
#include <sqlite3.h>
#include <string.h>
#include <stdio.h>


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
    return loadindex(filename, db_path);
}
