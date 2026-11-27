#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <limits.h>
#include <sys/stat.h>

#include "ucsb.h"
#include "utils.h"
#include "packagescanner.h"

static void trim_newline(char *s) {
    if (s == NULL) return;

    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[len - 1] = '\0';
        len--;
    }
}

static void trim_spaces(char *s) {
    if (s == NULL) return;

    char *start = s;
    while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') {
        start++;
    }

    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }

    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' || s[len - 1] == '\r' || s[len - 1] == '\n')) {
        s[len - 1] = '\0';
        len--;
    }
}

static int add_package_record(PackageRecord *records,
                             size_t max_records,
                             size_t *count,
                             size_t offset,
                             size_t *total_seen,
                             const char *id,
                             const char *version) {
    if (records == NULL || count == NULL || total_seen == NULL) {
        return -1;
    }

    if (*total_seen >= offset && *count < max_records) {
        snprintf(records[*count].id, sizeof(records[*count].id), "%s", id);
        snprintf(records[*count].version, sizeof(records[*count].version), "%s", version);
        (*count)++;
    }

    (*total_seen)++;

    return 0;
}

static int read_pacman_packages(const char *base_dir,
                                PackageRecord *records,
                                size_t max_records,
                                size_t offset,
                                size_t *count) {
    DIR *dir = opendir(base_dir);
    if (dir == NULL) {
        return -1;
    }

    size_t total_seen = 0;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        char pkg_dir[PATH_MAX];
        snprintf(pkg_dir, sizeof(pkg_dir), "%s/%s", base_dir, entry->d_name);

        char desc_path[PATH_MAX];
        snprintf(desc_path, sizeof(desc_path), "%s/desc", pkg_dir);

        FILE *fp = fopen(desc_path, "r");
        if (fp == NULL) {
            continue;
        }

        char name[128] = {0};
        char version[64] = {0};
        char line[256];
        const char *section = NULL;

        while (fgets(line, sizeof(line), fp) != NULL) {
            trim_newline(line);

            if (strcmp(line, "%NAME%") == 0) {
                section = "NAME";
                continue;
            }
            if (strcmp(line, "%VERSION%") == 0) {
                section = "VERSION";
                continue;
            }
            if (line[0] == '%') {
                section = NULL;
                continue;
            }

            if (section != NULL && strcmp(section, "NAME") == 0 && name[0] == '\0') {
                snprintf(name, sizeof(name), "%s", line);
                trim_spaces(name);
            } else if (section != NULL && strcmp(section, "VERSION") == 0 && version[0] == '\0') {
                snprintf(version, sizeof(version), "%s", line);
                trim_spaces(version);
            }

            if (name[0] != '\0' && version[0] != '\0') {
                if (add_package_record(records, max_records, count, offset,
                                       &total_seen, name, version) != 0) {
                    fclose(fp);
                    closedir(dir);
                    return -1;
                }
                name[0] = '\0';
                version[0] = '\0';
            }
        }

        fclose(fp);
    }

    closedir(dir);
    return total_seen > offset + *count ? 1 : 0;// 此處判斷是否讀完文件（採用的位分段讀取）讀完返回0，未讀完返回1
}

static int read_apt_packages(const char *status_path,
                            PackageRecord *records,
                            size_t max_records,
                            size_t offset,
                            size_t *count) {
    FILE *fp = fopen(status_path, "r");
    if (fp == NULL) {
        return -1;
    }

    size_t total_seen = 0;
    char name[128] = {0};
    char version[64] = {0};
    char line[256];

    while (fgets(line, sizeof(line), fp) != NULL) {
        trim_newline(line);

        if (strncmp(line, "Package:", 8) == 0) {
            if (name[0] != '\0' && version[0] != '\0') {
                if (add_package_record(records, max_records, count, offset,
                                       &total_seen, name, version) != 0) {
                    fclose(fp);
                    return -1;
                }
                name[0] = '\0';
                version[0] = '\0';
            }

            char *p = line + 8;
            trim_spaces(p);
            snprintf(name, sizeof(name), "%s", p);
            continue;
        }

        if (strncmp(line, "Version:", 8) == 0) {
            char *p = line + 8;
            trim_spaces(p);
            snprintf(version, sizeof(version), "%s", p);
            continue;
        }

        if (line[0] == '\0') {
            if (name[0] != '\0' && version[0] != '\0') {
                if (add_package_record(records, max_records, count, offset,
                                       &total_seen, name, version) != 0) {
                    fclose(fp);
                    return -1;
                }
                name[0] = '\0';
                version[0] = '\0';
            }
        }
    }

    if (name[0] != '\0' && version[0] != '\0') {
        if (add_package_record(records, max_records, count, offset,
                               &total_seen, name, version) != 0) {
            fclose(fp);
            return -1;
        }
    }

    fclose(fp);
    return total_seen > offset + *count ? 1 : 0;// 此處判斷是否讀完文件（採用的位分段讀取）讀完返回0，未讀完返回1
}

int read_installed_packages(OS_ID os_id,
                            PackageRecord *records,
                            size_t max_records,
                            size_t offset,
                            size_t *count) {
    if (records == NULL || max_records == 0 || count == NULL) {
        return -1;
    }
    *count = 0;

    switch (os_id) {
        case ARCH:
            return read_pacman_packages("/var/lib/pacman/local", records, max_records, offset, count);
        case DEBIAN:
        case UBUNTU:
            return read_apt_packages("/var/lib/dpkg/status", records, max_records, offset, count);
        case CENTOS:
        case FEDORA:
        case RHEL:
        case SUSE:
            return 0;
        default:
            return -1;
    }
}

OS_ID dsystem(char *os_id, size_t os_id_size)
{
    FILE *fp = fopen(OS_RELEASE_PATH, "r");

    if (!fp)
    {
        ucs_log(LOG_FILE, LOG_ERROR,
                "PACKAGE_SCANNER",
                _("Open /etc/os-release ERROR"));

        return -1;
    }

    char line[128];

    while (fgets(line, sizeof(line), fp))
    {
        if (strncmp(line, "ID=", 3) == 0)
        {
            line[strcspn(line, "\n")] = '\0';

            if (strlen(line + 3) >= os_id_size)
            {
                fclose(fp);
                return -1;
            }

            strcpy(os_id, line + 3);

            fclose(fp);

            ucs_log(LOG_FILE, LOG_INFO,
                    "PACKAGE_SCANNER",
                    _("OS ID: %s"),
                    os_id);
            if (strcmp(os_id, "arch") == 0) {
                return ARCH;
            } else if (strcmp(os_id, "debian") == 0) {
                return DEBIAN;
            } else if (strcmp(os_id, "ubuntu") == 0) {
                return UBUNTU;
            } else if (strcmp(os_id, "centos") == 0) {
                return CENTOS;
            } else if (strcmp(os_id, "fedora") == 0) {
                return FEDORA;
            } else if (strcmp(os_id, "rhel") == 0) {
                return RHEL;
            } else if (strcmp(os_id, "suse") == 0) {
                return SUSE;
            } else {
                ucs_log(LOG_FILE, LOG_ERROR,
                        "PACKAGE_SCANNER",
                        _("Unsupported OS ID: %s"),
                        os_id);
                return -1;
            }

            return 0;
        }
    }

    fclose(fp);

    ucs_log(LOG_FILE, LOG_ERROR,
            "PACKAGE_SCANNER",
            _("Failed to find OS ID"));

    return -1;
}

int scan_packages(OS_ID os_id) {
    PackageRecord packages[256];
    size_t count;
    size_t offset = 0;
    int rc;

    do {
        rc = read_installed_packages(os_id, packages, 256, offset, &count);
        if (rc < 0) {
            ucs_log(LOG_FILE, LOG_ERROR, "PACKAGE_SCANNER", _("Failed to scan installed packages"));
            return -1;
        }

        for (size_t i = 0; i < count; i++) {
            ucs_log(LOG_FILE, LOG_INFO,
                    "PACKAGE_SCANNER",
                    _("Found id=%s version=%s"),
                    packages[i].id,
                    packages[i].version);
        }

        offset += count;
    } while (rc == 1);

    return 0;
}
