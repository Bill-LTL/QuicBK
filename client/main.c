#include "utils.h"
#include "index.h"
#include <stdio.h>
#include <dirent.h>


int main() {
    Task tasklist[64] = {0}; // 假設最多有64個任務

    loadindex("index.json", tasklist);

    for(int i = 0; i < 64; i++){
        if(tasklist[i].id[0] != '\0'){ // 檢查任務是否存在
            printf("任務 %d: ID=%s, Path=%s, Type=%s\n", i, tasklist[i].id, tasklist[i].path, tasklist[i].type);
        }
    }

}
