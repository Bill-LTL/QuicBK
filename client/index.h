#ifndef INDEX_H
#define INDEX_H

typedef struct {
    char id[64];
    char path[512];
    char type[32];
} Task;

typedef struct {
    char path[512];
    char type[32];
    bool required;
} BackupPath;

typedef struct {
    char id[64];
    char name[128];
    BackupPath paths[64];
} software;

int loadindex(char *filename,Task* tasklist);
void AddTask(software sw, Task* tasklist, int TASK, int PATHj);

#endif