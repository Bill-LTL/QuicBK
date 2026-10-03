#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <locale.h>
#include <libintl.h>

#include "ucsb.h"
#include "cli.h"


int Command_line_output = 0; // Global variable to control command line output

int main(int argc, char **argv) {
    
    ucs_log_set_callback(cli_log); // Set the callback for logging
    Command_line_output = 1; // Enable command line output for logging
    
    setlocale(LC_ALL, "");

    bindtextdomain("ucsb", "./locale");
    textdomain("ucsb");

    char os_id[16] = {0};
    ucsb_scansys(os_id, sizeof(os_id));
    ucsb_scanpackages(os_id);
    ucsb_loadindex("index.json", "index.db");

    char sha256_output[65] = {0};
    calculate_file_sha256(NULL, sha256_output, sizeof(sha256_output));

    



    printf("locale: %s\n", setlocale(LC_MESSAGES, NULL));
    printf("translation: %s\n", _("Task list:"));

    return 0;
    
    

}




