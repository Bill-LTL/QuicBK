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

void sqlite3_init(const char *db_path);
int loadindex(const char *filename, const char *db_path);
void loadindex2db(software sw, const char *db_path);

#endif





