#ifndef UCSB_INDEX_PRIVATE_H
#define UCSB_INDEX_PRIVATE_H

#include <stdbool.h>

typedef struct {
    char path[512];
    char type[32];
    bool required;
} BackupPath;

typedef struct {
    char range[64];
    BackupPath paths[10];
    int pathCount;
} Range;

typedef struct {
    char id[64];
    char name[128];
    Range ranges[10];
    int rangeCount;
} software;

int loadindex(const char *filename, const char *db_path, char *json_hash); // Load index data from a JSON file into the database

#endif





