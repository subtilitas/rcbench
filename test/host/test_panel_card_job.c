/**
 * @file
 * @brief A programmer's request to the card
 *         (firmware/panel/main/panel_card_job.c, the panel's own code): the
 *         hand-over between the two tasks, and the card functions of its
 *         files, and the two ESC programmers' requests over them
 *         (panel_esc_card.c).  The card is a folder of the test's own: the
 *         linker's --wrap turns "/sdcard" into it.
 *
 * Cases:
 * - a_request_goes_out_once_and_its_answer_is_read_once
 * - a_request_for_a_volume_that_is_gone_finds_no_card
 * - the_files_go_through_the_jobs_folder
 * - a_create_names_what_the_card_refused
 * - a_write_that_fails_leaves_no_file
 * - a_replace_leaves_one_of_the_two_whole
 * - two_jobs_do_not_share_a_volume_or_a_folder
 * - a_remove_names_what_the_card_refused
 * - the_esc_wires_requests_run_on_the_card_they_were_made_for
 * - the_esc_wires_record_names_how_it_ended
 * - the_yge_programmers_requests_run_in_its_own_folder
 *
 * SPDX-License-Identifier: MIT
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "greatest.h"

#include "panel_card_job.h"
#include "panel_esc_card.h"
#include "panel_log.h"
#include "storage.h"

#define ROOT "card_job_test_sd"

static unsigned g_mount = 3u;   /* the card in the slot */
static int      g_holds;        /* volumes held now */
static ssize_t  g_write = -1;   /* what write() takes, -1 all */
static int      g_err;          /* the errno of the next open or write */
static bool     g_rename_fails;
static int      g_unlink_err;   /* the errno of an unlink(); 0 none */

/* "/sdcard..." as the test's folder. */
static const char *here(const char *path)
{
    static char out[2][256];
    static unsigned k;
    k ^= 1u;
    CHECK(strncmp(path, STORAGE_MOUNT_POINT, 7u) == 0);
    (void)snprintf(out[k], sizeof out[k], ROOT "%s", path + 7);
    return out[k];
}

/* The names are the linker's (ld, --wrap=symbol), and it needs them external.
 * NOLINTBEGIN(bugprone-reserved-identifier,misc-use-internal-linkage) */
int __real_stat(const char *path, struct stat *st);
int __wrap_stat(const char *path, struct stat *st);
int __wrap_stat(const char *path, struct stat *st)
{
    return __real_stat(here(path), st);
}
int __real_open(const char *path, int flags, ...);
int __wrap_open(const char *path, int flags, ...);
int __wrap_open(const char *path, int flags, ...)
{
    if (g_err != 0 && g_write < 0) {
        errno = g_err;
        return -1;
    }
    return __real_open(here(path), flags, 0664);
}
ssize_t __real_write(int fd, const void *p, size_t n);
ssize_t __wrap_write(int fd, const void *p, size_t n);
ssize_t __wrap_write(int fd, const void *p, size_t n)
{
    if (g_write < 0) {
        return __real_write(fd, p, n);
    }
    if (g_err != 0) {
        errno = g_err;
        return -1;
    }
    return g_write == 0 ? 0 : __real_write(fd, p, (size_t)g_write);
}
FILE *__real_fopen(const char *path, const char *mode);
FILE *__wrap_fopen(const char *path, const char *mode);
FILE *__wrap_fopen(const char *path, const char *mode)
{
    return __real_fopen(here(path), mode);
}
int __real_remove(const char *path);
int __wrap_remove(const char *path);
int __wrap_remove(const char *path) { return __real_remove(here(path)); }
int __real_unlink(const char *path);
int __wrap_unlink(const char *path);
int __wrap_unlink(const char *path)
{
    if (g_unlink_err != 0) {
        errno = g_unlink_err;
        return -1;
    }
    return __real_unlink(here(path));
}
int __real_rename(const char *from, const char *to);
int __wrap_rename(const char *from, const char *to);
int __wrap_rename(const char *from, const char *to)
{
    return g_rename_fails ? -1 : __real_rename(here(from), here(to));
}
/* NOLINTEND(bugprone-reserved-identifier,misc-use-internal-linkage) */

bool storage_hold_mount(unsigned mount)
{
    if (mount != g_mount) {
        return false;
    }
    ++g_holds;
    return true;
}
void storage_release(void) { --g_holds; }

esp_err_t storage_stat(const char *path, storage_stat_t *out)
{
    struct stat st;
    if (__real_stat(here(path), &st) != 0) {
        return 1;
    }
    memset(out, 0, sizeof *out);
    out->is_dir = S_ISDIR(st.st_mode);
    out->size = (uint64_t)st.st_size;
    return 0;
}

int storage_walk(const char *dir, const char *suffixes, storage_visit_fn visit,
                 void *ctx, storage_tick_fn tick)
{
    char path[256];
    int n = 0;
    (void)tick;
    CHECK_STR_EQ(suffixes, ".txt");
    (void)snprintf(path, sizeof path, ROOT "/%s", dir);
    DIR *d = opendir(path);
    CHECK(d != NULL);
    for (const struct dirent *e = readdir(d); e != NULL; e = readdir(d)) {
        if (e->d_name[0] != '.') {
            storage_entry_t it;
            memset(&it, 0, sizeof it);
            (void)snprintf(it.name, sizeof it.name, "%.63s", e->d_name);
            visit(&it, ctx);
            ++n;
        }
    }
    (void)closedir(d);
    return n;
}

static card_dir_t g_made = CARD_DIR_OK;     /* what making a folder comes to */
card_dir_t panel_card_make_dir(void *ctx, const char *level)
{
    char path[256];
    (void)ctx;
    if (g_made != CARD_DIR_OK) {
        return g_made;
    }
    (void)snprintf(path, sizeof path, ROOT "/%s", level);
    (void)mkdir(path, 0775);
    return CARD_DIR_OK;
}

/* ------------------------------------------------------------- the driver */

static card_job_t s_kst = { .dir = CARD_KST_CONF };
static card_job_t s_hitec = { .dir = CARD_HITEC_CONF };
static const servo_store_io_t k_kst = { .stem = "KST", CARD_JOB_IO(s_kst) };
static const servo_store_io_t k_hitec = { .stem = "HITEC",
                                          CARD_JOB_IO(s_hitec) };

/* An empty card and two idle jobs. */
static void card(void)
{
    static const char *const k_files[] = {
        "BENCH/KST/CONF/A.TXT", "BENCH/KST/CONF/KST.TXT",
        "BENCH/KST/CONF/KST.NEW", "BENCH/HITEC/CONF/A.TXT",
        "BENCH/ESCW/CONF/ESCW001.TXT", "BENCH/ESCW/CONF/ESCW.TXT",
        "BENCH/ESCW/CONF/ESCW.NEW", "BENCH/YGE/CONF/YGE001.TXT",
        "BENCH/KST/CONF", "BENCH/HITEC/CONF", "BENCH/ESCW/CONF",
        "BENCH/YGE/CONF", "BENCH/KST", "BENCH/HITEC", "BENCH/ESCW",
        "BENCH/YGE", "BENCH",
    };
    for (unsigned i = 0u; i < sizeof k_files / sizeof k_files[0]; ++i) {
        char path[256];
        (void)snprintf(path, sizeof path, ROOT "/%s", k_files[i]);
        (void)__real_remove(path);
    }
    (void)mkdir(ROOT, 0775);
    s_kst = (card_job_t){ .dir = CARD_KST_CONF };
    s_hitec = (card_job_t){ .dir = CARD_HITEC_CONF };
    g_mount = 3u;
    g_holds = 0;
    g_write = -1;
    g_err = 0;
    g_rename_fails = false;
    g_unlink_err = 0;
    g_made = CARD_DIR_OK;
}

static void begin(card_job_t *job)
{
    card_job_send(job, 3u);
    CHECK(card_job_begin(job));
}

static servo_store_io_result_t save(const char *text)
{
    return k_kst.create(k_kst.ctx, "A.TXT", text, strlen(text));
}

/* The text of a file of the KST folder, "-" for none. */
static const char *text_of(const char *name)
{
    static char buf[32];
    char path[96];
    size_t n = 0u;
    card_job_path(&s_kst, name, path, sizeof path);
    return card_job_read_text(path, buf, sizeof buf, &n) ? buf : "-";
}

static unsigned g_seen;
static void visit(const char *name, bool is_dir, void *ctx)
{
    unsigned *seen = ctx;
    CHECK(!is_dir);
    CHECK_STR_EQ(name, "A.TXT");
    ++*seen;
}

/* ------------------------------------------------------------------ cases */

TEST_CASE(a_request_goes_out_once_and_its_answer_is_read_once)
{
    card();
    CHECK(card_job_idle(&s_kst));
    CHECK(!card_job_busy(&s_kst));
    CHECK(!card_job_answered(&s_kst));
    CHECK(!card_job_begin(&s_kst));         /* none waits */
    for (unsigned i = 0u; i < 3u; ++i) {
        card_job_send(&s_kst, 3u);
        CHECK(!card_job_idle(&s_kst));
        CHECK(card_job_busy(&s_kst));
        CHECK(!card_job_answered(&s_kst));
        CHECK(card_job_begin(&s_kst));
        CHECK_EQ(g_holds, 1);
        CHECK(!card_job_answered(&s_kst));  /* the answer is being written */
        card_job_end(&s_kst);
        CHECK_EQ(g_holds, 0);
        CHECK(!card_job_busy(&s_kst));
        CHECK(!card_job_begin(&s_kst));
        CHECK(!card_job_idle(&s_kst));      /* the answer is not read yet */
        CHECK(card_job_answered(&s_kst));
        CHECK(!card_job_answered(&s_kst));
        CHECK(card_job_idle(&s_kst));
    }
}

TEST_CASE(a_request_for_a_volume_that_is_gone_finds_no_card)
{
    card();
    card_job_send(&s_kst, 3u);
    g_mount = 4u;                           /* another card in the slot */
    CHECK(card_job_begin(&s_kst));
    CHECK(!k_kst.mounted(k_kst.ctx));
    CHECK(!card_job_replace(&s_kst, "KST.NEW", "KST.TXT", "x", 1u));
    CHECK_STR_EQ(text_of("KST.NEW"), "-");
    card_job_end(&s_kst);
    CHECK_EQ(g_holds, 0);                   /* nothing held, nothing let go */
    CHECK(card_job_answered(&s_kst));
    /* The hold of one request is not the next one's. */
    begin(&s_kst);
    CHECK(!k_kst.mounted(k_kst.ctx));
    card_job_end(&s_kst);
    CHECK(card_job_answered(&s_kst));
    g_mount = 3u;
    begin(&s_kst);
    CHECK(k_kst.mounted(k_kst.ctx));
    card_job_end(&s_kst);
    CHECK(!k_kst.mounted(k_kst.ctx));
}

TEST_CASE(the_files_go_through_the_jobs_folder)
{
    char buf[8];
    card();
    begin(&s_kst);
    /* No folder: no entry, and that is no failure. */
    g_seen = 0u;
    CHECK(k_kst.walk(k_kst.ctx, visit, &g_seen));
    CHECK_EQ(g_seen, 0u);
    CHECK_EQ(k_kst.size(k_kst.ctx, "A.TXT"), -1);
    CHECK_EQ(k_kst.read(k_kst.ctx, "A.TXT", buf, sizeof buf), -1);
    CHECK_EQ(save("hello"), SERVO_STORE_IO_OK);
    CHECK_EQ(save("again"), SERVO_STORE_IO_EXISTS);
    CHECK(k_kst.walk(k_kst.ctx, visit, &g_seen));
    CHECK_EQ(g_seen, 1u);
    CHECK_EQ(k_kst.size(k_kst.ctx, "A.TXT"), 5);
    CHECK_EQ(k_kst.size(k_kst.ctx, ""), -1);    /* the folder is no file */
    CHECK_EQ(k_kst.read(k_kst.ctx, "A.TXT", buf, 3u), 3);
    CHECK(memcmp(buf, "hel", 3u) == 0);
    CHECK_STR_EQ(text_of("A.TXT"), "hello");
    /* Of a longer text the first cap - 1 bytes, terminated. */
    char path[96];
    size_t n = 0u;
    card_job_path(&s_kst, "A.TXT", path, sizeof path);
    CHECK(card_job_read_text(path, buf, 4u, &n));
    CHECK_EQ(n, 3u);
    CHECK_STR_EQ(buf, "hel");
}

TEST_CASE(a_create_names_what_the_card_refused)
{
    static const struct { card_dir_t made; servo_store_io_result_t want; }
        k_dir[] = {
            { CARD_DIR_FILE, SERVO_STORE_IO_DENIED },
            { CARD_DIR_DENIED, SERVO_STORE_IO_DENIED },
            { CARD_DIR_FAILED, SERVO_STORE_IO_ERROR },
        };
    static const struct { int err; servo_store_io_result_t want; }
        k_open[] = {
            { ENOSPC, SERVO_STORE_IO_FULL }, { EROFS, SERVO_STORE_IO_DENIED },
            { EACCES, SERVO_STORE_IO_DENIED }, { EPERM, SERVO_STORE_IO_DENIED },
            { EIO, SERVO_STORE_IO_ERROR },
        };
    for (unsigned i = 0u; i < 3u; ++i) {
        card();
        g_made = k_dir[i].made;
        CHECK_EQ(save("x"), k_dir[i].want);
    }
    for (unsigned i = 0u; i < 5u; ++i) {
        card();
        g_err = k_open[i].err;
        CHECK_EQ(save("x"), k_open[i].want);
    }
}

TEST_CASE(a_write_that_fails_leaves_no_file)
{
    card();
    g_write = 0;            /* takes nothing, names no error: full */
    CHECK_EQ(save("x"), SERVO_STORE_IO_FULL);
    CHECK_STR_EQ(text_of("A.TXT"), "-");
    g_write = 1;
    g_err = ENOSPC;
    CHECK_EQ(save("x"), SERVO_STORE_IO_FULL);
    g_err = EIO;
    CHECK_EQ(save("x"), SERVO_STORE_IO_ERROR);
    CHECK_STR_EQ(text_of("A.TXT"), "-");
    g_err = 0;
    CHECK_EQ(save("abc"), SERVO_STORE_IO_OK);   /* one byte at a time */
    CHECK_STR_EQ(text_of("A.TXT"), "abc");
}

TEST_CASE(a_replace_leaves_one_of_the_two_whole)
{
    card();
    begin(&s_kst);
    CHECK(card_job_replace(&s_kst, "KST.NEW", "KST.TXT", "one", 3u));
    CHECK_STR_EQ(text_of("KST.TXT"), "one");
    CHECK_STR_EQ(text_of("KST.NEW"), "-");
    CHECK(card_job_replace(&s_kst, "KST.NEW", "KST.TXT", "two", 3u));
    CHECK_STR_EQ(text_of("KST.TXT"), "two");
    g_rename_fails = true;
    CHECK(!card_job_replace(&s_kst, "KST.NEW", "KST.TXT", "three", 5u));
    CHECK_STR_EQ(text_of("KST.NEW"), "three");
    card();
    begin(&s_kst);
    g_made = CARD_DIR_FAILED;
    CHECK(!card_job_replace(&s_kst, "KST.NEW", "KST.TXT", "one", 3u));
}

TEST_CASE(two_jobs_do_not_share_a_volume_or_a_folder)
{
    card();
    begin(&s_kst);
    CHECK(!k_hitec.mounted(k_hitec.ctx));
    CHECK_EQ(save("k"), SERVO_STORE_IO_OK);
    CHECK_EQ(k_hitec.size(k_hitec.ctx, "A.TXT"), -1);
    CHECK_EQ(k_hitec.create(k_hitec.ctx, "A.TXT", "hh", 2u),
             SERVO_STORE_IO_OK);
    CHECK_EQ(k_hitec.size(k_hitec.ctx, "A.TXT"), 2);
    CHECK_EQ(k_kst.size(k_kst.ctx, "A.TXT"), 1);
    card();
}

TEST_CASE(a_remove_names_what_the_card_refused)
{
    static const struct { int err; servo_store_io_result_t want; } k_t[] = {
        { EROFS, SERVO_STORE_IO_DENIED }, { EACCES, SERVO_STORE_IO_DENIED },
        { EPERM, SERVO_STORE_IO_DENIED }, { EIO, SERVO_STORE_IO_ERROR },
    };
    card();
    begin(&s_kst);
    CHECK_EQ(save("x"), SERVO_STORE_IO_OK);
    for (unsigned i = 0u; i < sizeof k_t / sizeof k_t[0]; ++i) {
        g_unlink_err = k_t[i].err;
        CHECK_EQ(card_job_remove(&s_kst, "A.TXT"), k_t[i].want);
        CHECK_STR_EQ(text_of("A.TXT"), "x");
    }
    g_unlink_err = 0;
    CHECK_EQ(card_job_remove(&s_kst, "A.TXT"), SERVO_STORE_IO_OK);
    CHECK_STR_EQ(text_of("A.TXT"), "-");
}

/* A request of the ESC wire, from the render loop to its answer. */
static uint8_t esc_ask(esc_card_op_t op, const char *text, unsigned mount)
{
    static uint32_t id;
    s_esc_card_req.op = (uint8_t)op;
    s_esc_card_req.id = ++id;
    s_esc_card_req.len = strlen(text);
    (void)snprintf(s_esc_card_req.text, sizeof s_esc_card_req.text, "%s", text);
    CHECK(card_job_idle(&s_esc_card));
    card_job_send(&s_esc_card, mount);
    CHECK(esc_card_busy());
    CHECK(!yge_card_busy());
    esc_card_serve();
    CHECK(!esc_card_busy());
    CHECK_EQ(g_holds, 0);
    CHECK(card_job_answered(&s_esc_card));
    CHECK_EQ(s_esc_card_done.op, op);
    CHECK_EQ(s_esc_card_done.id, id);
    CHECK_EQ(s_esc_card_done.mount, mount);
    return s_esc_card_done.result;
}

TEST_CASE(the_esc_wires_requests_run_on_the_card_they_were_made_for)
{
    card();
    esc_card_serve();               /* none waits: no card call */
    CHECK_EQ(g_holds, 0);
    CHECK_EQ(esc_ask(ESC_CARD_SAVE, "x", 2u), ESC_CARD_DONE_NO_CARD);
    s_esc_card_req.tag[0] = '\0';
    CHECK_EQ(esc_ask(ESC_CARD_SAVE, "abc", 3u), ESC_CARD_DONE_OK);
    CHECK_STR_EQ(s_esc_card_done.name, "ESCW001");
    CHECK_EQ(card_job_size(&s_esc_card, "ESCW001.TXT"), 3);
    /* The list of the card before: the file of this one stays. */
    (void)snprintf(s_esc_card_req.name, sizeof s_esc_card_req.name, "ESCW001");
    s_esc_card_req.mount = 2u;
    CHECK_EQ(esc_ask(ESC_CARD_DELETE, "", 3u), ESC_CARD_DONE_CHANGED);
    CHECK_EQ(card_job_size(&s_esc_card, "ESCW001.TXT"), 3);
    s_esc_card_req.mount = 3u;
    CHECK_EQ(esc_ask(ESC_CARD_DELETE, "", 3u), ESC_CARD_DONE_OK);
    CHECK_EQ(card_job_size(&s_esc_card, "ESCW001.TXT"), -1);
}

TEST_CASE(the_esc_wires_record_names_how_it_ended)
{
    card();
    CHECK_EQ(esc_ask(ESC_CARD_RECORD, "one", 2u), ESC_CARD_DONE_NO_CARD);
    CHECK_EQ(esc_ask(ESC_CARD_RECORD, "one", 3u), ESC_CARD_DONE_OK);
    CHECK_EQ(card_job_size(&s_esc_card, "ESCW.TXT"), 3);
    CHECK_EQ(card_job_size(&s_esc_card, "ESCW.NEW"), -1);
    g_rename_fails = true;
    CHECK_EQ(esc_ask(ESC_CARD_RECORD, "three", 3u), ESC_CARD_DONE_WRITE);
    CHECK_EQ(card_job_size(&s_esc_card, "ESCW.NEW"), 5);
    CHECK_EQ(s_esc_card_done.count, 0u);
    CHECK_EQ(s_esc_card_done.total, 0u);
    CHECK_EQ(s_esc_card_done.len, 0u);
    CHECK_STR_EQ(s_esc_card_done.name, "");
}

TEST_CASE(the_yge_programmers_requests_run_in_its_own_folder)
{
    card();
    yge_card_serve();
    s_yge_card_req.op = (uint8_t)YGE_CARD_SAVE;
    s_yge_card_req.id = 7u;
    s_yge_card_req.len = 2u;
    memcpy(s_yge_card_req.text, "ab", 2u);
    for (unsigned mount = 2u; mount <= 3u; ++mount) {
        card_job_send(&s_yge_card, mount);
        CHECK(yge_card_busy());
        CHECK(!esc_card_busy());
        yge_card_serve();
        CHECK(!yge_card_busy());
        CHECK_EQ(g_holds, 0);
        CHECK(card_job_answered(&s_yge_card));
        CHECK_EQ(s_yge_card_done.id, 7u);
        CHECK_EQ(s_yge_card_done.result, mount == 3u ? YGE_CARD_DONE_OK
                                                     : YGE_CARD_DONE_NO_CARD);
    }
    CHECK_STR_EQ(s_yge_card_done.name, "YGE001");
    CHECK_EQ(card_job_size(&s_yge_card, "YGE001.TXT"), 2);
    CHECK_EQ(card_job_size(&s_esc_card, "YGE001.TXT"), -1);
    card();
}

int main(void)
{
    RUN(a_request_goes_out_once_and_its_answer_is_read_once);
    RUN(a_request_for_a_volume_that_is_gone_finds_no_card);
    RUN(the_files_go_through_the_jobs_folder);
    RUN(a_create_names_what_the_card_refused);
    RUN(a_write_that_fails_leaves_no_file);
    RUN(a_replace_leaves_one_of_the_two_whole);
    RUN(two_jobs_do_not_share_a_volume_or_a_folder);
    RUN(a_remove_names_what_the_card_refused);
    RUN(the_esc_wires_requests_run_on_the_card_they_were_made_for);
    RUN(the_esc_wires_record_names_how_it_ended);
    RUN(the_yge_programmers_requests_run_in_its_own_folder);
    (void)__real_remove(ROOT);
    return test_summary("panel_card_job");
}
