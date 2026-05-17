#include "utils.h"
#include <stdio.h>

int main() {
    
    
    //示例日誌輸出
    
    ucs_log("server.log", LOG_INFO, "MAIN_MODULE", "伺服器啟動成功，正在監聽端口 %d", 8080);
    printf("伺服器啟動成功，正在監聽端口 %d\n", 8080);
    ucs_log("server.log", LOG_INFO, "MAIN_MODULE", "伺服器啟動成功，正在監聽端口 %d", 8080);


    return 0;
}