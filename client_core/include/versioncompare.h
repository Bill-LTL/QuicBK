#ifndef UCSB_VERSION_COMPARE_H
#define UCSB_VERSION_COMPARE_H

#include <stddef.h>

typedef struct {
    char raw[256];
    char upstream[192];
    char release[96];
} VersionSpec;

/*
 * Normalized version spec.
 *
 * 1) software_version = upstream version, e.g. "147.0" for Firefox
 * 2) linux_package_version = distro-managed release metadata, e.g. "-1" for Arch
 *
 * Comparison rule:
 *   - compare upstream version first
 *   - only if upstream version is equal, compare package release
 *   - release is optional; empty release is treated as 0
 */
int parse_version_spec(const char *raw_version, VersionSpec *out);
int compare_version_strings(const char *left_raw, const char *right_raw);
int compare_version_specs(const VersionSpec *left, const VersionSpec *right);
int version_in_range(const char *installed_version, const char *range_expression);

#endif
