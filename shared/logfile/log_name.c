/**
 * @file
 * @brief Run log names, and the order a bounded listing keeps them in.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_name.h"
#include "servo_name.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/** @brief Digits in a run number. */
#define RUN_DIGITS     3
/** @brief Suffix of a run log. */
#define RUN_SUFFIX     ".CSV"
/** @brief Suffix of a run's report. */
#define REPORT_SUFFIX  ".TXT"
/** @brief Length of a suffix, characters. */
#define SUFFIX_LEN     4

_Static_assert(sizeof(RUN_SUFFIX) - 1u == SUFFIX_LEN
                   && sizeof(REPORT_SUFFIX) == sizeof(RUN_SUFFIX),
               "a report's name is as long as its run's");

/**
 * @brief The writers' prefixes, in log_prefix_t order.
 */
static const char *const k_prefix[LOG_PREFIX_COUNT] = {
    [LOG_PREFIX_ATEST] = "ATEST",
    [LOG_PREFIX_LIMIT] = "LIMIT",
    [LOG_PREFIX_SERVO] = "SERVO",
    [LOG_PREFIX_MOTOR] = "MOTOR",
    [LOG_PREFIX_SUPPL] = "SUPPL",
    [LOG_PREFIX_RUDDR] = "RUDDR",
    [LOG_PREFIX_RSRV]  = "RSRV",
    [LOG_PREFIX_NTEST] = "NTEST",
    [LOG_PREFIX_LOADR] = "LOADR",
    [LOG_PREFIX_BENCH] = "BENCH",
    [LOG_PREFIX_ESC]   = "ESC",
};

/* The longest prefix fills the buffer exactly, and is an 8.3 base name: at
 * most 8 characters before the dot. */
_Static_assert(5 + RUN_DIGITS + SUFFIX_LEN == LOG_RUN_NAME_MAX - 1,
               "SUPPL999.CSV and ATEST999.CSV fill the buffer");
_Static_assert(LOG_PREFIX_WRITTEN == 9 && LOG_NAME_FORMS == 18,
               "nine prefixes written, eighteen names probed");
_Static_assert(5 + RUN_DIGITS <= 8, "an 8.3 base name");

/**
 * @brief Does @p name open with @p pat, case folded?  @p name holds at least @p
 *        pat_len characters; the caller checks its length first.
 *
 * Case folded, because the same rule has to hold for a card taken to a
 * computer and written back as bench042.csv.
 *
 * @param name     The file name.
 * @param pat      The prefix.
 * @param pat_len  Length of @p pat, characters.
 * @return true when the first @p pat_len characters match.
 */
static bool prefix_matches(const char *name, const char *pat, size_t pat_len)
{
    for (size_t i = 0u; i < pat_len; ++i) {
        if (tolower((unsigned char)name[i]) != tolower((unsigned char)pat[i])) {
            return false;
        }
    }
    return true;
}

int log_name_case_cmp(const char *a, const char *b)
{
    for (size_t i = 0u;; ++i) {
        const int ca = tolower((unsigned char)a[i]);
        const int cb = tolower((unsigned char)b[i]);
        if (ca != cb) {
            return (ca < cb) ? -1 : 1;
        }
        if (ca == '\0') {
            return 0;
        }
    }
}

void log_name_build(char *out, size_t out_size, log_prefix_t prefix,
                    int number, bool report)
{
    if (out == NULL || out_size == 0u) {
        return;
    }
    out[0] = '\0';
    if (out_size < (size_t)LOG_RUN_NAME_MAX) {
        return;
    }
    if ((unsigned)prefix >= (unsigned)LOG_PREFIX_COUNT) {
        return;
    }
    if (number < LOG_RUN_FIRST || number > LOG_RUN_LAST) {
        return;
    }
    snprintf(out, out_size, "%s%03d%s", k_prefix[prefix], number,
             report ? REPORT_SUFFIX : RUN_SUFFIX);
}

log_prefix_t log_name_armed_prefix(bool asked, bool asked_throttle,
                                   bool throttle_armed)
{
    const bool motor = asked ? asked_throttle : throttle_armed;
    return motor ? LOG_PREFIX_MOTOR : LOG_PREFIX_SERVO;
}

void log_run_name(char *out, size_t out_size, int number)
{
    log_name_build(out, out_size, LOG_PREFIX_BENCH, number, false);
}

void log_report_name(char *out, size_t out_size, int number)
{
    log_name_build(out, out_size, LOG_PREFIX_BENCH, number, true);
}

/**
 * @brief The number in @p name under @p suffix, any prefix, or -1; @p prefix,
 *        when not NULL, takes the prefix's index.
 *
 * A run's name has two shapes per prefix: PREFIXnnn and the suffix, or
 * PREFIXnnn, LOG_LABEL_SEP, a label of 1 or more bytes, and the suffix.
 * The label may hold any byte the card lists, full stops and further
 * separators included; the card's own rules keep it a name.
 *
 * @param name    The file name.
 * @param suffix  The suffix the name must end with.
 * @param prefix  Receives the index of the prefix, or NULL.
 * @return The run number, or -1 when the name is not one.
 */
static int numbered(const char *name, const char *suffix, int *prefix)
{
    if (name == NULL) {
        return -1;
    }
    /*
     * The length is taken first, which settles "nothing after the suffix"
     * and puts every read below inside the name.
     */
    const size_t len = strlen(name);
    for (int k = 0; k < (int)LOG_PREFIX_COUNT; ++k) {
        const size_t plen = strlen(k_prefix[k]);
        const size_t plain = plen + RUN_DIGITS + SUFFIX_LEN;
        if (len < plain || !prefix_matches(name, k_prefix[k], plen)) {
            continue;
        }
        const char *p = name + plen;
        int v = 0;
        for (int i = 0; i < RUN_DIGITS; ++i) {
            if (p[i] < '0' || p[i] > '9') {
                return -1;
            }
            v = (v * 10) + (p[i] - '0');
        }
        if (v < LOG_RUN_FIRST || v > LOG_RUN_LAST) {
            return -1;
        }
        /* Plain: the suffix follows the digits.  Labelled: the separator
         * follows them, and a byte at least stands before the suffix. */
        const bool labelled = len > plain + 1u
                              && p[RUN_DIGITS] == LOG_LABEL_SEP;
        if ((len != plain && !labelled)
            || log_name_case_cmp(name + len - SUFFIX_LEN, suffix) != 0) {
            return -1;
        }
        if (prefix != NULL) {
            *prefix = k;
        }
        return v;
    }
    return -1;
}

int log_run_number(const char *name)
{
    return numbered(name, RUN_SUFFIX, NULL);
}

int log_report_number(const char *name)
{
    return numbered(name, REPORT_SUFFIX, NULL);
}

int log_name_number(const char *name)
{
    const int n = log_run_number(name);
    return (n >= 0) ? n : log_report_number(name);
}

size_t log_name_head(const char *name)
{
    for (int k = 0; name != NULL && k < (int)LOG_PREFIX_COUNT; ++k) {
        const size_t pre = strlen(k_prefix[k]);
        if (prefix_matches(name, k_prefix[k], pre)) {
            const size_t digits = strspn(name + pre, "0123456789");
            return (digits >= RUN_DIGITS) ? pre + digits : 0u;
        }
    }
    return 0u;
}

/* Read a run log's or a report's name apart (log_name.h). */
int log_name_parse(const char *name, log_prefix_t *prefix, bool *report)
{
    int k = -1;
    bool txt = false;
    int n = numbered(name, RUN_SUFFIX, &k);
    if (n < 0) {
        n = numbered(name, REPORT_SUFFIX, &k);
        txt = true;
    }
    if (n < 0) {
        return -1;
    }
    if (prefix != NULL) {
        *prefix = (log_prefix_t)k;
    }
    if (report != NULL) {
        *report = txt;
    }
    return n;
}

void log_name_form(char *out, size_t out_size, int number, int form)
{
    if (out != NULL && out_size > 0u) {
        out[0] = '\0';
    }
    if (form < 0 || form >= LOG_NAME_FORMS) {
        return;
    }
    log_name_build(out, out_size, (log_prefix_t)(form / 2), number,
                   (form % 2) != 0);
}

int log_name_next(int highest)
{
    if (highest < LOG_RUN_FIRST) {
        return LOG_RUN_FIRST;
    }
    if (highest >= LOG_RUN_LAST) {
        return LOG_RUN_LAST + 1;    /* full */
    }
    return highest + 1;
}

void log_name_report_of(char *out, size_t out_size, const char *run_name)
{
    int k = -1;
    const int n = numbered(run_name, RUN_SUFFIX, &k);
    if (n < 0) {
        if (out != NULL && out_size > 0u) {
            out[0] = '\0';
        }
        return;
    }
    log_name_build(out, out_size, (log_prefix_t)k, n, true);
}

/**
 * @brief Bytes of @p name's prefix and number, PREFIXnnn as the name spells
 *        them, or 0 for a name that is neither a run log nor a report.
 *
 * @param name  The file name.
 * @return The bytes in front of the label's separator or the suffix.
 */
static size_t head_len(const char *name)
{
    log_prefix_t k = LOG_PREFIX_COUNT;
    if (log_name_parse(name, &k, NULL) < 0) {
        return 0u;
    }
    return strlen(k_prefix[k]) + RUN_DIGITS;
}

bool log_name_label(char *out, size_t out_size, const char *run_name,
                    const char *label)
{
    if (out == NULL || out_size == 0u) {
        return false;
    }
    out[0] = '\0';
    const size_t head = head_len(run_name);
    if (head == 0u) {
        return false;
    }
    if (label == NULL) {
        label = "";
    }
    /* Spaces at the label's ends are dropped: FatFs drops them at a name's
     * ends, and in the middle they are invisible on the button. */
    while (*label == ' ') {
        ++label;
    }
    size_t lab = strlen(label);
    while (lab > 0u && label[lab - 1u] == ' ') {
        --lab;
    }
    const size_t total = head + ((lab > 0u) ? 1u + lab : 0u) + SUFFIX_LEN;
    if (total > LOG_LABELLED_MAX || total >= out_size) {
        return false;
    }
    const char *suffix = run_name + strlen(run_name) - SUFFIX_LEN;
    memcpy(out, run_name, head);
    size_t at = head;
    if (lab > 0u) {
        out[at++] = LOG_LABEL_SEP;
        memcpy(out + at, label, lab);
        at += lab;
    }
    memcpy(out + at, suffix, SUFFIX_LEN);
    out[at + SUFFIX_LEN] = '\0';
    return true;
}

bool log_name_label_of(char *out, size_t out_size, const char *name)
{
    if (out == NULL || out_size == 0u) {
        return false;
    }
    out[0] = '\0';
    const size_t head = head_len(name);
    if (head == 0u) {
        return false;
    }
    const size_t len = strlen(name);
    if (len == head + SUFFIX_LEN) {
        return true;                    /* plain: no label */
    }
    const size_t lab = len - head - 1u - SUFFIX_LEN;
    if (lab >= out_size) {
        return false;
    }
    memcpy(out, name + head + 1u, lab);
    out[lab] = '\0';
    return true;
}

bool log_name_busy(const char *name, unsigned open_run, unsigned open_test,
                   unsigned open_txt)
{
    const int n = log_run_number(name);
    const int r = log_report_number(name);
    /*
     * A run log under @p open_txt is busy too.  Deleting a run deletes its
     * report (log_name_report_of()), and that report is the one still open:
     * with no file lock in FatFs, the unlink frees clusters the logger goes
     * on writing into.
     */
    return (n > 0 && ((open_run != 0u && (unsigned)n == open_run)
                      || (open_test != 0u && (unsigned)n == open_test)
                      || (open_txt != 0u && (unsigned)n == open_txt)))
        || (r > 0 && open_txt != 0u && (unsigned)r == open_txt);
}

int log_batch_number(const char *name)
{
    static const char k_head[] = "batch_";
    const size_t at = sizeof(k_head) - 1u;
    if (name == NULL || strlen(name) != at + RUN_DIGITS + SUFFIX_LEN
        || !prefix_matches(name, k_head, at)
        || log_name_case_cmp(name + at + RUN_DIGITS, RUN_SUFFIX) != 0) {
        return -1;
    }
    int v = 0;
    for (size_t i = at; i < at + RUN_DIGITS; ++i) {
        if (name[i] < '0' || name[i] > '9') {
            return -1;
        }
        v = (v * 10) + (name[i] - '0');
    }
    return v;
}

int log_name_rank(const char *a, const char *b)
{
    if (a == NULL) {
        a = "";
    }
    if (b == NULL) {
        b = "";
    }
    /* A report ranks by its number as its run does: LIMITnnn.TXT is a
     * limit run's only file, and the folder's series dates it. */
    const int ra = log_name_number(a);
    const int rb = log_name_number(b);
    if (ra >= 0 || rb >= 0) {
        if (ra < 0) {
            return 1;
        }
        if (rb < 0) {
            return -1;
        }
        if (ra != rb) {
            return rb - ra;     /* the higher number is the later run */
        }
        /* One number under two names only on a card edited on a computer:
         * by name, so the order does not hang on which arrived first. */
        return log_name_case_cmp(a, b);
    }
    const int ba = log_batch_number(a);
    const int bb = log_batch_number(b);
    if (ba != bb) {
        return bb - ba;         /* a batch, the later one, ahead of the rest */
    }
    /* A servo's folder counts each kind of run by itself: the kinds one
     * after the other, the later run of a kind first. */
    servo_kind_t ka = SERVO_KIND_COUNT;
    servo_kind_t kb = SERVO_KIND_COUNT;
    const int sa = servo_run_parse(a, &ka, NULL);
    const int sb = servo_run_parse(b, &kb, NULL);
    if (sa >= 0 && sb >= 0 && ka == kb && sa != sb) {
        return sb - sa;
    }
    if (sa >= 0 && sb >= 0 && ka != kb) {
        return (int)ka - (int)kb;
    }
    if ((sa >= 0) != (sb >= 0)) {
        return (sa >= 0) ? -1 : 1;
    }
    return log_name_case_cmp(a, b);
}
