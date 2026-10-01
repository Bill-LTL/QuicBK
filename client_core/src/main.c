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
int ucsb_restore(){
    return 0;
}
int ucsb_collect(){
    return 0;
}
int ucsb_scan(){
    return 0;
}
int ucsb_loadindex(const char *filename, const char *db_path) {
    return loadindex(filename, db_path);
}
