/**
 * @file
 * @brief The CSV reader's figures of every file in the corpus, as JSON, for
 *        the browser log viewer's reader (viewer/src/reader) to be held to.
 *
 * For each `.csv` file (any case of the suffix) in the folders named, in
 * name order: the analysis with the default options (log_csv_analyse()),
 * the preset its header and name match (log_preset_match()), and the build
 * of the preset's columns, or of the first numeric ones when no preset
 * matches (log_csv_build()).  Doubles are written with 17 significant
 * digits and floats with 9, so each reads back as the same value; every
 * sample array is written as the FNV-1a hash (Fowler-Noll-Vo, 32 bits) of
 * its floats' bytes, little-endian, with its first 3 values.  Strings are
 * written byte for byte: a byte above 0x7E as \\u00XX.
 *
 * Usage, from the repository root:
 *
 *     log_figures --write OUT DIR...   write OUT
 *     log_figures --check OUT DIR...   exit 1 when OUT differs
 *
 * The host suite runs --check on viewer/test/reader-figures.json; the
 * viewer's unit tests read that file.
 *
 * SPDX-License-Identifier: MIT
 */

#include <dirent.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "log_csv.h"
#include "log_preset.h"

/** @brief Most files in one folder. */
#define MAX_FILES 64

/**
 * @brief Write a byte string as a JSON string.
 * @param out  The stream.
 * @param s    The bytes.
 */
static void put_str(FILE *out, const char *s)
{
    fputc('"', out);
    for (const unsigned char *p = (const unsigned char *)s; *p != 0u; ++p) {
        if (*p == '"' || *p == '\\') {
            fprintf(out, "\\%c", *p);
        } else if (*p < 0x20u || *p > 0x7Eu) {
            fprintf(out, "\\u%04x", *p);
        } else {
            fputc(*p, out);
        }
    }
    fputc('"', out);
}

/**
 * @brief Write a double so that it reads back as the same value.
 * @param out  The stream.
 * @param v    The value; NaN and infinities as null.
 */
static void put_num(FILE *out, double v)
{
    if (isfinite(v)) {
        fprintf(out, "%.17g", v);
    } else {
        fputs("null", out);
    }
}

/**
 * @brief Write a float so that it reads back as the same value.
 * @param out  The stream.
 * @param v    The value; NaN as null.
 */
static void put_float(FILE *out, float v)
{
    if (isfinite(v)) {
        fprintf(out, "%.9g", (double)v);
    } else {
        fputs("null", out);
    }
}

/**
 * @brief FNV-1a over the little-endian bytes of an array of floats.
 * @param v  The floats.
 * @param n  How many.
 * @return The hash.
 */
static uint32_t fnv_floats(const float *v, int n)
{
    uint32_t h = 2166136261u;
    for (int i = 0; i < n; ++i) {
        uint32_t bits;
        memcpy(&bits, &v[i], sizeof(bits));
        for (int b = 0; b < 4; ++b) {
            h ^= (bits >> (8 * b)) & 0xFFu;
            h *= 16777619u;
        }
    }
    return h;
}

/**
 * @brief Write an array's hash and its first values.
 * @param out  The stream.
 * @param v    The floats.
 * @param n    How many.
 */
static void put_series(FILE *out, const float *v, int n)
{
    fprintf(out, "{\"hash\": %u, \"head\": [", (unsigned)fnv_floats(v, n));
    for (int i = 0; i < n && i < 3; ++i) {
        fputs(i > 0 ? ", " : "", out);
        put_float(out, v[i]);
    }
    fputs("]}", out);
}

/** @brief The names of the log_err_t values, as the viewer names them. */
static const char *const k_err[] = {
    "OK", "READ", "NO_HEADER", "NO_ROWS", "NO_NUMERIC", "TOO_MANY_COLUMNS",
    "MEMORY", "ARG",
};

/** @brief The names of the presets, as the viewer names them. */
static const char *const k_preset[LOG_PRESET_COUNT] = {
    "NONE", "LIMIT", "RUDDR_SEARCH", "RUDDR_STEPS", "ATEST", "SERVO",
    "MOTOR", "SUPPL", "SERVO_PULSE", "RSRV",
};

/**
 * @brief Write the analysis of one file.
 * @param out  The stream.
 * @param an   The analysis.
 */
static void put_analysis(FILE *out, const log_analysis_t *an)
{
    fputs("  \"delimiter\": ", out);
    const char d[2] = { an->delimiter, '\0' };
    put_str(out, d);
    fprintf(out, ", \"convention\": \"%s\", \"confident\": %s, "
            "\"conflict\": %s,\n",
            an->convention == LOG_CONV_DE ? "DE" : "EN",
            an->convention_confident ? "true" : "false",
            an->convention_conflict ? "true" : "false");
    fprintf(out, "  \"votes\": [%d, %d, %d], \"time_index\": %d, "
            "\"time_unit\": ", an->votes.de, an->votes.en,
            an->votes.ambiguous, an->time_index);
    put_str(out, an->time_unit);
    fprintf(out, ",\n  \"row_count\": %d, \"ragged_rows\": %d, "
            "\"long_rows\": %d, \"max_fields\": %d, \"truncated\": %s, "
            "\"cut_row\": %s,\n  \"columns\": [", an->row_count,
            an->ragged_rows, an->long_rows, an->max_fields,
            an->truncated ? "true" : "false", an->cut_row ? "true" : "false");
    for (int c = 0; c < an->n_columns; ++c) {
        const log_column_t *col = &an->columns[c];
        fputs(c > 0 ? ",\n    {" : "\n    {", out);
        fputs("\"raw\": ", out);
        put_str(out, col->raw_header);
        fputs(", \"name\": ", out);
        put_str(out, col->name);
        fputs(", \"unit\": ", out);
        put_str(out, col->unit);
        fputs(", \"samples\": [", out);
        for (int k = 0; k < LOG_SAMPLES && k < an->row_count; ++k) {
            fputs(k > 0 ? ", " : "", out);
            put_str(out, col->sample[k]);
        }
        fprintf(out, "], \"non_empty\": %d, \"parsed\": %d, \"bounds\": %d, "
                "\"unit_from_values\": %s, \"mixed_units\": %s, "
                "\"numeric\": %s, \"monotonic\": %s, \"min\": ",
                col->non_empty, col->parsed, col->bounds,
                col->unit_from_values ? "true" : "false",
                col->mixed_units ? "true" : "false",
                col->numeric ? "true" : "false",
                col->monotonic ? "true" : "false");
        put_num(out, col->min);
        fputs(", \"max\": ", out);
        put_num(out, col->max);
        fputs(", \"first\": ", out);
        put_num(out, col->first);
        fputs(", \"last\": ", out);
        put_num(out, col->last);
        fputc('}', out);
    }
    fputs("]", out);
}

/**
 * @brief Write the build of one file.
 * @param out   The stream.
 * @param data  The build.
 */
static void put_data(FILE *out, const log_data_t *data)
{
    fprintf(out, ",\n  \"count\": %d, \"time_name\": ", data->count);
    put_str(out, data->time_name);
    fputs(", \"build_time_unit\": ", out);
    put_str(out, data->time_unit);
    fprintf(out, ", \"unparsed_cells\": %d,\n  \"duration_s\": ",
            data->unparsed_cells);
    put_num(out, data->duration_s);
    fputs(", \"median_dt_s\": ", out);
    put_num(out, data->median_dt_s);
    fputs(", \"max_gap_s\": ", out);
    put_num(out, data->max_gap_s);
    fputs(", \"rate_hz\": ", out);
    put_num(out, data->rate_hz);
    fputs(",\n  \"time\": ", out);
    put_series(out, data->time, data->count);
    fputs(",\n  \"fields\": [", out);
    for (int k = 0; k < data->n_fields; ++k) {
        const log_field_t *f = &data->field[k];
        fputs(k > 0 ? ",\n    {" : "\n    {", out);
        fputs("\"name\": ", out);
        put_str(out, f->name);
        fputs(", \"unit\": ", out);
        put_str(out, f->unit);
        fputs(", \"group\": ", out);
        put_str(out, f->group);
        fprintf(out, ", \"column\": %d, \"min\": ", f->column);
        put_float(out, f->min);
        fputs(", \"max\": ", out);
        put_float(out, f->max);
        fprintf(out, ", \"constant\": %s, \"mixed_units\": %s, "
                "\"values\": ", f->constant ? "true" : "false",
                f->mixed_units ? "true" : "false");
        put_series(out, data->value[k], data->count);
        fputc('}', out);
    }
    fputs("]", out);
}

/**
 * @brief Write the figures of one file.
 * @param out    The stream.
 * @param path   The file's path, as written in the JSON.
 * @param name   The file's name, for the preset.
 * @param first  It is the first file written.
 * @return 0, or 1 when the file cannot be opened.
 */
static int put_file(FILE *out, const char *path, const char *name,
                    bool first)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "log_figures: cannot open %s\n", path);
        return 1;
    }
    log_source_t src;
    log_source_stdio(&src, f);
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    static log_analysis_t an;
    const log_err_t err = log_csv_analyse(&src, &opts, &an);
    fputs(first ? "{\n  \"file\": " : ",\n{\n  \"file\": ", out);
    put_str(out, path);
    fprintf(out, ", \"analyse\": \"%s\",\n", k_err[err]);
    if (err == LOG_OK) {
        put_analysis(out, &an);
        const log_preset_id_t id = log_preset_match(&an, name);
        int picks[LOG_MAX_SERIES];
        const int n = log_preset_picks(id, &an, picks, LOG_MAX_SERIES);
        fprintf(out, ",\n  \"preset\": \"%s\", \"picks\": [", k_preset[id]);
        for (int k = 0; k < n; ++k) {
            fprintf(out, k > 0 ? ", %d" : "%d", picks[k]);
        }
        log_data_t data;
        const log_err_t berr = log_csv_build(&src, &an, n > 0 ? picks : NULL,
                                             n, &data);
        fprintf(out, "], \"build\": \"%s\"", k_err[berr]);
        if (berr == LOG_OK) {
            put_data(out, &data);
            log_data_free(&data);
        }
    } else {
        fprintf(out, "  \"cut_row\": %s", an.cut_row ? "true" : "false");
    }
    fputs("\n}", out);
    fclose(f);
    return 0;
}

/**
 * @brief Order names for qsort(), byte by byte.
 * @param a  A const char **.
 * @param b  A const char **.
 * @return As strcmp().
 */
static int cmp_name(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/**
 * @brief Write the figures of every CSV file in one folder.
 * @param out    The stream.
 * @param dir    The folder.
 * @param first  Set while no file has been written; cleared after one.
 * @return 0, or 1 when the folder or a file cannot be read.
 */
static int put_dir(FILE *out, const char *dir, bool *first)
{
    DIR *d = opendir(dir);
    if (d == NULL) {
        fprintf(stderr, "log_figures: cannot open %s\n", dir);
        return 1;
    }
    char *names[MAX_FILES] = { NULL };
    int n = 0;
    const struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        const size_t len = strlen(e->d_name);
        if (len > 4u && strcasecmp(e->d_name + len - 4u, ".csv") == 0
            && n < MAX_FILES) {
            char *name = strdup(e->d_name);
            if (name == NULL) {
                closedir(d);
                for (int i = 0; i < n; ++i) {
                    free(names[i]);
                }
                return 1;
            }
            names[n++] = name;
        }
    }
    closedir(d);
    qsort((void *)names, (size_t)n, sizeof(names[0]), cmp_name);
    int rc = 0;
    for (int i = 0; i < n; ++i) {
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
        rc |= put_file(out, path, names[i], *first);
        *first = false;
        free(names[i]);
    }
    return rc;
}

/**
 * @brief Write or check the figures file.
 * @param argc  The argument count.
 * @param argv  --write or --check, the JSON file, the folders.
 * @return 0 when written or equal, 1 on a difference or a read error, 2 for
 *         a wrong call.
 */
int main(int argc, char **argv)
{
    if (argc < 4 || (strcmp(argv[1], "--write") != 0
                     && strcmp(argv[1], "--check") != 0)) {
        fprintf(stderr, "usage: log_figures --write|--check OUT DIR...\n");
        return 2;
    }
    char *text = NULL;
    size_t len = 0;
    FILE *out = open_memstream(&text, &len);
    if (out == NULL) {
        return 1;
    }
    fputs("[\n", out);
    bool first = true;
    int rc = 0;
    for (int i = 3; i < argc; ++i) {
        rc |= put_dir(out, argv[i], &first);
    }
    fputs("\n]\n", out);
    fclose(out);
    if (rc == 0 && strcmp(argv[1], "--write") == 0) {
        FILE *f = fopen(argv[2], "wb");
        rc = (f == NULL || fwrite(text, 1, len, f) != len) ? 1 : 0;
        if (f != NULL) {
            fclose(f);
        }
    } else if (rc == 0) {
        FILE *f = fopen(argv[2], "rb");
        char *old = (char *)malloc(len + 1u);
        const size_t got = (f != NULL && old != NULL)
                               ? fread(old, 1, len + 1u, f) : 0u;
        rc = (old == NULL || text == NULL || got != len
              || memcmp(old, text, len) != 0) ? 1 : 0;
        if (rc != 0) {
            fprintf(stderr, "%s differs from the C reader's figures; run "
                    "log_figures --write %s", argv[2], argv[2]);
            for (int i = 3; i < argc; ++i) {
                fprintf(stderr, " %s", argv[i]);
            }
            fputc('\n', stderr);
        }
        free(old);
        if (f != NULL) {
            fclose(f);
        }
    }
    free(text);
    return rc;
}
