#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <locale.h>
#include <libintl.h>
#include "i18n.h"
#include "ucsb.h"


int Command_line_output = 0; // Global variable to control command line output

int main(int argc, char **argv) {
    void cli_log(LogMessage *message);
    ucs_log_set_callback(cli_log); // Set the callback for logging
    Command_line_output = 1; // Enable command line output for logging
    
    setlocale(LC_ALL, "");

    bindtextdomain("ucsb", "./locale");
    textdomain("ucsb");

    char os_id[16] = {0};
    ucsb_scansys(os_id, sizeof(os_id));
    ucsb_scanpackages(os_id);
    ucsb_loadindex("index.json", "tasks.db");

    



    printf("locale: %s\n", setlocale(LC_MESSAGES, NULL));
    printf("translation: %s\n", _("Task list:"));

/*   printf("任務列表:\n");
    for (int i = 0; i < 64; i++) {
        if (tasklist[i].id[0] != '\0') {
            printf("任務 %d:\n", i + 1);
            printf("    軟件ID: %s\n", tasklist[i].id);
            printf("    路徑: %s\n", tasklist[i].path);
            printf("    類型: %s\n", tasklist[i].type);
        }
    }
*/
    return 0;
    
    

}


void cli_log(LogMessage *message) {
        printf("\033[33m[%s]\033[0m", message->timestamp);
        switch (message->level) {
            case LOG_INFO:
                printf("\033[34m[INFO ]");
                break;
            case LOG_WARN:
                printf("\033[33m[WARN ]");
                break;
            case LOG_ERROR:
                printf("\033[31m[ERROR]");
                break;
            default:
                printf("\033[33m[UNKNOWN ]");
                break;
        }
        printf("[%s]  " ,message->module);
        printf("%s", message->message); //輸出到終端機
        printf("\033[0m\n");
        
}

