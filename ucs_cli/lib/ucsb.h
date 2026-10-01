#ifndef UCSB_H
#define UCSB_H

#include <stddef.h>

int ucsb_backup(void);

int ucsb_scansys(char *os_id, size_t os_id_size);

int ucsb_scanpackages(char *os_id);

int ucsb_restore(void);

int ucsb_collect(void);

int ucsb_loadindex(const char *filename, const char *db_path);

#endif