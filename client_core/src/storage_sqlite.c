#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage_sqlite.h"
#include "ucsb.h"
#include "utils.h"
#include "versioncompare.h"

static void sqlite_set_busy_timeout(sqlite3 *db) {
    if (db != NULL) {
        sqlite3_busy_timeout(db, 3000);
    }
}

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

    sqlite_set_busy_timeout(db);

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

    sqlite_set_busy_timeout(db);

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
        ");"

        "CREATE TABLE IF NOT EXISTS package_versions ("
        "package_name TEXT PRIMARY KEY,"
        "raw_version TEXT NOT NULL,"
        "upstream_version TEXT NOT NULL,"
        "package_release TEXT NOT NULL,"
        "os_id TEXT NOT NULL,"
        "updated_at TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now'))"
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

int sqlite_upsert_package_version(const char *db_path,
                                 const char *package_name,
                                 const char *raw_version,
                                 const char *os_id) {
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;
    VersionSpec spec = {0};

    if (db_path == NULL || package_name == NULL || raw_version == NULL || os_id == NULL) {
        return -1;
    }

    if (parse_version_spec(raw_version, &spec) != 0) {
        return -1;
    }

    rc = sqlite3_open(db_path, &db);
    if (rc != SQLITE_OK) {
        if (db != NULL) {
            sqlite3_close(db);
        }
        return -1;
    }
    sqlite_set_busy_timeout(db);

    const char *sql =
        "INSERT INTO package_versions (package_name, raw_version, upstream_version, package_release, os_id) "
        "VALUES (?, ?, ?, ?, ?) "
        "ON CONFLICT(package_name) DO UPDATE SET "
        "raw_version = excluded.raw_version, "
        "upstream_version = excluded.upstream_version, "
        "package_release = excluded.package_release, "
        "os_id = excluded.os_id, "
        "updated_at = strftime('%Y-%m-%dT%H:%M:%fZ','now');";

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        sqlite3_close(db);
        return -1;
    }

    sqlite3_bind_text(stmt, 1, package_name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, raw_version, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, spec.upstream, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, spec.release, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, os_id, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    sqlite3_close(db);

    return (rc == SQLITE_DONE) ? 0 : -1;
}

int sqlite_save_package_versions(const char *db_path,
                                const PackageRecord *records,
                                size_t count,
                                const char *os_id) {
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    const char *sql =
        "INSERT INTO package_versions (package_name, raw_version, upstream_version, package_release, os_id) "
        "VALUES (?, ?, ?, ?, ?) "
        "ON CONFLICT(package_name) DO UPDATE SET "
        "raw_version = excluded.raw_version, "
        "upstream_version = excluded.upstream_version, "
        "package_release = excluded.package_release, "
        "os_id = excluded.os_id, "
        "updated_at = strftime('%Y-%m-%dT%H:%M:%fZ','now');";
    size_t i;
    int rc;

    if (db_path == NULL || records == NULL || os_id == NULL) {
        return -1;
    }

    if (sqlite3_open(db_path, &db) != SQLITE_OK) {
        if (db != NULL) {
            sqlite3_close(db);
        }
        return -1;
    }

    sqlite_set_busy_timeout(db);

    if (sqlite3_exec(db, "BEGIN IMMEDIATE;", NULL, NULL, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return -1;
    }

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        sqlite3_close(db);
        return -1;
    }

    for (i = 0; i < count; i++) {
        VersionSpec spec = {0};
        if (parse_version_spec(records[i].version, &spec) != 0) {
            sqlite3_finalize(stmt);
            sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
            sqlite3_close(db);
            return -1;
        }

        sqlite3_bind_text(stmt, 1, records[i].id, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, records[i].version, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, spec.upstream, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, spec.release, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 5, os_id, -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) != SQLITE_DONE) {
            sqlite3_clear_bindings(stmt);
            sqlite3_reset(stmt);
            sqlite3_finalize(stmt);
            sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
            sqlite3_close(db);
            return -1;
        }

        sqlite3_clear_bindings(stmt);
        sqlite3_reset(stmt);
    }

    sqlite3_finalize(stmt);
    rc = sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL);
    if (rc != SQLITE_OK) {
        sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
        sqlite3_close(db);
        return -1;
    }
    sqlite3_close(db);

    return 0;
}



int sqlite_load_package_versions(const char *db_path,
                                PackageRecord *records,
                                size_t max_records,
                                size_t offset,
                                size_t *count) {
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;
    size_t n = 0;

    if (db_path == NULL || records == NULL || max_records == 0) {
        return -1;
    }

    if (count != NULL) {
        *count = 0;
    }

    rc = sqlite3_open(db_path, &db);
    if (rc != SQLITE_OK) {
        if (db != NULL) {
            sqlite3_close(db);
        }
        return -1;
    }
    sqlite_set_busy_timeout(db);

    rc = sqlite3_prepare_v2(db, "SELECT package_name, raw_version"
                                " FROM package_versions"
                                " ORDER BY package_name"
                                " LIMIT ? OFFSET ?;",
                             -1,
                             &stmt,
                             NULL);
    if (rc != SQLITE_OK) {
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return -1;
    }

    sqlite3_bind_int64(stmt, 1, (sqlite3_int64)(max_records + 1));
    sqlite3_bind_int64(stmt, 2, (sqlite3_int64)offset);

    int has_more = 0;
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        const unsigned char *package_name = sqlite3_column_text(stmt, 0);
        const unsigned char *raw_version = sqlite3_column_text(stmt, 1);

        if (package_name == NULL || raw_version == NULL) {
            continue;
        }

        if (n >= max_records) {
            has_more = 1;
            break;
        }

        snprintf(records[n].id, sizeof(records[n].id), "%s", (const char *)package_name);
        snprintf(records[n].version, sizeof(records[n].version), "%s", (const char *)raw_version);
        n++;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    if (!has_more && rc != SQLITE_DONE) {
        return -1;
    }

    if (count != NULL) {
        *count = n;
    }

    return has_more == 0 ? 0 : 1;
}

int sqlite_get_package_version(const char *db_path,
                              const char *package_name,
                              char *output_raw_version,
                              size_t output_raw_size,
                              char *output_upstream,
                              size_t output_upstream_size,
                              char *output_release,
                              size_t output_release_size) {
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;

    if (db_path == NULL || package_name == NULL) {
        return -1;
    }

    rc = sqlite3_open(db_path, &db);
    if (rc != SQLITE_OK) {
        if (db != NULL) {
            sqlite3_close(db);
        }
        return -1;
    }
    sqlite_set_busy_timeout(db);

    rc = sqlite3_prepare_v2(db,
                             "SELECT raw_version, upstream_version, package_release FROM package_versions WHERE package_name = ?;",
                             -1,
                             &stmt,
                             NULL);
    if (rc != SQLITE_OK) {
        sqlite3_close(db);
        return -1;
    }

    sqlite3_bind_text(stmt, 1, package_name, -1, SQLITE_TRANSIENT);
    rc = sqlite3_step(stmt);

    if (rc == SQLITE_ROW) {
        const unsigned char *raw_version = sqlite3_column_text(stmt, 0);
        const unsigned char *upstream = sqlite3_column_text(stmt, 1);
        const unsigned char *release = sqlite3_column_text(stmt, 2);

        if (output_raw_version != NULL && output_raw_size > 0) {
            snprintf(output_raw_version, output_raw_size, "%s",
                     raw_version != NULL ? (const char *)raw_version : "");
        }
        if (output_upstream != NULL && output_upstream_size > 0) {
            snprintf(output_upstream, output_upstream_size, "%s",
                     upstream != NULL ? (const char *)upstream : "");
        }
        if (output_release != NULL && output_release_size > 0) {
            snprintf(output_release, output_release_size, "%s",
                     release != NULL ? (const char *)release : "");
        }

        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return 0;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return 1;
}

int sqlite_match_index_range(const char *db_path,
                            const char *software_id,
                            const char *installed_version,
                            int *matched) {
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;
    int found = 0;

    if (db_path == NULL || software_id == NULL || installed_version == NULL || matched == NULL) {
        return -1;
    }

    *matched = 0;

    rc = sqlite3_open(db_path, &db);
    if (rc != SQLITE_OK) {
        if (db != NULL) {
            sqlite3_close(db);
        }
        return -1;
    }
    sqlite_set_busy_timeout(db);

    rc = sqlite3_prepare_v2(db,
                           "SELECT range FROM index_data WHERE id = ?;",
                           -1,
                           &stmt,
                           NULL);
    if (rc != SQLITE_OK) {
        sqlite3_close(db);
        return -1;
    }

    sqlite3_bind_text(stmt, 1, software_id, -1, SQLITE_TRANSIENT);

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        const unsigned char *range_value = sqlite3_column_text(stmt, 0);

        if (range_value == NULL) {
            continue;
        }

        if (version_in_range(installed_version, (const char *)range_value)) {
            found = 1;
            break;
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    *matched = found;
    return 0;
}

int get_index_sha256(const char *db_path, char *output_buffer){
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    int rc;

    if (db_path == NULL || output_buffer == NULL) {
        return -1;
    }

    output_buffer[0] = '\0';

    rc = sqlite3_open(db_path, &db);

    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR, "GET_INDEX_SHA",
                _("Can't open database: %s"),
                db ? sqlite3_errmsg(db) : _("unknown error"));

        if (db != NULL)
            sqlite3_close(db);

        return -1;
    }

    sqlite_set_busy_timeout(db);

    const char *sql =
        "SELECT value FROM metadata "
        "WHERE key = 'index_sha256';";

    rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        sqlite3_close(db);
        return 0;
    }

    rc = sqlite3_step(stmt);

    if (rc == SQLITE_ROW) {
        const unsigned char *value = sqlite3_column_text(stmt, 0);
        if (value != NULL) {
            snprintf(output_buffer, 65, "%s", (const char *)value);
        }

        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return 0;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return 0;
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

    sqlite_set_busy_timeout(db);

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

int sqlite_clear_package_versions(const char *db_path){
    sqlite3 *db = NULL;
    char *errmsg = NULL;
    int rc;

    if (db_path == NULL) {
        return -1;
    }

    rc = sqlite3_open(db_path, &db);
    if (rc != SQLITE_OK) {
        if (db != NULL) {
            sqlite3_close(db);
        }
        return -1;
    }
    sqlite_set_busy_timeout(db);

    rc = sqlite3_exec(db,
                      "DELETE FROM package_versions;",
                      NULL,
                      NULL,
                      &errmsg);
    if (rc != SQLITE_OK) {
        ucs_log(LOG_FILE, LOG_ERROR,
                "SQLITE_CLEAR",
                _("Failed to clear package_versions: %s"),
                errmsg ? errmsg : "unknown error");
        sqlite3_free(errmsg);
        sqlite3_close(db);
        return -1;
    }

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

    sqlite_set_busy_timeout(db);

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
