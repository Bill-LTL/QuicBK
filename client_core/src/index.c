#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "ucsb.h"
#include "utils.h"
#include "index.h"



int loadindex(const char* filename, const char *db_path) {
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
    //---------------------------------------------------------------------------------
    cJSON *root = cJSON_Parse(buffer);         //解析JSON數據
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

            if (!cJSON_IsArray(cJSON_GetObjectItem(rootitem, "paths"))){
                ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s 'paths'ERROR "), filename);
                continue;
            }


            //---------------------PATHS---------------------
            cJSON *paths = cJSON_GetObjectItem(rootitem, "paths");  //解析PATHS數據
            if(paths == NULL) {
                ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s Missing 'paths' "), sw.id);
                continue;
            }
            else{
                sw.pathCount = cJSON_GetArraySize(paths);
                for(int j = 0; j < sw.pathCount; j++) {  //遍歷PATHS陣列(軟件陣列下級)
                    cJSON *pathsitem = cJSON_GetArrayItem(paths, j);

                    if (!cJSON_IsString(cJSON_GetObjectItem(pathsitem, "type")) || !cJSON_IsString(cJSON_GetObjectItem(pathsitem, "path")) || !cJSON_IsBool(cJSON_GetObjectItem(pathsitem, "required"))) {
                        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX", _("%s 'paths'ERROR "), filename);
                        continue;
                    }

                    strcpy(sw.paths[j].path, cJSON_GetObjectItem(pathsitem, "path")->valuestring);
                    strcpy(sw.paths[j].type, cJSON_GetObjectItem(pathsitem, "type")->valuestring);
                    sw.paths[j].required = cJSON_GetObjectItem(pathsitem, "required")->valueint;

                    ucs_log(LOG_FILE, LOG_INFO, "LOAD_INDEX", _("Path: %s, Type: %s, Required: %d"), sw.paths[j].path, sw.paths[j].type, sw.paths[j].required);
                    
                }
                loadindex2db(sw, db_path);
            }
        }        
    }
    free(buffer);
    cJSON_Delete(root);
    return 0;
}

/*
void AddTask(software sw, Task* tasklist,  int PATHj){ //TASK是任務列表第幾個,PATHj是軟件陣列下級的PATHS陣列索引
    
    tasklist->id[0] = '\0';
    tasklist->path[0] = '\0';
    tasklist->type[0] = '\0';

    strcpy(tasklist->id, sw.id);
    strcpy(tasklist->path, sw.paths[PATHj].path);
    strcpy(tasklist->type, sw.paths[PATHj].type);

    if (sw.paths[PATHj].required == true) {
        ucs_log(LOG_FILE, LOG_INFO, "ADD_TASK",
                _("Added task: App ID: %s, App Name: %s, Path: %s, Type: %s"),
                sw.id, sw.name,
                sw.paths[PATHj].path,
                sw.paths[PATHj].type);
    }
    else {
        ucs_log(LOG_FILE, LOG_INFO, "ADD_TASK",
                _("Added optional task: App ID: %s, App Name: %s, Path: %s, Type: %s"),
                sw.id, sw.name,
                sw.paths[PATHj].path,
                sw.paths[PATHj].type);
    }
}
*/




void loadindex2db(software sw, const char *db_path)
{
    sqlite3 *db;
    sqlite3_stmt *stmt;
    int rc;

    rc = sqlite3_open(db_path, &db);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX_DB",
                _("Can't open database: %s"),
                sqlite3_errmsg(db));
        return;
    }

    const char *sql =
        "INSERT INTO index_data "
        "(id, name, path, type, required) "
        "VALUES (?, ?, ?, ?, ?)";

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX_DB",
                _("Failed to prepare SQL: %s"),
                sqlite3_errmsg(db));
        sqlite3_close(db);
        return;
    }

    for (int i = 0; i < sw.pathCount; i++) {

        sqlite3_bind_text(stmt, 1, sw.id, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, sw.name, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, sw.paths[i].path, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, sw.paths[i].type, -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 5, sw.paths[i].required);
        printf("INSERT INTO tasks (id, name, path, type, required) VALUES ('%s', '%s', '%s', '%s', %d);\n", sw.id, sw.name, sw.paths[i].path, sw.paths[i].type, sw.paths[i].required); // Debugging line
        rc = sqlite3_step(stmt);

        if (rc != SQLITE_DONE) {
            ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX_DB",
                    _("Failed to insert data: %s"),
                    sqlite3_errmsg(db));
        }

        sqlite3_reset(stmt);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
}

void sqlite3_init(const char *db_path)
{
    sqlite3 *db;
    int rc;

    rc = sqlite3_open(db_path, &db);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "SQLITE_INIT",
                _("Can't open database: %s"),
                sqlite3_errmsg(db));

        sqlite3_close(db);
        return;
    }

    const char *sql =
        "CREATE TABLE IF NOT EXISTS index_data ("
        "id TEXT NOT NULL,"
        "name TEXT NOT NULL,"
        "path TEXT NOT NULL,"
        "type TEXT NOT NULL,"
        "required INTEGER NOT NULL"
        ");";

    rc = sqlite3_exec(db, sql, NULL, NULL, NULL);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "SQLITE_INIT",
                _("Failed to create tasks table: %s"),
                sqlite3_errmsg(db));

        sqlite3_close(db);
        return;
    }

    sqlite3_close(db);
}