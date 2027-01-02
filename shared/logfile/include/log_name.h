/**
 * @file
 * @brief Run log names on the card, and which entries a bounded list keeps.
 *
 * A run is written under the name of what started it and a number from 001
 * to 999, in one of two folders (card_tree.h):
 *
 *   BENCH/LOGS, the automatic logs (AUTO LOGS on SETUP > SD CARD):
 *     SERVOnnn.CSV  an ARMED run armed on the SERVO screen;
 *     MOTORnnn.CSV  an ARMED run armed on MOTOR & ESC, ESC STICK included;
 *     SUPPLnnn.CSV  a switch-on of the SUPPLY output while SAFE;
 *     RSRVnnn.CSV   an ARMED time of the servo node (SERVO NODE > LOG).
 *   USER/LOGS, the tests a user starts (USER LOGS on SETUP > SD CARD):
 *     ATESTnnn.CSV  the AUTOMATIC TEST, with its report ATESTnnn.TXT;
 *     LIMITnnn.TXT  a LIMIT RUN's report, alone;
 *     RSRVnnn.CSV   a log started with START LOG on SERVO NODE > LOG;
 *     NTESTnnn.CSV  SERVO NODE > TEST, with its report NTESTnnn.TXT.
 *
 * Which screen armed the bench is read off the roles the arm asked for
 * (log_name_armed_prefix()): MOTOR & ESC and ESC STICK ask for the
 * throttle, SERVO for the surfaces.  An arm with no roles recorded is a
 * MOTOR run while the throttle outputs are armed and a SERVO run otherwise.
 *
 * Firmware 0.21.0 and older wrote every run to the card's root as BENCHnnn,
 * ESCnnn and SERVOnnn (a servo test, with SERVOnnn.TXT, or a limit run's
 * SERVOnnn.TXT alone).  Those names stay readable: their numbers rank, a
 * deleted BENCHnnn.CSV or SERVOnnn.CSV takes its report, and a folder that
 * holds them numbers above them.  SERVOnnn.CSV therefore means a servo test
 * in the root and an ARMED run armed on SERVO in BENCH/LOGS.
 *
 * A run's name may carry a label behind its number: MOTOR042_kv1200.CSV.
 * The label follows one LOG_LABEL_SEP and holds 1 or more bytes, full stops
 * and further separators included; RENAME LOG on MOTOR & ESC writes it
 * (log_name_label()), and FILES or a computer may.  A labelled name is the
 * same run as its plain name: the same writer, number, kind and rank.
 * "MOTOR042kv.CSV", "MOTOR042_.CSV" and "MOTOR0420_x.CSV" are not runs.
 *
 * Every name the logger writes is a FAT (File Allocation Table) 8.3 name:
 * at most 8 characters, a dot and 3.  A labelled name is a long name of at
 * most LOG_LABELLED_MAX bytes.  The numbers are one series per folder, across
 * every prefix, so a number names one run in a folder whichever writer made
 * it.  The panel takes one above the highest number the folder already
 * holds under any prefix, so a higher number is a later run without
 * exception -- a gap left by a deleted file is not filled, because a run
 * written into one would be the newest run wearing the oldest number and
 * would rank last in a full list.  A folder holding a number 999 under any
 * prefix takes no further run.
 *
 * Nothing else about an entry's age is reliable on this bench.  The board
 * carries no clock that survives a power cycle: until NTP sets it on the
 * home network (wall_clock.h), a file the panel writes is dated 1980 in the
 * FAT directory -- the year the filesystem clamps an unset clock to -- and
 * directory order is creation order only until a file is deleted and its
 * slot filled again.  The number in the name is the only age every file
 * has.
 *
 * Both ends of that rule are here: the logger builds a name with
 * log_name_build(), the viewer reads the number back with log_run_number(),
 * and log_name_rank() orders a listing when a folder holds more entries than
 * the screen has room for.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The first and the last run number the panel writes.
 */
#define LOG_RUN_FIRST 1
#define LOG_RUN_LAST  999 /**< the highest run number */

/**
 * @brief Room for the longest name, "SUPPL999.CSV" or "ATEST999.CSV", and its
 *        terminator.
 */
#define LOG_RUN_NAME_MAX 13

/**
 * @brief What stands between a run's number and its label:
 *        MOTOR042_kv1200.CSV.
 */
#define LOG_LABEL_SEP '_'

/**
 * @brief Bytes of a labelled name at most: FM_NAME_MAX of fm_name.h, the
 *        longest name FILES lets a person give.
 */
#define LOG_LABELLED_MAX 59u

/**
 * @brief Room for a labelled name and its terminator.
 */
#define LOG_LABELLED_SIZE (LOG_LABELLED_MAX + 1u)

/**
 * @brief Bytes of a label behind a 5-letter prefix at most: 59 - 9
 *        ("MOTOR042_") - 4 (".CSV") = 46.
 */
#define LOG_LABEL_MAX (LOG_LABELLED_MAX - 9u - 4u)

/**
 * @brief Which writer a run's name says made it.
 *
 * The first LOG_PREFIX_WRITTEN are the names this firmware writes; BENCH and
 * ESC are read and never written.
 */
typedef enum {
    LOG_PREFIX_ATEST = 0,   /**< "ATEST": the AUTOMATIC TEST               */
    LOG_PREFIX_LIMIT,       /**< "LIMIT": a LIMIT RUN's report             */
    LOG_PREFIX_SERVO,       /**< "SERVO": ARMED on SERVO; in the root, a
                                 servo test of firmware 0.21.0 and older     */
    LOG_PREFIX_MOTOR,       /**< "MOTOR": ARMED on MOTOR & ESC or ESC STICK */
    LOG_PREFIX_SUPPL,       /**< "SUPPL": the SUPPLY output on while SAFE  */
    LOG_PREFIX_RUDDR,       /**< "RUDDR": RUDDER's AUTO end points        */
    LOG_PREFIX_RSRV,        /**< "RSRV": the servo node's 9 channels      */
    LOG_PREFIX_NTEST,       /**< "NTEST": SERVO NODE > TEST, up to 9 servos */
    LOG_PREFIX_LOADR,       /**< "LOADR": a LOAD RUN's curve             */
    LOG_PREFIX_BENCH,       /**< "BENCH": firmware 0.21.0 and older          */
    LOG_PREFIX_ESC,         /**< "ESC": firmware 0.21.0 and older            */
    LOG_PREFIX_COUNT
} log_prefix_t;

/**
 * @brief How many prefixes this firmware writes: ATEST to LOADR.
 */
#define LOG_PREFIX_WRITTEN ((int)LOG_PREFIX_BENCH)

/**
 * @brief Every name a number written now can be carried by: each written prefix
 *        with ".CSV" and with ".TXT", 18 names.
 *
 * A number is taken while any of them is in the folder; the numbering walk
 * reads all 10 prefixes.
 */
#define LOG_NAME_FORMS (LOG_PREFIX_WRITTEN * 2)

/**
 * @brief Write the name of run @p number by writer @p prefix: "ATEST001.CSV",
 *        or with @p report its report "ATEST001.TXT".
 *
 * A number outside LOG_RUN_FIRST to LOG_RUN_LAST, a prefix outside the
 * table, or an @p out_size under LOG_RUN_NAME_MAX, writes an empty string
 * rather than a name that would name a different file.
 *
 * @param out       Receives the name.
 * @param out_size  Size of @p out, bytes.
 * @param prefix    The writer.
 * @param number    The run number.
 * @param report    true for the ".TXT" report, false for the ".CSV" log.
 */
void log_name_build(char *out, size_t out_size, log_prefix_t prefix,
                    int number, bool report);

/**
 * @brief The writer of an ARMED run's log, by the screen that armed the bench.
 *
 * @p asked: the arm recorded the roles it asked for (arming_roles() is not
 * 0).  @p asked_throttle: those roles hold the throttle, as MOTOR & ESC and
 * ESC STICK ask for; SERVO asks for the surfaces alone.  An arm that asked
 * is LOG_PREFIX_MOTOR or LOG_PREFIX_SERVO by @p asked_throttle, whatever an
 * IOmcu older than protocol 4.18 armed beside them.  An arm with nothing
 * recorded is LOG_PREFIX_MOTOR while @p throttle_armed and LOG_PREFIX_SERVO
 * otherwise.  A supply run is LOG_PREFIX_SUPPL.
 *
 * @param asked           The arm recorded the roles it asked for.
 * @param asked_throttle  Those roles hold the throttle.
 * @param throttle_armed  The throttle outputs are armed.
 * @return The writer prefix.
 */
log_prefix_t log_name_armed_prefix(bool asked, bool asked_throttle,
                                   bool throttle_armed);

/**
 * @brief log_name_build() for LOG_PREFIX_BENCH: "BENCH001.CSV" to
 *        "BENCH999.CSV", the name firmware 0.21.0 and older gave a run in the
 *        root.
 *
 * @param out       Receives the name.
 * @param out_size  Size of @p out, bytes.
 * @param number    The run number.
 */
void log_run_name(char *out, size_t out_size, int number);

/**
 * @brief The run number in @p name, or -1 when the name is not a run log under
 *        any of the 10 prefixes.
 *
 * Case is ignored, so a card taken to a computer and written back in lower
 * case still lists in run order.  The name has to be one of the prefixes,
 * exactly three digits in range, an optional label (LOG_LABEL_SEP and 1 or
 * more bytes), and the suffix, with nothing after it: "BENCH12.CSV",
 * "BENCH000.CSV", "SERVO001.CSV.BAK", "ESCAPE01.CSV" and "BENCH0123.CSV"
 * are not run logs, "MOTOR042_kv1200.CSV" is run 42.
 *
 * @param name  The file name.
 * @return The run number, or -1.
 */
int log_run_number(const char *name);

/**
 * @brief A run's report beside its log: "ATEST001.TXT", and "SERVO001.TXT" or
 *        "BENCH001.TXT" in the root of a card written by firmware 0.21.0 or
 *        older. log_report_number() reads any prefix, with the same rules for
 *        the number and the case as log_run_number(); log_report_name() is
 *        log_name_build() for LOG_PREFIX_BENCH with the report suffix.
 *
 * A number belongs to a run while either file carries it: the logger takes one
 * above both, so a report whose CSV was deleted is never overwritten by the
 * next run's.
 *
 * @param out       Receives the name.
 * @param out_size  Size of @p out, bytes.
 * @param number    The run number.
 */
void log_report_name(char *out, size_t out_size, int number);

/**
 * @brief Run number of a report name.
 *
 * @param name  The file name.
 * @return The run number, or -1 when the name is not a report.
 */
int log_report_number(const char *name);

/**
 * @brief The number @p name takes from its folder's series: a run log's or a
 *        report's, under any of the 10 prefixes, or -1 for a name that takes
 *        none.
 *
 * What the numbering walk reads.
 *
 * @param name  The file name.
 * @return The number, or -1.
 */
int log_name_number(const char *name);

/**
 * @brief The characters of @p name that name its run: one of the logger's
 *        prefixes, case folded, and the number after it of three digits or
 *        more, whatever follows: 8 for `MOTOR042_kv1200.CSV` and for
 *        `MOTOR042-kv1200.CSV`, which is no name of the logger's.
 * @param name a file's name, or NULL
 * @return their count; 0 for a name that opens with none
 */
size_t log_name_head(const char *name);

/**
 * @brief The writer, the kind and the number of a run log's or a report's
 *        name: "LIMIT004.TXT" is LOG_PREFIX_LIMIT, a report, 4.
 *
 * The same rules for the number and the case as log_run_number().
 *
 * @param name    The name to read.
 * @param prefix  Takes the writer's prefix; may be NULL.
 * @param report  Takes true for a ".TXT" report, false for a ".CSV" log; may
 *                be NULL.
 * @return The number, LOG_RUN_FIRST to LOG_RUN_LAST, or -1 for a name that is
 *         neither; then @p prefix and @p report are left as they were.
 */
int log_name_parse(const char *name, log_prefix_t *prefix, bool *report);

/**
 * @brief Write the @p form'th of the LOG_NAME_FORMS names number @p number can
 *        be carried by, 0 to LOG_NAME_FORMS - 1: form / 2 is the written prefix
 *        and form % 2 the report.
 *
 * An empty string for a form or a number outside them.  The logger probes each
 * before it takes a number.
 *
 * @param out       Receives the name.
 * @param out_size  Size of @p out, bytes.
 * @param number    The run number.
 * @param form      Index of the name, 0 to LOG_NAME_FORMS - 1.
 */
void log_name_form(char *out, size_t out_size, int number, int form);

/**
 * @brief The first number a run may take on a card whose highest number, by
 *        log_name_number(), is @p highest (below LOG_RUN_FIRST for a card that
 *        holds none): one above it.
 *
 * Above LOG_RUN_LAST when the card holds 999: the card is full, and a lower
 * free number is not taken.
 *
 * @param highest  The highest number the card holds.
 * @return The first number a run may take.
 */
int log_name_next(int highest);

/**
 * @brief Write the report that goes with run log @p run_name: the same prefix
 *        and number, ".TXT", in upper case.
 *
 * An empty string when @p run_name is not a run log.  Deleting a run deletes
 * this file with it.  A label is not carried over: ATEST042_x.CSV goes with
 * ATEST042.TXT, as ATEST042.CSV does.
 *
 * @param out       Receives the name.
 * @param out_size  Size of @p out, bytes.
 * @param run_name  The run log's file name.
 */
void log_name_report_of(char *out, size_t out_size, const char *run_name);

/**
 * @brief Write run log or report @p run_name with label @p label:
 *        "MOTOR042.CSV" and "kv1200" give "MOTOR042_kv1200.CSV".
 *
 * A label @p run_name carries already is replaced.  Spaces at the label's
 * ends are dropped, and an empty label (or NULL) gives the plain name.  The
 * prefix, the number and the suffix keep @p run_name's spelling.  The label's
 * characters are not checked here: a rename checks the whole name with
 * fm_name_check().
 *
 * @param out       Receives the name; an empty string when refused.
 * @param out_size  Size of @p out, bytes.
 * @param run_name  A run log's or a report's name, plain or labelled.
 * @param label     The label; may be NULL.
 * @return false for a @p run_name that is neither, a result over
 *         LOG_LABELLED_MAX bytes (a label over LOG_LABEL_MAX behind a
 *         5-letter prefix), or an @p out without room.
 */
bool log_name_label(char *out, size_t out_size, const char *run_name,
                    const char *label);

/**
 * @brief Write the label of run log or report @p name: "kv1200" of
 *        "MOTOR042_kv1200.CSV", "" of "MOTOR042.CSV".
 *
 * @param out       Receives the label; an empty string when refused.
 * @param out_size  Size of @p out, bytes.
 * @param name      The name.
 * @return false for a name that is neither a run log nor a report, or an
 *         @p out without room.
 */
bool log_name_label_of(char *out, size_t out_size, const char *name);

/**
 * @brief Whether @p name is a file the logger is still writing, or one whose
 *        deletion would remove such a file: a run log whose number is @p
 *        open_run (the armed or supply run), @p open_test (an AUTOMATIC TEST's
 *        CSV) or @p open_txt (a test's or a limit run's report, which a deleted
 *        run takes with it), or a report whose number is @p open_txt.  0 is no
 *        file open.
 *
 * The numbers are one series in a folder, so the prefix does not enter into it;
 * the caller passes 0 for a file open in another folder (log_marks_busy() in
 * log_take.h).
 *
 * @param name       The file name.
 * @param open_run   Number of the open armed or supply run, or 0.
 * @param open_test  Number of the open AUTOMATIC TEST CSV, or 0.
 * @param open_txt   Number of the open report, or 0.
 * @return true when the file is busy.
 */
bool log_name_busy(const char *name, unsigned open_run, unsigned open_test,
                   unsigned open_txt);

/**
 * @brief Compare two names with case folded: negative when @p a sorts first, as
 *        the browse list orders what it draws.
 *
 * A card written on a computer holds "bench042.csv" and one written here holds
 * "BENCH042.CSV", and the two are one file.
 *
 * @param a  The first name.
 * @param b  The second name.
 * @return Negative, zero or positive as @p a sorts before, with or after @p b.
 */
int log_name_case_cmp(const char *a, const char *b);

/**
 * @brief The number of a plane's batch, by its file's name, "batch_007.csv".
 * @param name The name; NULL gives -1.
 * @return 0 to 999, or -1 for another name.
 */
int log_batch_number(const char *name);

/**
 * @brief Order two listed names by which one a full list keeps.
 *
 * Negative when @p a is kept ahead of @p b, positive when @p b is.  Runs
 * come first, by number, the newest first, whichever writer made them:
 * MOTOR043.CSV ranks ahead of SERVO042.CSV.  A report ranks by its number as
 * a run does (log_name_number()), so LIMIT044.TXT, a limit run's only file,
 * ranks ahead of MOTOR043.CSV.  An operator opening a log is almost always
 * after a recent one, and a run is the only entry whose age is known.
 * A plane's batches (log_batch_number()) follow the runs, the latest first.
 * The runs of a servo's folder (servo_run_parse()) follow them, one kind after
 * the other in servo_kind_t order, as each kind counts by itself, and the
 * later run of a kind first.  Everything else follows by name, case folded.
 *
 * The order is strict: zero only for one name, compared with case folded
 * (log_name_case_cmp()).  Two names with one number, a run and its report
 * or, on a card edited on a computer, two runs under different prefixes,
 * follow by name: ATEST042.CSV, then ATEST042.TXT, then MOTOR042.CSV.
 * Paging needs that (log_select.h): a name that ranked equal to a page's
 * edge would be on neither side of it.
 *
 * A card holding as many runs as a page has room for therefore leaves no
 * room on the first page for a file the bench did not write; the browse
 * panel says how many entries the card holds.
 *
 * @param a  A name; NULL ranks as "".
 * @param b  A name; NULL ranks as "".
 * @return Negative when @p a ranks ahead, positive when @p b does, 0 for one
 *         name.
 */
int log_name_rank(const char *a, const char *b);

#ifdef __cplusplus
}
#endif
