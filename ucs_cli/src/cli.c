#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

#include "ucsb.h"
#include "cli.h"

void cli_log(LogMessage *message) {
        printf("\033[33m[%s]\033[0m", message->timestamp);
        switch (message->level) {
            case LOG_INFO:
                printf("\033[34m[INFO]");
                break;
            case LOG_WARN:
                printf("\033[33m[WARN]");
                break;
            case LOG_ERROR:
                printf("\033[31m[ERROR]");
                break;
            default:
                printf("\033[33m[UNKNOWN]\033[0m");
                break;
        }
        printf("[%s]" ,message->module);
        printf("\033[0m > ");
        printf("%s", message->message); //輸出到終端機
        printf("\033[0m\n");
        
}