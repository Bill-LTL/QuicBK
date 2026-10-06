#ifndef UCSB_H
#define UCSB_H

/*
 * Public API for the UCSB client library.
*/

#include <stddef.h>
#include <locale.h>
#include <libintl.h>

#ifndef _
#define _(STRING) gettext(STRING)
#endif

#define LOG_FILE "client.log"

typedef enum {
    ARCH,
    DEBIAN,
    UBUNTU,
    CENTOS,
    FEDORA,
    RHEL,
    SUSE
} OS_ID;

int ucsb_backup(void);
int ucsb_scansys(char *os_id, size_t os_id_size);
int ucsb_scanpackages(OS_ID os_id);
int ucsb_restore(void);
int ucsb_collect(void);
int ucsb_loadindex(const char *filename, const char *db_path);
int calculate_file_sha256(const char *file_path, char *output_buffer, size_t output_buffer_size);

typedef enum {
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} LogLevel;



typedef struct LogMessage {
    char timestamp[64];
    LogLevel level;
    char module[50];
    char message[256];
} LogMessage;

void ucs_log_set_callback(void (*callback)(LogMessage *message));
typedef void (*LogCallback)(struct LogMessage *message);

#endif