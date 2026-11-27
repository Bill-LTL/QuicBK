#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "versioncompare.h"

static int is_all_digits(const char *s) {
    if (s == NULL || *s == '\0') {
        return 0;
    }

    while (*s != '\0') {
        if (!isdigit((unsigned char)*s)) {
            return 0;
        }
        s++;
    }

    return 1;
}

static int compare_plain_tokens(const char *left, const char *right) {
    if (left == NULL && right == NULL) {
        return 0;
    }
    if (left == NULL) {
        return -1;
    }
    if (right == NULL) {
        return 1;
    }

    if (strcmp(left, right) == 0) {
        return 0;
    }

    if (left[0] == '\0' && right[0] != '\0') {
        return -1;
    }
    if (left[0] != '\0' && right[0] == '\0') {
        return 1;
    }

    if (is_all_digits(left) && is_all_digits(right)) {
        long long a = strtoll(left, NULL, 10);
        long long b = strtoll(right, NULL, 10);
        return (a > b) - (a < b);
    }

    if (is_all_digits(left) && !is_all_digits(right)) {
        return 1;
    }
    if (!is_all_digits(left) && is_all_digits(right)) {
        return -1;
    }

    if (strcmp(left, "~") == 0) {
        return -1;
    }
    if (strcmp(right, "~") == 0) {
        return 1;
    }

    return strcmp(left, right);
}

static int compare_version_part_list(const char *left, const char *right) {
    char left_buf[128];
    char right_buf[128];
    char *left_tok = NULL;
    char *right_tok = NULL;
    char *left_save = NULL;
    char *right_save = NULL;
    int result = 0;

    if (left == NULL || right == NULL) {
        return 0;
    }

    snprintf(left_buf, sizeof(left_buf), "%s", left);
    snprintf(right_buf, sizeof(right_buf), "%s", right);

    left_tok = strtok_r(left_buf, ".", &left_save);
    right_tok = strtok_r(right_buf, ".", &right_save);

    while (left_tok != NULL || right_tok != NULL) {
        char left_seg[64] = {0};
        char right_seg[64] = {0};

        if (left_tok != NULL) {
            snprintf(left_seg, sizeof(left_seg), "%s", left_tok);
            left_tok = strtok_r(NULL, ".", &left_save);
        }

        if (right_tok != NULL) {
            snprintf(right_seg, sizeof(right_seg), "%s", right_tok);
            right_tok = strtok_r(NULL, ".", &right_save);
        }

        result = compare_plain_tokens(left_seg, right_seg);
        if (result != 0) {
            return result;
        }
    }

    return 0;
}

static void trim_spaces_in_place(char *s) {
    char *start = s;
    char *end;

    if (s == NULL) {
        return;
    }

    while (*start == ' ' || *start == '\t' || *start == '\n' || *start == '\r') {
        start++;
    }

    if (start != s) {
        memmove(s, start, strlen(start) + 1);
    }

    end = s + strlen(s);
    while (end > s && (*(end - 1) == ' ' || *(end - 1) == '\t' ||
                       *(end - 1) == '\n' || *(end - 1) == '\r')) {
        *(--end) = '\0';
    }
}

int version_in_range(const char *installed_version, const char *range_expression) {
    char expr[256];
    char op[8] = {0};
    char target[256] = {0};
    int cmp = 0;

    if (installed_version == NULL || range_expression == NULL) {
        return 0;
    }

    snprintf(expr, sizeof(expr), "%s", range_expression);
    trim_spaces_in_place(expr);

    if (expr[0] == '\0') {
        return 0;
    }

    if (strcmp(expr, "*") == 0) {
        return 1;
    }

    if (strncmp(expr, ">=", 2) == 0) {
        snprintf(op, sizeof(op), ">=");
        snprintf(target, sizeof(target), "%s", expr + 2);
    } else if (strncmp(expr, "<=", 2) == 0) {
        snprintf(op, sizeof(op), "<=");
        snprintf(target, sizeof(target), "%s", expr + 2);
    } else if (strncmp(expr, ">", 1) == 0) {
        snprintf(op, sizeof(op), ">");
        snprintf(target, sizeof(target), "%s", expr + 1);
    } else if (strncmp(expr, "<", 1) == 0) {
        snprintf(op, sizeof(op), "<");
        snprintf(target, sizeof(target), "%s", expr + 1);
    } else {
        snprintf(op, sizeof(op), "=");
        snprintf(target, sizeof(target), "%s", expr);
    }

    trim_spaces_in_place(target);

    if (target[0] == '\0') {
        return 0;
    }

    cmp = compare_version_strings(installed_version, target);

    if (strcmp(op, "=") == 0) {
        return cmp == 0;
    }
    if (strcmp(op, ">") == 0) {
        return cmp > 0;
    }
    if (strcmp(op, "<") == 0) {
        return cmp < 0;
    }
    if (strcmp(op, ">=") == 0) {
        return cmp >= 0;
    }
    if (strcmp(op, "<=") == 0) {
        return cmp <= 0;
    }

    return 0;
}

int parse_version_spec(const char *raw_version, VersionSpec *out) {
    char temp[192];
    char *sep = NULL;

    if (raw_version == NULL || out == NULL) {
        return -1;
    }

    snprintf(out->raw, sizeof(out->raw), "%s", raw_version);
    out->upstream[0] = '\0';
    out->release[0] = '\0';

    snprintf(temp, sizeof(temp), "%s", raw_version);
    sep = strchr(temp, '-');

    if (sep != NULL) {
        *sep = '\0';
        snprintf(out->upstream, sizeof(out->upstream), "%s", temp);
        snprintf(out->release, sizeof(out->release), "%s", sep + 1);
    } else {
        snprintf(out->upstream, sizeof(out->upstream), "%s", temp);
    }

    if (out->upstream[0] == '\0') {
        snprintf(out->upstream, sizeof(out->upstream), "%s", raw_version);
    }

    return 0;
}

int compare_version_specs(const VersionSpec *left, const VersionSpec *right) {
    int upstream_cmp = 0;
    int release_cmp = 0;

    if (left == NULL && right == NULL) {
        return 0;
    }
    if (left == NULL) {
        return -1;
    }
    if (right == NULL) {
        return 1;
    }

    upstream_cmp = compare_version_part_list(left->upstream, right->upstream);
    if (upstream_cmp != 0) {
        return upstream_cmp;
    }

    if (left->release[0] == '\0' && right->release[0] == '\0') {
        return 0;
    }
    if (left->release[0] == '\0') {
        return -1;
    }
    if (right->release[0] == '\0') {
        return 1;
    }

    release_cmp = compare_plain_tokens(left->release, right->release);
    return release_cmp;
}

int compare_version_strings(const char *left_raw, const char *right_raw) {
    VersionSpec left = {0};
    VersionSpec right = {0};

    if (left_raw == NULL && right_raw == NULL) {
        return 0;
    }
    if (parse_version_spec(left_raw == NULL ? "" : left_raw, &left) != 0) {
        return -1;
    }
    if (parse_version_spec(right_raw == NULL ? "" : right_raw, &right) != 0) {
        return -1;
    }

    return compare_version_specs(&left, &right);
}
