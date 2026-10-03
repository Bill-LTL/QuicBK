#ifndef UCSB_UTILS_H
#define UCSB_UTILS_H
#define LOG_FILE "client.log"

//define level of log messages
#include "ucsb.h"


extern int Command_line_output;//need to define this variable in one of your source files

int calculate_file_sha256(const char *file_path, char *output_buffer, size_t output_buffer_size);

void ucs_log(const char *log_file_path, LogLevel level, const char *module, const char *format, ...) 
    __attribute__ ((format (printf, 4, 5)));

#endif