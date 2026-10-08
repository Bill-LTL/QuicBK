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
    ucsb_loadindex("index.json", "index.db");
    setlocale(LC_ALL, "");

    bindtextdomain("ucsb", "./locale");
    textdomain("ucsb");
    ucsb_scanpackages();
    //ucsb_scanpackages(os_id);
    
    return 0;
    
    

}




