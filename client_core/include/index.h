#ifndef UCSB_INDEX_H
#define UCSB_INDEX_H

/*
typedef struct {
    char id[64];
    char path[512];
    char type[32];
} Task;
*/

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
int loadindex(const char* filename, const char *db_path);
//void AddTask(software sw, Task* tasklist,  int PATHj);
void loadindex2db(software sw, const char *db_path);

#endif

#ifndef GETTEXT_H
#define GETTEXT_H

#include <libintl.h>
#include <locale.h>

#define _(STRING) gettext(STRING)

#endif

#ifndef UCSB_LOG_H
#define UCSB_LOG_H

#include "../../common/utils.h"

#endif