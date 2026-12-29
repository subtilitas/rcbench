/**
 * @file
 * @brief The figures between LOGS' two cursors (log_meas.h) of a set of
 *        files, as JSON, for the browser log viewer to be held to.
 *
 * Each case is a CSV text written here, the columns loaded by name and the
 * pairs of rows measured.  A pair holds the time between the cursors and
 * its frequency, and per series the figures of log_meas(): `null` stands
 * for a figure there is none of.  Doubles are written with 17 significant
 * digits, so each reads back as the same value.  The texts beside them are
 * log_meas_text()'s.
 *
 * Usage, from the repository root:
 *
 *     cursor_figures --write OUT   write OUT
 *     cursor_figures --check OUT   exit 1 when OUT differs
 *
 * The host suite runs --check on viewer/test/cursor-figures.json; the
 * viewer's unit tests read that file.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "log_csv.h"
#include "log_fields.h"
#include "log_meas.h"

/** @brief Room for one case's CSV text, bytes. */
#define CSV_MAX (16 * 1024)

/** @brief The CSV text of the case being written. */
static char g_csv[CSV_MAX];
static size_t g_len;  /**< its length, bytes */

/**
 * @brief Add to the CSV text; a text past its room ends the program.
 * @param fmt  As printf().
 */
__attribute__((format(printf, 1, 2)))
static void add(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    const int n = vsnprintf(g_csv + g_len, CSV_MAX - g_len, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= CSV_MAX - g_len) {
        fputs("cursor_figures: a case is too long\n", stderr);
        exit(1);
    }
    g_len += (size_t)n;
}

/** @brief A MOTOR run of 40 rows at 53ms and its END row. */
static void motor(void)
{
    add("time (s);voltage (V);current (A);power (W);rpm (rpm);throttle (%%);"
        "source;event\n");
    for (int i = 0; i < 40; ++i) {
        const double u = 12.6 - 0.011 * i;
        const double c = 0.5 + 0.21 * (double)(i % 17);
        add("%.3f;%.3f;%.3f;%.2f;%d;%.1f;measured;\n", 0.053 * i, u, c, u * c,
            1000 + 371 * (i % 23), 2.5 * i);
    }
    add("%.3f;;;;;;measured;END\n", 0.053 * 40);
}

/** @brief A SUPPL run whose current turns negative. */
static void supply(void)
{
    add("time (s);set (V);voltage (V);limit (A);current (A);mode;source\n");
    for (int i = 0; i < 30; ++i) {
        add("%.3f;5.00;%.3f;2.00;%.3f;CV;measured\n", 0.05 * i,
            4.99 + 0.002 * (double)(i % 5), 0.9 - 0.08 * i);
    }
}

/** @brief A file without a time column. */
static void no_time(void)
{
    add("voltage (V);current (A)\n");
    for (int i = 0; i < 12; ++i) {
        add("%.2f;%.3f\n", 7.4 - 0.03 * ((i * 5) % 12),
            0.2 * ((i * 7) % 12) - 0.4);
    }
}

/** @brief Cells that are empty or no number, and rows of one time of which
 *         the last holds the sample. */
static void cells(void)
{
    add("time (s);voltage (V);current (A);window;ch1 current (A);"
        "ch1 voltage (V)\n");
    add("0.000;;0.100;1;0.10;5.0\n");       /* no voltage yet             */
    add("0.050;5.00;0.200;2;0.20;5.0\n");
    add("0.100;5.00;0.300;3;0.30;5.0\n");
    add("0.150;;;4;0.40;5.0\n");             /* a poll of two windows: ... */
    add("0.150;5.10;0.400;5;0.50;5.0\n");    /* ... its sample             */
    add("0.200;5.10;;6;0.60;\n");            /* a current missing          */
    add("0.250;5.10;0.600;;;\n");            /* a window missing           */
    add("0.300;5.20;n/a;7;0.70;4.9\n");      /* an unreadable current      */
    add("0.350;5.20;0.800;8;0.80;4.9\n");
    add("0.400;5.20;0.900;9;0.90;4.9\n");
}

/** @brief Steps of 0.1s, one of exactly 0.5s and one of 0.6s. */
static void pauses(void)
{
    static const double t[] = { 0.0, 0.1, 0.2, 0.7, 0.8, 0.9, 1.5, 1.6 };
    add("time (s),ina voltage (V),ina current (A)\n");
    for (int i = 0; i < 8; ++i) {
        add("%.1f,%.2f,%.2f\n", t[i], 11.0 + 0.1 * i, 1.0 + 0.5 * i);
    }
}

/** @brief One row. */
static void one_row(void)
{
    add("time (s);voltage (V);current (A)\n0.250;8.00;1.500\n");
}

/** @brief A servo node's log in ms, mA and mV. */
static void node(void)
{
    add("time (ms);window;s1 current (mA);s1 max (mA);s1 voltage (mV);"
        "s2 current (mA)\n");
    for (int i = 0; i < 20; ++i) {
        add("%d;%d;%d;%d;%d;%d\n", 50 * i, 4000 + i, 231 + 13 * (i % 7),
            531 + 9 * i, 5993 - 3 * i, 390 - 11 * i);
    }
}

/** @brief The watch channels' names, beside the ESC's current and columns
 *         no bench writes. */
static void names(void)
{
    add("time (s);Out 12 current (A);out 12 voltage (V);"
        "out 3 0x4A ch2 current (A);out 3 0x4A ch2 voltage (V);"
        "esc current (A);esc voltage (V);battery current (A);"
        "battery voltage (V);supply max (A);node s4 current (A);"
        "node s4 voltage (V);prog 5v current (A);prog 5v voltage (V)\n");
    for (int i = 0; i < 6; ++i) {
        add("%.2f;%.2f;6.00;%.2f;5.00;%.1f;12.0;%.1f;12.0;%.1f;%.2f;5.50;"
            "%.3f;5.05\n", 0.05 * i, 0.1 * i, 0.2 * i, 1.0 * i, 1.0 * i,
            2.0 * i, 0.3 * i, 0.001 * i);
    }
}

/** @brief A German file: `;` and a decimal comma, no source in its names. */
static void german(void)
{
    add("Zeit (s);Spannung (V);Strom (A);Weg (mm)\n");
    for (int i = 0; i < 10; ++i) {
        add("0,%d;22,%d;%d,25;%d,5\n", i, 34 - i, i % 4, i * i);
    }
}

/** @brief A time column that steps back: the rows are numbered. */
static void backwards(void)
{
    add("time (s);voltage (V);current (A)\n"
        "0.0;5.0;1.0\n0.1;5.1;1.1\n0.05;5.2;1.2\n0.2;5.3;1.3\n");
}

/** @brief Two rows of one time beside another, and tiny steps. */
static void same_time(void)
{
    add("time (s);voltage (V);current (A)\n"
        "0.000;5.000;0.0001\n0.050;5.000;0.0002\n0.050;5.500;0.0004\n"
        "0.051;5.000;0.0002\n");
}

/** @brief A LIMIT RUN's shape: the pulse down and up again from 1500us, so
 *         rows between two pulses lie apart in the file. */
static void there_and_back(void)
{
    add("row;pulse (us);current (A);angle (deg)\n");
    for (int i = 0; i < 24; ++i) {
        const int us = 1500 + ((i < 12) ? -20 * i : 20 * (i - 12));
        add("%d;%d;%.3f;%.1f\n", i + 1, us, 0.17 + 0.004 * ((i * 5) % 9),
            0.045 * (us - 1500));
    }
}

/** @brief One case: a file, the columns loaded and the pairs measured. */
typedef struct {
    const char *name;               /**< what it is                       */
    void (*make)(void);             /**< writes its CSV text              */
    bool timed;                     /**< measured over time; else over the
                                         first column loaded              */
    const char *cols[LOG_MAX_SERIES];  /**< the columns, NULL ended       */
    int pairs[8][2];                /**< A's and B's rows; {-1, -1} ends  */
} case_t;

/** @brief The cases. */
static const case_t k_cases[] = {
    { "a MOTOR run with its END row", motor, true,
      { "throttle", "rpm", "current", "voltage" },
      { { 0, 39 }, { 5, 25 }, { 25, 5 }, { 12, 12 }, { 12, 13 }, { 30, 40 },
        { 40, 40 }, { -1, -1 } } },
    { "a MOTOR run, the current without its voltage", motor, true,
      { "current", "rpm" }, { { 0, 39 }, { -1, -1 } } },
    { "a SUPPLY run with a negative current", supply, true,
      { "set", "voltage", "limit", "current" },
      { { 0, 29 }, { 20, 29 }, { 29, 0 }, { -1, -1 } } },
    { "no time column", no_time, true, { "voltage", "current" },
      { { 0, 11 }, { 11, 3 }, { 4, 4 }, { -1, -1 } } },
    { "cells without a number", cells, true,
      { "voltage", "current", "ch1 current", "ch1 voltage" },
      { { 0, 9 }, { 1, 4 }, { 4, 6 }, { 5, 7 }, { 3, 4 }, { 8, 9 },
        { 9, 1 }, { -1, -1 } } },
    { "steps of 0.5s and of 0.6s", pauses, true,
      { "ina voltage", "ina current" },
      { { 0, 7 }, { 0, 5 }, { 5, 6 }, { 6, 7 }, { 7, 0 }, { -1, -1 } } },
    { "one row", one_row, true, { "voltage", "current" },
      { { 0, 0 }, { -1, -1 } } },
    { "a servo node's log in ms, mA and mV", node, true,
      { "s1 current", "s1 voltage", "s1 max", "s2 current" },
      { { 0, 19 }, { 15, 2 }, { -1, -1 } } },
    { "a watch channel, one named with its part", names, true,
      { "out 12 current", "out 12 voltage", "out 3 0x4a ch2 current",
        "out 3 0x4a ch2 voltage" }, { { 0, 5 }, { -1, -1 } } },
    { "currents no voltage belongs to", names, true,
      { "esc current", "esc voltage", "battery current",
        "battery voltage" }, { { 0, 5 }, { -1, -1 } } },
    { "a voltage of another source", names, true,
      { "node s4 current", "prog 5v voltage", "supply max",
        "out 12 voltage" }, { { 0, 5 }, { -1, -1 } } },
    { "node and programming port", names, true,
      { "node s4 current", "node s4 voltage", "prog 5v current",
        "prog 5v voltage" }, { { 0, 5 }, { -1, -1 } } },
    { "a file of other names, decimal comma", german, true,
      { "Spannung", "Strom", "Weg" }, { { 1, 8 }, { -1, -1 } } },
    { "a time column that steps back", backwards, true,
      { "voltage", "current" }, { { 0, 3 }, { -1, -1 } } },
    { "two rows of one time", same_time, true, { "voltage", "current" },
      { { 1, 2 }, { 0, 3 }, { 0, 2 }, { -1, -1 } } },
    { "an XY graph: the rows between two pulses", there_and_back, false,
      { "pulse", "current", "angle" },
      { { 9, 3 }, { 3, 9 }, { 6, 17 }, { 4, 4 }, { 11, 23 },
        { -1, -1 } } },
};

/**
 * @brief Write a text as a JSON string.
 * @param out  The stream.
 * @param s    The text, ASCII.
 */
static void put_str(FILE *out, const char *s)
{
    fputc('"', out);
    for (; *s != '\0'; ++s) {
        if (*s == '\n') {
            fputs("\\n", out);
        } else {
            fputc(*s, out);
        }
    }
    fputc('"', out);
}

/**
 * @brief Write a figure, or null.
 * @param out   The stream.
 * @param key   Its key.
 * @param have  Whether there is one.
 * @param v     The figure.
 */
static void put_num(FILE *out, const char *key, bool have, double v)
{
    fprintf(out, ", \"%s\": ", key);
    if (have) {
        fprintf(out, "%.17g", v);
    } else {
        fputs("null", out);
    }
}

/**
 * @brief Write a figure's text of log_meas_text(), or null.
 * @param out   The stream.
 * @param key   Its key.
 * @param have  Whether there is one.
 * @param v     The figure.
 * @param unit  Its unit.
 */
static void put_text(FILE *out, const char *key, bool have, double v,
                     const char *unit)
{
    char text[64];
    log_meas_text(text, sizeof(text), v, unit);
    fprintf(out, ", \"%s\": ", key);
    if (have) {
        put_str(out, text);
    } else {
        fputs("null", out);
    }
}

/** @brief The names of the log_meas_why_t values. */
static const char *const k_why[] = {
    "OK", "NO_CURRENT", "NO_TIME", "NO_VOLTAGE", "NO_SPAN",
};

/**
 * @brief Write one series' figures between two rows.
 * @param out    The stream.
 * @param d      The build.
 * @param k      The series.
 * @param pair   A's and B's row.
 * @param rows   The axis.
 * @return false when log_meas() refuses the rows.
 */
static bool put_series(FILE *out, const log_data_t *d, int k,
                       const int *pair, const log_meas_rows_t *rows)
{
    log_meas_t m;
    if (!log_meas(d, k, pair[0], pair[1], rows, &m)) {
        return false;
    }
    fputs("\n      {\"name\": ", out);
    put_str(out, d->field[k].name);
    put_num(out, "a", m.at_a, m.a);
    put_num(out, "b", m.at_b, m.b);
    put_num(out, "diff", m.at_a && m.at_b, m.diff);
    fprintf(out, ",\n       \"n\": %d", m.n);
    put_num(out, "min", m.n > 0, m.min);
    put_num(out, "max", m.n > 0, m.max);
    put_num(out, "mean", m.n > 0, m.mean);
    put_num(out, "pp", m.n > 0, m.pp);
    fputs(",\n       ", out);
    char per_s[LOG_UNIT_MAX + 4];
    snprintf(per_s, sizeof(per_s), "%s/s", d->field[k].unit);
    fprintf(out, "\"no_charge\": \"%s\", \"no_energy\": \"%s\"",
            k_why[m.no_charge], k_why[m.no_energy]);
    put_num(out, "slope", m.has_slope, m.slope);
    put_text(out, "slope_text", m.has_slope, m.slope, per_s);
    const bool q = m.no_charge == LOG_MEAS_OK;
    const bool e = m.no_energy == LOG_MEAS_OK;
    put_num(out, "mah", q, m.mah);
    put_text(out, "mah_text", q, m.mah, "mAh");
    fprintf(out, ", \"charge_gaps\": %s", m.charge_gaps ? "true" : "false");
    fputs(",\n       \"voltage\": ", out);
    const int v = log_meas_voltage(d, k, NULL);
    if (v >= 0) {
        put_str(out, d->field[v].name);
    } else {
        fputs("null", out);
    }
    put_num(out, "wh", e, m.wh);
    put_text(out, "wh_text", e, m.wh, "Wh");
    put_num(out, "watt", e, m.watt);
    put_text(out, "watt_text", e, m.watt, "W");
    fprintf(out, ", \"energy_gaps\": %s}", m.energy_gaps ? "true" : "false");
    return true;
}

/**
 * @brief Write one case.
 * @param out  The stream.
 * @param c    The case.
 * @return false when its file does not read as the case says.
 */
static bool put_case(FILE *out, const case_t *c)
{
    g_len = 0;
    c->make();
    log_source_t src;
    log_mem_ctx_t mem;
    log_source_memory(&src, &mem, g_csv, g_len);
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    static log_analysis_t an;
    if (log_csv_analyse(&src, &opts, &an) != LOG_OK) {
        return false;
    }
    int picks[LOG_MAX_SERIES] = { 0 };
    int n = 0;
    for (; n < LOG_MAX_SERIES && c->cols[n] != NULL; ++n) {
        picks[n] = log_fields_find(&an, c->cols[n], true);
        if (picks[n] < 0) {
            return false;
        }
    }
    log_data_t d;
    if (log_csv_build(&src, &an, picks, n, &d) != LOG_OK) {
        return false;
    }
    fputs("{\"name\": ", out);
    put_str(out, c->name);
    fputs(",\n  \"csv\": ", out);
    put_str(out, g_csv);
    fputs(",\n  \"columns\": [", out);
    for (int k = 0; k < n; ++k) {
        fprintf(out, k > 0 ? ", %d" : "%d", picks[k]);
    }
    fprintf(out, "], \"timed\": %s, \"has_time\": %s, \"gap_ms\": %ld",
            c->timed ? "true" : "false", log_has_time(&d) ? "true" : "false",
            log_gap_ms(&d));
    /* Per series, a character a row: 1 where its cell is a number. */
    fputs(",\n  \"have\": [", out);
    for (int k = 0; k < n; ++k) {
        fputs(k > 0 ? ", \"" : "\"", out);
        for (int i = 0; i < d.count; ++i) {
            fputc(log_data_have(&d, k, i) ? '1' : '0', out);
        }
        fputc('"', out);
    }
    fputs("],\n  \"pairs\": [", out);
    const log_meas_rows_t rows = { .timed = c->timed,
                                   .x = c->timed ? NULL : d.value[0] };
    bool ok = true;
    for (int p = 0; ok && c->pairs[p][0] >= 0; ++p) {
        double dt = 0.0;
        double hz = 0.0;
        const bool some = log_meas_time(&d, c->pairs[p][0], c->pairs[p][1],
                                        &dt, &hz);
        fprintf(out, "%s\n    {\"rows\": [%d, %d]", p > 0 ? "," : "",
                c->pairs[p][0], c->pairs[p][1]);
        put_num(out, "dt", log_has_time(&d), dt);
        put_num(out, "hz", some, hz);
        put_text(out, "hz_text", some, hz, "Hz");
        fputs(", \"series\": [", out);
        for (int k = 0; ok && k < n; ++k) {
            fputs(k > 0 ? "," : "", out);
            ok = put_series(out, &d, k, c->pairs[p], &rows);
        }
        fputs("]}", out);
    }
    fputs("]}", out);
    log_data_free(&d);
    return ok;
}

/**
 * @brief Whether a file holds a text and nothing else.
 * @param path  The file.
 * @param text  The text.
 * @param len   Its length, bytes.
 * @return true when they are equal.
 */
static bool same_file(const char *path, const char *text, size_t len)
{
    FILE *f = fopen(path, "rb");
    char *old = (char *)malloc(len + 1u);
    const size_t got = (f != NULL && old != NULL)
                           ? fread(old, 1, len + 1u, f) : 0u;
    const bool same = old != NULL && got == len
                      && memcmp(old, text, len) == 0;
    free(old);
    if (f != NULL) {
        fclose(f);
    }
    return same;
}

/**
 * @brief Write or check the figures file.
 * @param argc  The argument count.
 * @param argv  --write or --check, and the JSON file.
 * @return 0 when written or equal, 1 on a difference or an error, 2 for a
 *         wrong call.
 */
int main(int argc, char **argv)
{
    const bool write = argc == 3 && strcmp(argv[1], "--write") == 0;
    if (!write && (argc != 3 || strcmp(argv[1], "--check") != 0)) {
        fputs("usage: cursor_figures --write|--check OUT\n", stderr);
        return 2;
    }
    char *text = NULL;
    size_t len = 0;
    FILE *out = open_memstream(&text, &len);
    if (out == NULL) {
        return 1;
    }
    fputs("[\n", out);
    int rc = 0;
    for (size_t i = 0; i < sizeof(k_cases) / sizeof(k_cases[0]); ++i) {
        fputs(i > 0 ? ",\n" : "", out);
        if (!put_case(out, &k_cases[i])) {
            fprintf(stderr, "cursor_figures: %s: a case is refused\n",
                    k_cases[i].name);
            rc = 1;
        }
    }
    fputs("\n]\n", out);
    fclose(out);
    if (rc == 0 && write) {
        FILE *f = fopen(argv[2], "wb");
        rc = (f == NULL || fwrite(text, 1, len, f) != len) ? 1 : 0;
        if (f != NULL) {
            fclose(f);
        }
    } else if (rc == 0 && !same_file(argv[2], text, len)) {
        fprintf(stderr, "%s differs from the C figures; run cursor_figures "
                "--write %s\n", argv[2], argv[2]);
        rc = 1;
    }
    free(text);
    return rc;
}
