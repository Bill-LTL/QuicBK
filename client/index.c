#include "utils.h"
#include "cJSON.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

typedef struct {
    char path[512];
    char type[32];
    bool required;
} BackupPath;

typedef struct {
    char id[64];
    char name[128];
    BackupPath paths[64];
} software;

int loadindex(char* filename) {
    //---------------------------------------------------------------------------------
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "無法打開索引文件: %s", filename);
        return -1;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);
    //printf("size=%ld\n", size);//測試

    char *buffer = malloc(size + 1);
    if (buffer == NULL)
    {
        ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "Malloc:ERROR: %s", filename);
        fclose(file);
        return -1;
    }

    size_t readSize = fread(buffer, 1, size, file);
    
    //printf("readSize=%ld\n", readSize);//測試
    if (readSize != (size_t)size)
    {   
        ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "讀取索引文件失敗: %s", filename);
        free(buffer);
        fclose(file);
        return -1;
    }
    buffer[size] = '\0';
    fclose(file);
    //---------------------------------------------------------------------------------
    cJSON *root = cJSON_Parse(buffer);         //解析JSON數據
    if (root == NULL) {
        ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "解析索引文件失敗: %s", filename);
        free(buffer);
        return -1;
    }
    else{
        for(int i = 0; i < cJSON_GetArraySize(root); i++) {    //遍歷軟件陣列
            software sw = {0}; 
            cJSON *rootitem = cJSON_GetArrayItem(root, i);

            if (!cJSON_IsString(cJSON_GetObjectItem(rootitem, "id"))){
                ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "%s 'id'ERROR ", filename);
                continue;
            }
            if (!cJSON_IsString(cJSON_GetObjectItem(rootitem, "name"))){
                ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "%s 'name'ERROR ", filename);
                continue;
            }
            
            strcpy(sw.id, cJSON_GetObjectItem(rootitem, "id")->valuestring);
            strcpy(sw.name, cJSON_GetObjectItem(rootitem, "name")->valuestring);
            ucs_log("client.log", LOG_INFO, "LOAD_INDEX", "ID: %s, Name: %s", sw.id, sw.name);
            if (!cJSON_IsArray(cJSON_GetObjectItem(rootitem, "paths"))){
                ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "%s 'paths'ERROR ", filename);
                continue;
            }
            cJSON *paths = cJSON_GetObjectItem(rootitem, "paths");  //解析PATHS數據
            if(paths == NULL) {
                ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "%s 索引文件中缺少 'paths' 鍵", sw.id);
                continue;
            }
            else{

                for(int j = 0; j < cJSON_GetArraySize(paths); j++) {  //遍歷PATHS陣列(軟件陣列下級)
                    cJSON *pathsitem = cJSON_GetArrayItem(paths, j);

                    if (!cJSON_IsString(cJSON_GetObjectItem(pathsitem, "type")) || !cJSON_IsString(cJSON_GetObjectItem(pathsitem, "path")) || !cJSON_IsBool(cJSON_GetObjectItem(pathsitem, "required"))) {
                        ucs_log("client.log", LOG_ERROR, "LOAD_INDEX", "%s 'paths'ERROR ", filename);
                        continue;
                    }

                    strcpy(sw.paths[j].path, cJSON_GetObjectItem(pathsitem, "path")->valuestring);
                    strcpy(sw.paths[j].type, cJSON_GetObjectItem(pathsitem, "type")->valuestring);
                    sw.paths[j].required = cJSON_GetObjectItem(pathsitem, "required")->valueint;

                    ucs_log("client.log", LOG_INFO, "LOAD_INDEX", "Path: %s, Type: %s, Required: %d", sw.paths[j].path, sw.paths[j].type, sw.paths[j].required);
                    //此處做加入任務列表代碼

                    
            }
            }
        }        
    }
    free(buffer);
    cJSON_Delete(root);
    return 0;
}

void LoadSoftware(cJSON *sw){

}

void loadpath(cJSON *path, BackupPath *bp) {

}


