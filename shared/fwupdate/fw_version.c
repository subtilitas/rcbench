/**
 * @file fw_version.c
 * @brief fw_version.h says what is read and how strictly.
 *
 * SPDX-License-Identifier: MIT
 */

#include "fw_version.h"

#include <stdio.h>
#include <string.h>

bool fw_version_parse_rc(const char *s, size_t n, uint16_t *rc)
{
    uint32_t v = 0u;                     /* n 0: a final release */
    if (n != 0u) {
        if (s == NULL || n < 4u || n > 6u || memcmp(s, "-rc", 3u) != 0
            || s[3] == '0') {
            return false;
        }
        for (size_t i = 3u; i < n; ++i) {
            if (s[i] < '0' || s[i] > '9') {
                return false;
            }
            v = v * 10u + (uint32_t)(s[i] - '0');
        }
        if (v > FW_VERSION_RC_MAX) {
            return false;
        }
    }
    if (rc != NULL) {
        *rc = (uint16_t)v;
    }
    return true;
}

bool fw_version_parse(const char *text, size_t n, fw_version_t *out)
{
    if (text == NULL) {
        return false;
    }
    uint32_t part[3] = { 0u, 0u, 0u };
    unsigned which = 0u;
    unsigned digits = 0u;
    size_t i = 0u;
    for (; i < n && text[i] != '\0' && text[i] != '-'; ++i) {
        const char ch = text[i];
        if (ch >= '0' && ch <= '9') {
            part[which] = part[which] * 10u + (uint32_t)(ch - '0');
            if (part[which] > 0xFFFFu) {
                return false;
            }
            ++digits;
        } else if (ch == '.' && digits > 0u && which < 2u) {
            ++which;
            digits = 0u;
        } else {
            return false;
        }
    }
    if (which != 2u || digits == 0u) {
        return false;
    }
    size_t end = i;
    while (end < n && text[end] != '\0') {
        ++end;
    }
    uint16_t rc = 0u;
    if (!fw_version_parse_rc(text + i, end - i, &rc)) {
        return false;
    }
    if (out != NULL) {
        out->major = (uint16_t)part[0];
        out->minor = (uint16_t)part[1];
        out->patch = (uint16_t)part[2];
        out->rc = rc;
    }
    return true;
}

int fw_version_cmp_base(fw_version_t a, fw_version_t b)
{
    if (a.major != b.major) {
        return (a.major < b.major) ? -1 : 1;
    }
    if (a.minor != b.minor) {
        return (a.minor < b.minor) ? -1 : 1;
    }
    if (a.patch != b.patch) {
        return (a.patch < b.patch) ? -1 : 1;
    }
    return 0;
}

int fw_version_cmp(fw_version_t a, fw_version_t b)
{
    const int base = fw_version_cmp_base(a, b);
    if (base != 0 || a.rc == b.rc) {
        return base;
    }
    /* The final release, rc 0, above every candidate of it. */
    if (a.rc == 0u) {
        return 1;
    }
    if (b.rc == 0u) {
        return -1;
    }
    return (a.rc < b.rc) ? -1 : 1;
}

bool fw_version_format(fw_version_t v, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return false;
    }
    int k;
    if (v.rc != 0u) {
        k = snprintf(out, n, "%u.%u.%u-rc%u", (unsigned)v.major,
                     (unsigned)v.minor, (unsigned)v.patch, (unsigned)v.rc);
    } else {
        k = snprintf(out, n, "%u.%u.%u", (unsigned)v.major,
                     (unsigned)v.minor, (unsigned)v.patch);
    }
    return k > 0 && (size_t)k < n;
}
