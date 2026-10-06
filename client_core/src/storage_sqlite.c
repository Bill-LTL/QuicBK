#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage_sqlite.h"
#include "ucsb.h"
#include "utils.h"

void loadindex2db(software sw, const char *db_path, char *json_hash){
    sqlite3_init(db_path);
    update_index_sha256(db_path, json_hash);
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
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
        "(id, name, range, path, type, required) "
        "VALUES (?, ?, ?, ?, ?, ?)";

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX_DB",
                _("Failed to prepare SQL: %s"),
                sqlite3_errmsg(db));
        sqlite3_close(db);
        return;
    }

    for (int i = 0; i < sw.rangeCount; i++) {
        for (int j = 0; j < sw.ranges[i].pathCount; j++) {
            sqlite3_bind_text(stmt, 1, sw.id, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, sw.name, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, sw.ranges[i].range, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, sw.ranges[i].paths[j].path, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 5, sw.ranges[i].paths[j].type, -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 6, sw.ranges[i].paths[j].required);

            rc = sqlite3_step(stmt);

            if (rc != SQLITE_DONE) {
                ucs_log(LOG_FILE, LOG_ERROR, "LOAD_INDEX_DB",
                        _("Failed to insert data: %s"),
                        sqlite3_errmsg(db));
            }

            sqlite3_clear_bindings(stmt);
            sqlite3_reset(stmt);
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
}

void sqlite3_init(const char *db_path){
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
        "range TEXT NOT NULL,"
        "path TEXT NOT NULL,"
        "type TEXT NOT NULL,"
        "required INTEGER NOT NULL"
        ");"

        "CREATE TABLE IF NOT EXISTS metadata ("
        "key TEXT PRIMARY KEY,"
        "value TEXT NOT NULL"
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

int get_index_sha256(const char *db_path, char *output_buffer){
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;

    rc = sqlite3_open(db_path, &db);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "GET_INDEX_SHA",
                _("Can't open database: %s"),
                db ? sqlite3_errmsg(db) : _("unknown error"));

        if (db != NULL)
            sqlite3_close(db);

        return -1;
    }

    const char *sql =
        "SELECT value FROM metadata "
        "WHERE key = 'index_sha256';";

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_WARN, "GET_INDEX_SHA",
                _("METADATA is empty: %s"),
                sqlite3_errmsg(db));

        sqlite3_close(db);
        return 0;
    }

    rc = sqlite3_step(stmt);

    if (rc == SQLITE_ROW) {
        const unsigned char *value = sqlite3_column_text(stmt, 0);
        strcpy(output_buffer, (const char *)value);

        sqlite3_finalize(stmt);
        sqlite3_close(db);

        return 0;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return 1;
}

int update_index_sha256(const char *db_path, const char *json_hash){
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;

    rc = sqlite3_open(db_path, &db);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "UPDATE_INDEX_SHA",
                _("Can't open database: %s"),
                db ? sqlite3_errmsg(db) : _("unknown error"));

        if (db != NULL)
            sqlite3_close(db);

        return -1;
    }

    const char *sql =
        "INSERT INTO metadata (key, value) "
        "VALUES ('index_sha256', ?) "
        "ON CONFLICT(key) DO UPDATE SET value = excluded.value;";

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "UPDATE_INDEX_SHA",
                _("Failed to prepare SQL: %s"),
                sqlite3_errmsg(db));

        sqlite3_close(db);
        return -1;
    }

    sqlite3_bind_text(stmt, 1, json_hash, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);

    if (rc != SQLITE_DONE) {
        ucs_log(LOG_FILE, LOG_ERROR, "UPDATE_INDEX_SHA",
                _("Failed to update index SHA: %s"),
                sqlite3_errmsg(db));

        sqlite3_finalize(stmt);
        sqlite3_close(db);

        return -1;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return 0;
}

int sqlite3_clear_tables(const char *db_path){
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;

    rc = sqlite3_open(db_path, &db);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "SQLITE_CLEAR",
                _("Can't open database: %s"),
                sqlite3_errmsg(db));

        if (db != NULL)
            sqlite3_close(db);

        return -1;
    }

    const char *sql =
        "SELECT name FROM sqlite_master "
        "WHERE type = 'table' "
        "AND name NOT LIKE 'sqlite_%';";

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "SQLITE_CLEAR",
                _("Failed to prepare SQL: %s"),
                sqlite3_errmsg(db));

        sqlite3_close(db);
        return -1;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        const unsigned char *table_name = sqlite3_column_text(stmt, 0);
        char sql_delete[512];

        snprintf(sql_delete, sizeof(sql_delete),
                 "DELETE FROM \"%s\";",
                 table_name);

        rc = sqlite3_exec(db, sql_delete, NULL, NULL, NULL);

        if (rc != SQLITE_OK) {
            ucs_log(LOG_FILE, LOG_ERROR, "SQLITE_CLEAR",
                    _("Failed to clear table: %s"),
                    sqlite3_errmsg(db));

            sqlite3_finalize(stmt);
            sqlite3_close(db);
            return -1;
        }
    }

    if (rc != SQLITE_DONE) {
        ucs_log(LOG_FILE, LOG_ERROR, "SQLITE_CLEAR",
                _("Failed to read table list: %s"),
                sqlite3_errmsg(db));

        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return -1;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return 0;
}
