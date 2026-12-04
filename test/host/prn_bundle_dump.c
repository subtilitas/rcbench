/**
 * @file prn_bundle_dump.c
 * @brief prnb_read() of one file, for test/host/prn_bundle_parity.py.
 *
 * usage: prn_bundle_dump BUNDLE MAJOR MINOR PATCH
 *
 * Prints `OK <files>` and each file's `<id> <version> <offset> <bytes>`, or
 * `B<code> <line>` and, for B10, prn_parse()'s `E<code> <line>`.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>

#include "prn_bundle.h"

/** @brief The bundle, one byte past the largest so a longer one shows. */
static uint8_t g_b[PRNB_BYTES_MAX + 1u];
/** @brief prn_parse()'s scratch. */
static prn_spec_t g_spec;
/** @brief The files read. */
static prnb_t g_bl;

/**
 * @brief Read the file named on the command line and print the verdict.
 * @param argc the count of arguments, 5
 * @param argv the program, the file and the release's three numbers
 * @return 0, or 2 for a usage error
 */
int main(int argc, char **argv)
{
    if (argc != 5) {
        fprintf(stderr, "usage: %s BUNDLE MAJOR MINOR PATCH\n", argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (f == NULL) {
        return 2;
    }
    const size_t n = fread(g_b, 1u, sizeof(g_b), f);
    fclose(f);
    const fw_version_t rel = { (uint16_t)atoi(argv[2]),
                               (uint16_t)atoi(argv[3]),
                               (uint16_t)atoi(argv[4]), 0u };
    prnb_res_t res;
    if (!prnb_read(g_b, n, rel, &g_spec, &g_bl, &res)) {
        printf("B%02u %u", (unsigned)res.err, (unsigned)res.line);
        if (res.err == PRNB_E_FILE) {
            printf(" E%02u %u", (unsigned)res.perr.code,
                   (unsigned)res.perr.line);
        }
        printf("\n");
        return 0;
    }
    printf("OK %u\n", g_bl.n);
    for (unsigned i = 0; i < g_bl.n; ++i) {
        printf("%s %u %u %u\n", g_bl.f[i].id, (unsigned)g_bl.f[i].version,
               (unsigned)g_bl.f[i].off, (unsigned)g_bl.f[i].len);
    }
    return 0;
}
