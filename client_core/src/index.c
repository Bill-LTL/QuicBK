#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "storage_sqlite.h"
#include "ucsb.h"
#include "utils.h"
#include "index.h"

int loadindex(const char* filename, const char *db_path, char *json_hash) {
    //---------------------------------------------------------------------------------
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("Failed to open index file: %s"), filename);
        return -1;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);
    //printf("size=%ld\n", size);//測試

    char *buffer = malloc(size + 1);
    if (buffer == NULL)
    {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("Malloc:ERROR: %s"), filename);
        fclose(file);
        return -1;
    }

    size_t readSize = fread(buffer, 1, size, file);
    
    //printf("readSize=%ld\n", readSize);//測試
    if (readSize != (size_t)size)
    {   
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("Failed to read index file: %s"), filename);
        free(buffer);
        fclose(file);
        return -1;
    }
    buffer[size] = '\0';
    fclose(file);
    //-----------------------------------root------------------------------------------
    cJSON *root = cJSON_Parse(buffer);         //解析JSON數據，不使用遞歸處理
    if (root == NULL) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("Failed to parse index file: %s"), filename);
        free(buffer);
        return -1;
    }
    else{
        for(int i = 0; i < cJSON_GetArraySize(root); i++) {    //遍歷軟件陣列
            software sw = {0}; 
            cJSON *rootitem = cJSON_GetArrayItem(root, i);

            if (!cJSON_IsString(cJSON_GetObjectItem(rootitem, "id"))){
                ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s 'id'ERROR "), filename);
                continue;
            }
            if (!cJSON_IsString(cJSON_GetObjectItem(rootitem, "name"))){
                ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s 'name'ERROR "), filename);
                continue;
            }
            
            strcpy(sw.id, cJSON_GetObjectItem(rootitem, "id")->valuestring);
            strcpy(sw.name, cJSON_GetObjectItem(rootitem, "name")->valuestring);
            ucs_log(LOG_FILE, LOG_INFO, "LOAD_INDEX", _("ID: %s, Name: %s"), sw.id, sw.name);
            //---------------------VERSIONS------------------------------------------------------------------------------------
            cJSON *versions = cJSON_GetObjectItem(rootitem, "versions");
            if (versions == NULL) {
                versions = cJSON_GetObjectItem(rootitem, "ranges");
            }
            if (versions == NULL || !cJSON_IsArray(versions)) {
                ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s Missing 'versions'/'ranges' "), sw.id);
                continue;
            }
            else{
                sw.rangeCount = cJSON_GetArraySize(versions);
                for(int f = 0; f < cJSON_GetArraySize(versions); f++) {    //遍歷 versions 陣列(軟件陣列下級)
			
                    cJSON *versionItem = cJSON_GetArrayItem(versions, f);

                    if (!cJSON_IsString(cJSON_GetObjectItem(versionItem, "range"))) {
                        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s 'versions'ERROR "), filename);
                        continue;
                    }

                    strcpy(sw.ranges[f].range, cJSON_GetObjectItem(versionItem, "range")->valuestring);
                    ucs_log(LOG_FILE, LOG_INFO, "LOAD_INDEX", _("Range: %s"), sw.ranges[f].range);
                
                    //---------------------PATHS-------------------------------------------------------------------------------
                    cJSON *paths = cJSON_GetObjectItem(versionItem, "paths");  //解析PATHS數據
                    if(paths == NULL) {
                        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s Missing 'paths' "), sw.id);
                        continue;
                    }
                    else{
                        sw.ranges[f].pathCount = cJSON_GetArraySize(paths);
                        for(int j = 0; j < sw.ranges[f].pathCount; j++) {  //遍歷PATHS陣列(軟件陣列下級)
                            cJSON *pathItem = cJSON_GetArrayItem(paths, j);

                            if (!cJSON_IsString(cJSON_GetObjectItem(pathItem, "type")) || !cJSON_IsString(cJSON_GetObjectItem(pathItem, "path")) || !cJSON_IsBool(cJSON_GetObjectItem(pathItem, "required"))) {
                                ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s 'paths'ERROR "), filename);
                                continue;
                            }

                            strcpy(sw.ranges[f].paths[j].path, cJSON_GetObjectItem(pathItem, "path")->valuestring);
                            strcpy(sw.ranges[f].paths[j].type, cJSON_GetObjectItem(pathItem, "type")->valuestring);
                            sw.ranges[f].paths[j].required = cJSON_GetObjectItem(pathItem, "required")->valueint;

                            ucs_log(LOG_FILE, LOG_INFO, "LOAD_INDEX", _("Path: %s, Type: %s, Required: %d"), sw.ranges[f].paths[j].path, sw.ranges[f].paths[j].type, sw.ranges[f].paths[j].required);
                    
                        }
                    }
                }
            }
            loadindex2db(sw, db_path, json_hash);
        }
    }
    free(buffer);
    cJSON_Delete(root);
    return 0;
}

/*
int cjsonread(char *object){

	cJSON *item = object;
}
該json解析經過着重思考無需使用遞歸，無需求，無必要
*/
