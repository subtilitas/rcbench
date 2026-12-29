/**
 * @file
 * @brief Reading a CSV log without knowing, in advance, what wrote it.
 *
 * A bench log can come from a transmitter, a charger, a datalogger or a
 * spreadsheet, and they disagree about nearly everything: comma, semicolon or
 * tab between fields, comma or dot for the decimal point, CRLF or LF between
 * rows, a byte-order mark or not, quoted fields with doubled quotes inside
 * them.  So nothing here is assumed: the delimiter and the decimal convention
 * are found by reading the file (see log_numbers.c for the evidence they are
 * found from), and the row splitter handles the quoting and line-ending cases
 * rather than trusting the file to be simple.  The sources, the row splitter
 * and the delimiter sniffer are in log_reader.c; the analysis and the build
 * of the plotted arrays are here.
 *
 * The source is behind read/rewind function pointers so the same reader runs
 * against a file on the card and against a string in a test, and the
 * allocator is injectable for the same reason: the parser can be held to an
 * exact allocation count without a heap under it.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_csv.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "log_csv_int.h"
#include "log_fields.h"

/* ----------------------------------------------------------- allocator --- */

/**
 * @brief The allocator of the series: malloc() and free() unless
 *        log_set_allocator() names others.
 */
typedef struct {
    void *(*alloc)(size_t);   /**< allocates the series */
    void (*release)(void *);  /**< frees what alloc gave */
} csv_mem_t;

/** @brief The allocator in use. */
static csv_mem_t s_mem = { .alloc = malloc, .release = free };

void log_set_allocator(void *(*alloc_fn)(size_t), void (*free_fn)(void *))
{
    s_mem.alloc = (alloc_fn != NULL) ? alloc_fn : malloc;
    s_mem.release = (free_fn != NULL) ? free_fn : free;
}

void *log_mem_alloc(size_t bytes)
{
    return s_mem.alloc(bytes);
}

void log_mem_free(void *p)
{
    if (p != NULL) {
        s_mem.release(p);
    }
}

const char *log_err_str(log_err_t err)
{
    switch (err) {
    case LOG_OK:                   return "ok";
    case LOG_ERR_READ:             return "could not read the file";
    case LOG_ERR_NO_HEADER:        return "no header line";
    case LOG_ERR_NO_ROWS:          return "no data rows below the header";
    case LOG_ERR_NO_NUMERIC:       return "no numeric columns -- check the delimiter";
    case LOG_ERR_TOO_MANY_COLUMNS: return "too many columns";
    case LOG_ERR_MEMORY:           return "out of memory";
    case LOG_ERR_ARG:              return "bad argument";
    default:                       return "unknown error";
    }
}

/* --------------------------------------------------------------- utils --- */

/**
 * @brief Strip white space from both ends of a string, in place.
 *
 * @param s  The string, changed in place.
 * @return The first character after the leading white space.
 */
static char *trim(char *s)
{
    while (*s != '\0' && isspace((unsigned char)*s)) {
        ++s;
    }
    size_t n = strlen(s);
    while (n > 0u && isspace((unsigned char)s[n - 1u])) {
        s[--n] = '\0';
    }
    return s;
}

/**
 * @brief Copy a string into a buffer, cut to fit without splitting a UTF-8
 * sequence.
 *
 * @param dst       Receives the copy, NUL-terminated.
 * @param dst_size  Size of @p dst, bytes.
 * @param src       The string to copy.
 */
static void copy_str(char *dst, size_t dst_size, const char *src)
{
    size_t n = strlen(src);
    if (n >= dst_size) {
        n = dst_size - 1u;
        while (n > 0u && ((unsigned char)src[n] & 0xC0u) == 0x80u) {
            --n;
        }
    }
    memcpy(dst, src, n);
    dst[n] = '\0';
}

/**
 * @brief Whether two strings are equal without regard to case.
 *
 * @param a  The first string.
 * @param b  The second string.
 * @return true when the strings are equal without regard to case.
 */
static bool ci_equal(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return false;
        }
        ++a;
        ++b;
    }
    return *a == *b;
}

/**
 * @brief Whether a string contains another, without regard to case.
 *
 * @param hay     The string searched.
 * @param needle  The string to find.
 * @return true when @p needle occurs in @p hay, without regard to case.
 */
static bool ci_contains(const char *hay, const char *needle)
{
    size_t n = strlen(needle);
    for (const char *p = hay; *p != '\0'; ++p) {
        size_t i = 0;
        while (i < n && p[i] != '\0' &&
               tolower((unsigned char)p[i]) == tolower((unsigned char)needle[i])) {
            ++i;
        }
        if (i == n) {
            return true;
        }
    }
    return false;
}

/* ------------------------------------------------------------- analysis -- */

void log_csv_opts_default(log_csv_opts_t *opts)
{
    memset(opts, 0, sizeof(*opts));
    opts->convention = LOG_CONV_AUTO;
    opts->ambiguous_as = LOG_AMBIG_THOUSANDS;
    opts->time_index = LOG_TIME_AUTO;
    opts->max_rows = LOG_DEFAULT_MAX_ROWS;
    opts->max_columns = LOG_MAX_COLUMNS;
}

/**
 * @brief One row read from the file: its text, its fields and their counts.
 */
typedef struct {
    char store[LOG_ROW_MAX]; /**< the row's text; the fields point into it */
    char *fields[LOG_MAX_COLUMNS]; /**< the fields stored */
    int n; /**< how many fields are stored */
    int total; /**< the true field count, which may exceed LOG_MAX_COLUMNS */
} row_buf_t;

/**
 * @brief The scratch of one analysis or build, apart from s_mem: without an
 *        initialiser it stays .bss, which the panel maps to PSRAM
 *        (psram_bss.lf).
 *
 * File-static rather than on the stack: a row buffer and a unit tally per
 * column come to about 3kB, which is too much for a UI task's stack on this
 * chip.  Analysis and build are called from one task, one file at a time;
 * they are not reentrant, and neither is the screen that drives them.
 */
typedef struct {
    row_buf_t        row;                    /**< the row buffer */
    log_unit_tally_t tally[LOG_MAX_COLUMNS]; /**< a unit tally per column */
} csv_work_t;

/** @brief The scratch, static and not on the stack. */
static csv_work_t s_work;

/**
 * @brief Read the next row that is not a blank line.  false at end of input.
 *
 * @param r          The row splitter.
 * @param delimiter  The field delimiter.
 * @param row        Receives the fields of the row.
 * @return true when a row was read; false at the end of input.
 */
static bool next_row(log_reader_t *r, char delimiter, row_buf_t *row)
{
    for (;;) {
        row->n = log_reader_row(r, delimiter, row->store, sizeof(row->store),
                                row->fields, LOG_MAX_COLUMNS, &row->total);
        if (row->n < 0) {
            return false;
        }
        if (row->total > 1) {
            return true;
        }
        if (row->n == 1 && trim(row->fields[0])[0] != '\0') {
            return true;
        }
    }
}

/**
 * @brief Does this row have anything in it at all?
 *
 * @param row  The row.
 * @return true when a field is not white space.
 */
static bool row_has_content(row_buf_t *row)
{
    for (int i = 0; i < row->n; ++i) {
        if (trim(row->fields[i])[0] != '\0') {
            return true;
        }
    }
    return false;
}

/** @brief The column names taken for a time column, in lower case. */
static const char *const k_time_names[] = {
    "time", "timestamp", "zeit", "zeitstempel", "t", "elapsed", "clock",
    "sekunden", "seconds", "millis", "micros",
};

/**
 * @brief The column names taken for a counter, in lower case.
 *
 * A rising first column under one of these counts rows or steps (the
 * bench's RUDDRnnn.CSV starts with "step"); it is not a time axis.
 */
static const char *const k_counter_names[] = {
    "step", "steps", "schritt", "row", "zeile", "index", "idx", "n", "nr",
    "no", "#", "sample", "count",
};

/**
 * @brief Whether a column name is a counter's.
 *
 * @param name  The column name, without its unit.
 * @return True for a name in k_counter_names.
 */
static bool counter_name(const char *name)
{
    for (size_t k = 0;
         k < sizeof(k_counter_names) / sizeof(k_counter_names[0]); ++k) {
        if (ci_equal(name, k_counter_names[k])) {
            return true;
        }
    }
    return false;
}

/**
 * @brief The time unit a header carries after its last underscore.
 *
 * "time_ms", "t_us" and "elapsed_s" name their unit this way.
 *
 * @param header    The raw header cell.
 * @param stem      Receives the header before the underscore, or NULL.
 * @param stem_size Size of @p stem, bytes.
 * @return "s", "ms", "us" or "ns"; NULL when the header ends in none.
 */
static const char *time_suffix(const char *header, char *stem, size_t stem_size)
{
    static const char *const units[] = { "s", "ms", "us", "ns" };
    while (isspace((unsigned char)*header)) {
        ++header;
    }
    const char *bar = strrchr(header, '_');
    if (bar == NULL || bar == header) {
        return NULL;
    }
    size_t len = strlen(bar + 1);
    while (len > 0u && isspace((unsigned char)bar[len])) {
        --len;
    }
    for (size_t k = 0; k < sizeof(units) / sizeof(units[0]); ++k) {
        if (strlen(units[k]) != len) {
            continue;
        }
        bool same = true;
        for (size_t i = 0; i < len; ++i) {
            if (tolower((unsigned char)bar[1u + i]) != units[k][i]) {
                same = false;
            }
        }
        if (!same) {
            continue;
        }
        if (stem != NULL && stem_size > 0u) {
            size_t n = (size_t)(bar - header);
            if (n >= stem_size) {
                n = stem_size - 1u;
            }
            memcpy(stem, header, n);
            stem[n] = '\0';
        }
        return units[k];
    }
    return NULL;
}

/**
 * @brief Whether a name is one of the time column names.
 *
 * @param name  The name.
 * @return True for a name in k_time_names.
 */
static bool time_name(const char *name)
{
    for (size_t k = 0; k < sizeof(k_time_names) / sizeof(k_time_names[0]); ++k) {
        if (ci_equal(name, k_time_names[k])) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Guess the unit of a time column.
 *
 * @param col       The time column.
 * @param out       Receives the unit.
 * @param out_size  Size of @p out, bytes.
 */
static void guess_time_unit(const log_column_t *col, char *out, size_t out_size)
{
    char u[LOG_UNIT_MAX];
    size_t n = 0;
    for (const char *p = col->unit; *p != '\0' && n + 1u < sizeof(u); ++p) {
        if (*p == '(' || *p == ')' || *p == '[' || *p == ']') {
            continue;
        }
        u[n++] = (char)tolower((unsigned char)*p);
    }
    u[n] = '\0';

    if (log_time_unit_scale(u) > 0.0) {
        copy_str(out, out_size, u);
        return;
    }
    const char *suffix = time_suffix(col->raw_header, NULL, 0u);
    if (suffix != NULL) {
        copy_str(out, out_size, suffix);
        return;
    }
    if (ci_contains(col->raw_header, "millis")) {
        copy_str(out, out_size, "ms");
        return;
    }
    if (ci_contains(col->raw_header, "micros")) {
        copy_str(out, out_size, "us");
        return;
    }

    /* Fall back on magnitude: a bench run is minutes long, so a span in the
     * millions is microseconds and one over a few thousand is milliseconds.
     *
     * Limitation: a run longer than 83 minutes whose time column is plain
     * seconds under a bare header is read as milliseconds and divided by a
     * thousand.  Magnitude alone cannot separate it from an 8-second log in
     * milliseconds.  A unit in the header always takes precedence over this
     * guess. */
    if (col->parsed < 2) {
        copy_str(out, out_size, "s");
        return;
    }
    double span = col->last - col->first;
    copy_str(out, out_size, (span > 5e6) ? "us" : (span > 5e3) ? "ms" : "s");
}

/**
 * @brief Sniffing the delimiter, which has to happen before anything can be
 *        split into fields.
 *
 * A source that cannot be rewound is a read error rather than a guess: every
 * pass below starts from the top.
 *
 * @param src  The source; rewound and read again.
 * @param opts The import options; a set delimiter is kept.
 * @param out  Receives the delimiter.
 * @return LOG_OK, or LOG_ERR_READ when the source cannot be rewound.
 */
static log_err_t sniff_delimiter(log_source_t *src, const log_csv_opts_t *opts,
                                 char *out)
{
    char delimiter = opts->delimiter;
    if (delimiter == '\0') {
        static char sniff_buf[2048];
        if (!src->rewind(src->ctx)) {
            return LOG_ERR_READ;
        }
        size_t got = 0;
        while (got < sizeof(sniff_buf)) {
            size_t n = src->read(src->ctx, sniff_buf + got,
                                 sizeof(sniff_buf) - got);
            if (n == 0u) {
                break;
            }
            got += n;
        }
        const char *s = sniff_buf;
        size_t slen = got;
        /* What follows the last line feed in the sample is a row cut off at
         * the end of the file, which the reader leaves out, or a line the
         * 2048-byte sample ends inside.  Neither is a whole line, so neither
         * votes.  A sample with no line feed is sniffed whole. */
        size_t keep = got;
        while (keep > 0u && sniff_buf[keep - 1u] != '\n') {
            --keep;
        }
        if (keep > 0u) {
            slen = keep;
        }
        if (slen >= 3u && (unsigned char)s[0] == 0xEFu &&
            (unsigned char)s[1] == 0xBBu && (unsigned char)s[2] == 0xBFu) {
            s += 3;
            slen -= 3u;
        }
        delimiter = log_csv_sniff(s, slen);
    }
    *out = delimiter;
    return LOG_OK;
}

/*
 * Does the source end inside a row?  Answered from its last bytes, for a
 * file past the row cap whose rows up to the end are not read: 1 when the
 * last byte that is not a blank is not a line feed, 0 when it is or when
 * the file holds only blanks, -1 when the source cannot seek, a read fails
 * or the last 4096 bytes of a longer file are all blanks.  -1 sends the
 * caller to reading on to the end.
 *
 * The reader's answer differs in one case: a quoted field left open with a
 * line feed in it as the last bytes, which the reader counts as a cut row
 * and this does not.
 */
#define TAIL_CHUNK 256u /**< bytes read in one step */
#define TAIL_LIMIT 4096u /**< bytes scanned back from the end at most */

/**
 * @brief Whether the source ends inside a row, read from its last bytes.
 *
 * @param src  The source.
 * @return 1 when the source ends inside a row, 0 when it does not, -1 when the
 * last bytes cannot be read.
 */
static int tail_cut(log_source_t *src)
{
    size_t end = 0;
    if (src->size == NULL || src->seek == NULL ||
        !src->size(src->ctx, &end)) {
        return -1;
    }
    char buf[TAIL_CHUNK];
    size_t scanned = 0;
    while (end > 0u) {
        if (scanned >= TAIL_LIMIT) {
            return -1;
        }
        size_t n = (end < TAIL_CHUNK) ? end : TAIL_CHUNK;
        if (!src->seek(src->ctx, end - n)) {
            return -1;
        }
        size_t got = 0;
        while (got < n) {
            size_t k = src->read(src->ctx, buf + got, n - got);
            if (k == 0u) {
                return -1;   /* short: an error, or a file that shrank */
            }
            got += k;
        }
        for (size_t i = n; i > 0u; --i) {
            if (!is_blank((unsigned char)buf[i - 1u])) {
                return buf[i - 1u] != '\n';
            }
        }
        end -= n;
        scanned += n;
    }
    return 0;
}

/**
 * @brief Pass one: how many columns there are, how many rows, and what the file
 *        looks like as evidence for a decimal convention.
 *
 * Two passes rather than one because the convention decides how a cell
 * parses, and it is not known until every cell has voted.  The alternative is
 * holding the file, and the file is the one thing that does not fit.
 *
 * @param src       The source.
 * @param delimiter  The field delimiter.
 * @param opts       The import options.
 * @param max_rows   Most rows to count.
 * @param out        Receives the geometry and the evidence.
 * @return LOG_OK, or the reason the source could not be analysed.
 */
static log_err_t scan_geometry(log_source_t *src, char delimiter,
                               const log_csv_opts_t *opts, int max_rows,
                               log_analysis_t *out)
{
    log_reader_t reader;

    /* Read before the rows, while the source is not in use: a seek in the
     * middle of the pass would move the reader. */
    int tail = tail_cut(src);

    if (!src->rewind(src->ctx)) {
        return LOG_ERR_READ;
    }
    log_reader_init(&reader, src);

    if (!next_row(&reader, delimiter, &s_work.row)) {
        out->cut_row = reader.cut;   /* a header cut off is no header */
        return LOG_ERR_NO_HEADER;
    }
    /* The caller's ceiling, held to the build's: 0 is the build's. */
    const int ceiling = (opts->max_columns > 0
                         && opts->max_columns < LOG_MAX_COLUMNS)
                            ? opts->max_columns : LOG_MAX_COLUMNS;
    if (s_work.row.total > ceiling) {
        return LOG_ERR_TOO_MANY_COLUMNS;
    }
    out->n_columns = s_work.row.total;
    out->max_fields = s_work.row.total;
    for (int c = 0; c < s_work.row.n; ++c) {
        const char *h = trim(s_work.row.fields[c]);
        copy_str(out->columns[c].raw_header, LOG_NAME_MAX, h);
    }

    log_votes_t votes;
    log_votes_reset(&votes);

    while (out->row_count < max_rows && next_row(&reader, delimiter, &s_work.row)) {
        if (!row_has_content(&s_work.row)) {
            continue;
        }
        if (s_work.row.total != out->n_columns) {
            out->ragged_rows++;
        }
        if (reader.overflow) {
            /* The row did not fit the field store, so everything after the
             * overflow is emitted as an empty cell.  Those look like
             * legitimately blank cells downstream; counted here so the screen
             * can say so instead of plotting invented samples. */
            out->long_rows++;
        }
        if (s_work.row.total > out->max_fields) {
            out->max_fields = s_work.row.total;
        }
        for (int c = 0; c < s_work.row.n && c < out->n_columns; ++c) {
            const char *cell = trim(s_work.row.fields[c]);
            if (cell[0] != '\0') {
                log_votes_add(&votes, cell);
            }
        }
        out->row_count++;
    }
    if (reader.failed) {
        return LOG_ERR_READ;
    }
    bool cut = false;
    if (out->row_count >= max_rows) {
        /* Past the cap the reader goes on to the first row with content,
         * which makes the file truncated.  The cut row is then taken from
         * the file's last bytes (tail_cut), and the rows after that first
         * one are not read: a 360MB file reads no more of its rows than a
         * 360kB one.  A source without that answer is read on to its end:
         * the rows past the cap are parsed into the static row buffer and
         * dropped, no statistics, no allocation, one sequential read of the
         * rest of the file. */
        bool at_end = true;
        while (next_row(&reader, delimiter, &s_work.row)) {
            if (row_has_content(&s_work.row)) {
                out->truncated = true;
                if (tail >= 0) {
                    cut = (tail == 1);
                    at_end = false;
                    break;
                }
            }
        }
        if (reader.failed) {
            return LOG_ERR_READ;
        }
        if (at_end) {
            cut = reader.cut;
        }
    } else {
        cut = reader.cut;
    }
    out->cut_row = cut;
    if (out->row_count == 0) {
        return LOG_ERR_NO_ROWS;
    }

    out->votes = votes;
    log_conv_t inferred = log_votes_result(&votes, opts->ambiguous_as,
                                           &out->convention_confident,
                                           &out->convention_conflict);
    out->convention_forced = (opts->convention != LOG_CONV_AUTO);
    out->convention = out->convention_forced ? opts->convention : inferred;
    return LOG_OK;
}

/**
 * @brief Pass two: what is in each column, now that the convention is settled.
 *
 * Bounded by the row count pass one arrived at, so a file that grew between
 * the two passes is read to the length that was measured rather than to a
 * different one.
 *
 * @param src       The source.
 * @param delimiter  The field delimiter.
 * @param out        The analysis from the first pass; receives the columns.
 * @return LOG_OK, or the reason the source could not be read.
 */
static log_err_t scan_columns(log_source_t *src, char delimiter,
                              log_analysis_t *out)
{
    log_reader_t reader;

    for (int c = 0; c < out->n_columns; ++c) {
        out->columns[c].min = 0.0;
        out->columns[c].max = 0.0;
        out->columns[c].monotonic = true;
    }

    if (!src->rewind(src->ctx)) {
        return LOG_ERR_READ;
    }
    log_reader_init(&reader, src);
    if (!next_row(&reader, delimiter, &s_work.row)) {
        return LOG_ERR_NO_HEADER;
    }

    for (int c = 0; c < out->n_columns; ++c) {
        log_unit_tally_reset(&s_work.tally[c]);
    }

    int seen = 0;
    while (seen < out->row_count && next_row(&reader, delimiter, &s_work.row)) {
        if (!row_has_content(&s_work.row)) {
            continue;
        }
        for (int c = 0; c < out->n_columns; ++c) {
            log_column_t *col = &out->columns[c];
            const char *cell = (c < s_work.row.n) ? trim(s_work.row.fields[c]) : "";
            if (seen < LOG_SAMPLES) {
                copy_str(col->sample[seen], LOG_SAMPLE_MAX, cell);
            }
            if (cell[0] == '\0') {
                continue;
            }
            col->non_empty++;

            log_value_t parts;
            const bool split = log_split_value(cell, &parts);
            if (split) {
                log_unit_tally_add(&s_work.tally[c], parts.unit);
            }

            double v;
            if (log_parse_with(cell, out->convention, &v, NULL, 0)) {
                if (split && parts.bound) {
                    col->bounds++;
                }
                if (col->parsed == 0) {
                    col->first = v;
                    col->min = v;
                    col->max = v;
                } else {
                    if (v < col->min) {
                        col->min = v;
                    }
                    if (v > col->max) {
                        col->max = v;
                    }
                    if (v < col->last) {
                        col->monotonic = false;
                    }
                }
                col->last = v;
                col->parsed++;
            }
        }
        ++seen;
    }
    if (reader.failed) {
        /* Column statistics over the rows that arrived describe a file that
         * is not the one on the card: the unit, the range and the monotonic
         * flag all come from a fraction of it, and nothing downstream can
         * tell them from the whole. */
        return LOG_ERR_READ;
    }

    for (int c = 0; c < out->n_columns; ++c) {
        log_column_t *col = &out->columns[c];

        char name[LOG_NAME_MAX];
        char header_unit[LOG_UNIT_MAX];
        log_unit_from_header(col->raw_header, name, sizeof(name), header_unit,
                             sizeof(header_unit));
        if (name[0] == '\0') {
            snprintf(name, sizeof(name), "column %d", c + 1);
        }
        copy_str(col->name, LOG_NAME_MAX, name);

        char value_unit[LOG_UNIT_MAX];
        bool mixed = false;
        log_unit_dominant(&s_work.tally[c], value_unit, sizeof(value_unit), &mixed);
        col->mixed_units = mixed;
        col->unit_from_values = (value_unit[0] != '\0');
        copy_str(col->unit, LOG_UNIT_MAX,
                 col->unit_from_values ? value_unit : header_unit);

        col->numeric = (col->non_empty > 0) &&
                       (col->parsed * 5 >= col->non_empty * 4);
        col->monotonic = col->monotonic && (col->parsed > 1);
    }
    return LOG_OK;
}

/**
 * @brief Which column is the time axis.
 *
 * Named first, then headed like one, then a first column that only ever
 * increases -- in that order, because a column called "time" is a statement
 * and a column that happens to rise is a guess.
 *
 * @param opts  The import options.
 * @param out   The analysis; receives the time column and unit.
 */
static void pick_time_column(const log_csv_opts_t *opts, log_analysis_t *out)
{

    if (opts->time_index != LOG_TIME_AUTO) {
        out->time_index = (opts->time_index < out->n_columns) ? opts->time_index
                                                              : -1;
    } else {
        for (int c = 0; c < out->n_columns && out->time_index < 0; ++c) {
            if (!out->columns[c].numeric) {
                continue;
            }
            char stem[LOG_NAME_MAX];
            if (time_name(out->columns[c].name) ||
                (time_suffix(out->columns[c].raw_header, stem, sizeof(stem)) !=
                     NULL &&
                 time_name(stem))) {
                out->time_index = c;
            }
        }
        for (int c = 0; c < out->n_columns && out->time_index < 0; ++c) {
            const char *h = out->columns[c].raw_header;
            if (out->columns[c].numeric &&
                (ci_contains(h, "time") || ci_contains(h, "zeit") ||
                 ci_contains(h, "elapsed") || ci_contains(h, "timestamp"))) {
                out->time_index = c;
            }
        }
        /* A first column that only ever increases is very likely a time
         * axis, unless its name says it counts rows or steps. */
        if (out->time_index < 0 && out->n_columns > 0 &&
            out->columns[0].numeric && out->columns[0].monotonic &&
            !counter_name(out->columns[0].name)) {
            out->time_index = 0;
        }
    }

    if (opts->time_unit != NULL) {
        copy_str(out->time_unit, LOG_UNIT_MAX, opts->time_unit);
    } else if (out->time_index >= 0) {
        guess_time_unit(&out->columns[out->time_index], out->time_unit,
                        LOG_UNIT_MAX);
    } else {
        copy_str(out->time_unit, LOG_UNIT_MAX, "s");
    }
}

log_err_t log_csv_analyse(log_source_t *src, const log_csv_opts_t *opts,
                          log_analysis_t *out)
{
    log_csv_opts_t defaults;
    if (opts == NULL) {
        log_csv_opts_default(&defaults);
        opts = &defaults;
    }
    if (src == NULL || out == NULL) {
        return LOG_ERR_ARG;
    }
    memset(out, 0, sizeof(*out));
    out->ambiguous_as = opts->ambiguous_as;
    out->time_index = -1;

    const int max_rows = (opts->max_rows > 0) ? opts->max_rows
                                              : LOG_DEFAULT_MAX_ROWS;

    char delimiter;
    log_err_t err = sniff_delimiter(src, opts, &delimiter);
    if (err != LOG_OK) {
        return err;
    }
    out->delimiter = delimiter;

    err = scan_geometry(src, delimiter, opts, max_rows, out);
    if (err != LOG_OK) {
        return err;
    }
    err = scan_columns(src, delimiter, out);
    if (err != LOG_OK) {
        return err;
    }
    pick_time_column(opts, out);
    return LOG_OK;
}

/* ---------------------------------------------------------------- build -- */

void log_data_free(log_data_t *data)
{
    if (data == NULL) {
        return;
    }
    if (data->time != NULL) {
        s_mem.release(data->time);
    }
    for (int i = 0; i < LOG_MAX_SERIES; ++i) {
        if (data->value[i] != NULL) {
            s_mem.release(data->value[i]);
        }
    }
    if (data->have != NULL) {
        s_mem.release(data->have);
    }
    memset(data, 0, sizeof(*data));
}

bool log_data_have(const log_data_t *d, int k, int i)
{
    if (d == NULL || k < 0 || k >= d->n_fields || i < 0 || i >= d->count
        || !isfinite(d->value[k][i])) {
        return false;
    }
    return d->have == NULL || ((d->have[i] >> k) & 1u) != 0u;
}

/**
 * @brief Compare two floats for qsort().
 *
 * @param a  Pointer to a float.
 * @param b  Pointer to a float.
 * @return negative, zero or positive as *a is less than, equal to or greater
 * than *b.
 */
static int cmp_float(const void *a, const void *b)
{
    float x = *(const float *)a;
    float y = *(const float *)b;
    return (x < y) ? -1 : (x > y) ? 1 : 0;
}

/**
 * @brief Which columns the plot gets: the ones asked for, or every numeric one
 *        that is not the time axis.
 *
 * A column that is not numeric is dropped rather than refused, because a file
 * with a text column beside its numbers is an ordinary file and not a broken
 * one.
 *
 * @param a          The analysis.
 * @param columns    Column indices asked for, or NULL for every numeric column.
 * @param n_columns  Number of entries in @p columns.
 * @param pick       Receives the chosen column indices.
 * @return Number of columns chosen, at most LOG_MAX_SERIES.
 */
static int pick_columns(const log_analysis_t *a, const int *columns,
                        int n_columns, int *pick)
{
    int n_pick = 0;

    if (columns != NULL) {
        for (int i = 0; i < n_columns && n_pick < LOG_MAX_SERIES; ++i) {
            int c = columns[i];
            if (c >= 0 && c < a->n_columns && c != a->time_index &&
                a->columns[c].numeric) {
                pick[n_pick++] = c;
            }
        }
    } else {
        for (int c = 0; c < a->n_columns && n_pick < LOG_MAX_SERIES; ++c) {
            if (c != a->time_index && a->columns[c].numeric) {
                pick[n_pick++] = c;
            }
        }
    }
    return n_pick;
}

/**
 * @brief What each series is called, what it is measured in, and what it is
 *        grouped with.
 *
 * The blackbox grouping when the names match, and otherwise by unit, which
 * keeps related channels together on a screen that has to draw them
 * somewhere.
 *
 * @param a     The analysis.
 * @param pick  The chosen column indices.
 * @param n_pick  Number of entries in @p pick.
 * @param vmin  Smallest value of each chosen column.
 * @param vmax  Largest value of each chosen column.
 * @param out   Receives the fields.
 */
static void name_fields(const log_analysis_t *a, const int *pick, int n_pick,
                        const double *vmin, const double *vmax,
                        log_data_t *out)
{
    for (int k = 0; k < n_pick; ++k) {
        int c = pick[k];
        log_field_t *f = &out->field[k];
        copy_str(f->name, LOG_NAME_MAX, a->columns[c].name);
        copy_str(f->unit, LOG_UNIT_MAX, a->columns[c].unit);
        f->column = c;
        f->min = (float)vmin[k];
        f->max = (float)vmax[k];
        f->constant = (vmin[k] == vmax[k]);
        f->mixed_units = a->columns[c].mixed_units;

        log_field_meta_t meta = log_field_meta(f->name);
        if (strcmp(meta.group, "Other") != 0) {
            copy_str(f->group, LOG_NAME_MAX, meta.group);
        } else if (f->unit[0] != '\0') {
            char unit[LOG_UNIT_MAX];
            copy_str(unit, sizeof(unit), f->unit);
            snprintf(f->group, LOG_NAME_MAX, "Unit %s", unit);
        } else {
            copy_str(f->group, LOG_NAME_MAX, "Data");
        }
    }
}

bool log_time_runs_back(const float *t, int count, size_t stride)
{
    if (t == NULL || stride < sizeof(float)) {
        return false;
    }
    const unsigned char *p = (const unsigned char *)t;
    float last = NAN;
    for (int k = 0; k < count; ++k) {
        float v;
        memcpy(&v, p + (size_t)k * stride, sizeof(v));
        if (!isfinite(v)) {
            continue;
        }
        if (isfinite(last) && v < last) {
            return true;
        }
        last = v;
    }
    return false;
}

/**
 * @brief A time axis that runs backwards means the wrong column was picked, so
 *        the samples are numbered instead and the axis loses its name -- a plot
 *        against sample number is honest, and one against a column that is not
 *        time is not.
 *
 * @param a      The analysis.
 * @param out    The data; its time axis is replaced when it runs backwards.
 * @param count  Number of samples in the time array.
 */
static void undo_a_backwards_time_axis(const log_analysis_t *a,
                                       log_data_t *out, int count)
{
    if (a->time_index < 0) {
        return;
    }
    if (!log_time_runs_back(out->time, count, sizeof(float))) {
        return;
    }
    for (int j = 0; j < count; ++j) {
        out->time[j] = (float)j;
    }
    out->time_name[0] = '\0';
    out->time_unit[0] = '\0';
}

/**
 * @brief The time axis and the series, read together.
 *
 * One pass: a row's time and its values are the same row, and reading them
 * separately would need the file twice or the rows held.
 *
 * @param src       The source.
 * @param a         The analysis.
 * @param pick      The chosen column indices.
 * @param n_pick    Number of entries in @p pick.
 * @param out       Receives the samples.
 * @param count_out Receives the number of samples read.
 * @return LOG_OK, or the reason the samples could not be read.
 */
static log_err_t read_series(log_source_t *src, const log_analysis_t *a,
                             const int *pick, int n_pick, log_data_t *out,
                             int *count_out)
{
    /*
     * The row count pass one arrived at, which is what the arrays are sized
     * to: a file that grew between the passes is read to the length that was
     * measured, not to a different one.
     */
    int count = a->row_count;
    out->count = count;
    out->n_fields = n_pick;
    out->convention = a->convention;
    out->delimiter = a->delimiter;

    out->time = (float *)s_mem.alloc(sizeof(float) * (size_t)count);
    if (out->time == NULL) {
        log_data_free(out);
        return LOG_ERR_MEMORY;
    }
    for (int i = 0; i < n_pick; ++i) {
        out->value[i] = (float *)s_mem.alloc(sizeof(float) * (size_t)count);
        if (out->value[i] == NULL) {
            log_data_free(out);
            return LOG_ERR_MEMORY;
        }
    }

    out->have = (uint8_t *)s_mem.alloc((size_t)count);
    if (out->have == NULL) {
        log_data_free(out);
        return LOG_ERR_MEMORY;
    }

    double time_scale = 1.0;
    if (a->time_index >= 0) {
        double s = log_time_unit_scale(a->time_unit);
        time_scale = (s > 0.0) ? s : 1.0;
        copy_str(out->time_name, LOG_NAME_MAX, a->columns[a->time_index].name);
        copy_str(out->time_unit, LOG_UNIT_MAX, a->time_unit);
    }

    double vmin[LOG_MAX_SERIES];
    double vmax[LOG_MAX_SERIES];
    bool any[LOG_MAX_SERIES];
    for (int i = 0; i < n_pick; ++i) {
        vmin[i] = 0.0;
        vmax[i] = 0.0;
        any[i] = false;
    }

    log_reader_t reader;
    if (!src->rewind(src->ctx)) {
        log_data_free(out);
        return LOG_ERR_READ;
    }
    log_reader_init(&reader, src);
    if (!next_row(&reader, a->delimiter, &s_work.row)) {
        log_data_free(out);
        return LOG_ERR_NO_HEADER;
    }

    double t0 = 0.0;
    bool have_t0 = false;
    double t_last = 0.0;
    int i = 0;

    while (i < count && next_row(&reader, a->delimiter, &s_work.row)) {
        if (!row_has_content(&s_work.row)) {
            continue;
        }

        out->have[i] = 0u;
        for (int k = 0; k < n_pick; ++k) {
            int c = pick[k];
            const char *cell = (c < s_work.row.n) ? trim(s_work.row.fields[c]) : "";
            double v;
            if (cell[0] != '\0' && log_parse_with(cell, a->convention, &v, NULL, 0)) {
                out->value[k][i] = (float)v;
                out->have[i] |= (uint8_t)(1u << k);
                if (!any[k]) {
                    vmin[k] = v;
                    vmax[k] = v;
                    any[k] = true;
                } else {
                    if (v < vmin[k]) {
                        vmin[k] = v;
                    }
                    if (v > vmax[k]) {
                        vmax[k] = v;
                    }
                }
            } else {
                /* Hold the previous value across a gap so one unreadable cell
                 * does not punch a hole in the trace; count it so the screen
                 * can say how many there were. */
                out->value[k][i] = (i > 0) ? out->value[k][i - 1] : NAN;
                if (cell[0] != '\0') {
                    out->unparsed_cells++;
                }
            }
        }

        if (a->time_index >= 0) {
            const char *cell = (a->time_index < s_work.row.n) ? trim(s_work.row.fields[a->time_index])
                                                       : "";
            double v;
            if (cell[0] != '\0' && log_parse_with(cell, a->convention, &v, NULL, 0)) {
                v *= time_scale;
            } else {
                v = t_last;
            }
            if (!have_t0) {
                t0 = v;
                have_t0 = true;
            }
            t_last = v;
            out->time[i] = (float)(v - t0);
        } else {
            out->time[i] = (float)i;
        }

        ++i;
    }
    if (reader.failed) {
        /* A read that failed part way leaves a short array that looks like a
         * complete short log.  Refuse it rather than plot it. */
        log_data_free(out);
        return LOG_ERR_READ;
    }
    if (i == 0) {
        /* Nothing was built.  Returning LOG_OK here hands the screen empty
         * arrays it then indexes at [count - 1]. */
        log_data_free(out);
        return LOG_ERR_NO_ROWS;
    }
    out->count = i;
    count = i;

    name_fields(a, pick, n_pick, vmin, vmax, out);
    undo_a_backwards_time_axis(a, out, count);

    /* The rows actually read, which is what the arrays hold: a file with
     * blank rows in it ends shorter than pass one measured. */
    *count_out = count;
    return LOG_OK;
}

/**
 * @brief What the samples add up to: how long, how fast, and the widest gap.
 *
 * The median interval rather than the mean, because one long gap in a log
 * that is otherwise steady should not move the rate the screen reports. When
 * there is no room to sort for a median, the mean is reported and the screen
 * says which it is showing.
 *
 * @param out    The data; receives the statistics.
 * @param count  Number of samples in the time array.
 */
static void series_stats(log_data_t *out, int count)
{

    if (count > 1) {
        out->duration_s = (double)out->time[count - 1] - (double)out->time[0];
        float *dts = (float *)s_mem.alloc(sizeof(float) * (size_t)(count - 1));
        double sum = 0.0;
        for (int k = 1; k < count; ++k) {
            double dt = (double)out->time[k] - (double)out->time[k - 1];
            if (dt > out->max_gap_s) {
                out->max_gap_s = dt;
            }
            sum += dt;
            if (dts != NULL) {
                dts[k - 1] = (float)dt;
            }
        }
        if (dts != NULL) {
            qsort(dts, (size_t)(count - 1), sizeof(float), cmp_float);
            out->median_dt_s = (double)dts[(count - 1) >> 1];
            s_mem.release(dts);
        } else {
            /* Without room to sort, the mean is reported, and the screen says
             * which statistic it shows. */
            out->median_dt_s = sum / (double)(count - 1);
        }
        out->rate_hz = (out->median_dt_s > 0.0) ? 1.0 / out->median_dt_s : 0.0;
    }
}

log_err_t log_csv_build(log_source_t *src, const log_analysis_t *a,
                        const int *columns, int n_columns, log_data_t *out)
{
    if (src == NULL || a == NULL || out == NULL) {
        return LOG_ERR_ARG;
    }
    memset(out, 0, sizeof(*out));

    int pick[LOG_MAX_SERIES];
    const int n_pick = pick_columns(a, columns, n_columns, pick);
    if (n_pick == 0) {
        return LOG_ERR_NO_NUMERIC;
    }

    int count = 0;
    const log_err_t err = read_series(src, a, pick, n_pick, out, &count);
    if (err != LOG_OK) {
        return err;
    }
    series_stats(out, count);
    return LOG_OK;
}

log_err_t log_csv_each_row(log_source_t *src, const log_analysis_t *a,
                           log_row_fn fn, void *ctx)
{
    if (src == NULL || a == NULL || fn == NULL) {
        return LOG_ERR_ARG;
    }
    if (!src->rewind(src->ctx)) {
        return LOG_ERR_READ;
    }
    log_reader_t reader;
    log_reader_init(&reader, src);
    if (!next_row(&reader, a->delimiter, &s_work.row)) {
        return LOG_ERR_NO_HEADER;
    }
    /* The rows log_csv_build() takes, in its order: blank ones skipped, no
     * more than pass one counted. */
    const char *cells[LOG_MAX_COLUMNS];
    int i = 0;
    while (i < a->row_count && next_row(&reader, a->delimiter, &s_work.row)) {
        if (!row_has_content(&s_work.row)) {
            continue;
        }
        for (int c = 0; c < s_work.row.n; ++c) {
            cells[c] = trim(s_work.row.fields[c]);
        }
        if (!fn(ctx, i, cells, s_work.row.n)) {
            break;
        }
        ++i;
    }
    return reader.failed ? LOG_ERR_READ : LOG_OK;
}
