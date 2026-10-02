#ifndef UCSB_UTILS_H
#define UCSB_UTILS_H
#define LOG_FILE "client.log"

//define level of log messages



extern int Command_line_output;//need to define this variable in one of your source files

#include "ucsb.h"

void ucs_log(const char *log_file_path, LogLevel level, const char *module, const char *format, ...) 
    __attribute__ ((format (printf, 4, 5)));

#endif