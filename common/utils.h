#define CONFIG_FILE "config.json"
#ifndef UCSB_UTILS_H
#define UCSB_UTILS_H

//定義日誌級別
typedef enum {
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} LogLevel;


void ucs_log(const char *log_file_path, LogLevel level, const char *module, const char *format, ...) 
    __attribute__ ((format (printf, 4, 5)));

#endif