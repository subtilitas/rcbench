/**
 * @file
 * @brief What a servo held before failed runs, through the screens: LIMIT RUN
 *         run after run, KST's RESTORE with a label and its list without one, a
 *         restart of the panel inside a run, and the stores
 *         (shared/ui/servo_run/servo_orig_keep.c).
 *
 * The bench is kst_limrun_rig.h; the records alone are test_servo_orig.c's.
 *
 *
 * The failures this is about: RESTORE that writes a failed run's values, or
 * another servo's without a person's pick; the originals lost by a restart
 * or by a twin's PASS; a card and a report that name two records; a flash
 * write while a run goes.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_limrun_rig.h"

#include "servo_active.h"
#include "servo_end_ask.h"
#include "servo_orig_keep.h"
#include "servo_run.h"
#include "../../shared/ui/servo_run/servo_end_ask_test.h"

/* Of servo_screen_int.h, whose layout macros are the rig's too. */
void servo_orig_keep_begin(void);
bool servo_orig_keep_first(uint8_t fam, servo_limrun_servo_t *sv);
void servo_orig_keep_end(bool passed, bool open, const int8_t side[2]);

/** @brief The memory a restart leaves. */
static uint8_t g_mem[2][SERVO_ORIG_BYTES];
/** @brief The flash: its bytes, its writes, and whether it takes them. */
static struct {
    uint8_t  b[SERVO_ORIG_BYTES]; /**< the bytes */
    size_t   n;                   /**< how many */
    unsigned writes;              /**< writes asked */
    bool     bad;                 /**< it takes none */
} g_flash;

static bool flash_store(const uint8_t *buf, size_t n)
{
    ++g_flash.writes;
    if (g_flash.bad) {
        return false;
    }
    memcpy(g_flash.b, buf, n);
    g_flash.n = n;
    return true;
}

/** @brief The copies written past the cache, and the servo's writes then. */
static unsigned g_syncs;
static const uint8_t *g_synced;
static void synced(const uint8_t *p, size_t n)
{
    servo_orig_list_t l;
    memset(&l, 0, sizeof(l));
    CHECK(servo_orig_get(&l, p, n));    /* whole when it is handed over */
    CHECK(p != g_synced);
    CHECK(p == g_mem[0] || p == g_mem[1]);
    ++g_syncs;
    g_synced = p;
}

/** @brief The label of the servo in hand.  @param id its id; "" for none */
static void label(const char *id)
{
    if (id[0] == '\0') {
        (void)servo_active_clear(false);
    } else {
        CHECK(servo_active_set(id, SERVO_ACTIVE_SCAN, false));
    }
}

/** @brief A bench whose servo has 150 and 150 and the pulses 900us and 2100us,
 *         which the run sets to 1000us and 2000us first, a label and no
 *         record. */
static void bench(void)
{
    lr_fresh(false);
    memset(g_mem, 0, sizeof(g_mem));
    memset(&g_flash, 0, sizeof(g_flash));
    servo_orig_keep_start(g_mem, NULL, 0u);
    label("KST_X10-0000A");
}

/** @brief The list as the memory has it. */
static servo_orig_list_t kept(void)
{
    servo_orig_list_t l;
    memset(&l, 0, sizeof(l));
    (void)servo_orig_get(&l, g_mem[0], SERVO_ORIG_BYTES);
    (void)servo_orig_get(&l, g_mem[1], SERVO_ORIG_BYTES);
    return l;
}

/** @brief The question on an end near the center, each end held 2s: after a
 *         cut run the smaller value counts until the side is known. */
static void write_ends(void)
{
    for (unsigned k = 0u; k < 2u && ea_shown(); ++k) {
        const gfx_rect_t r = ea_rect(AREA, EA_WRITE, k);
        if (r.w > 0) {
            ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 1u);
            lr_ms(2100u);
            ev(cx(r), cy(r), TOUCH_EVENT_UP, 1u);
        }
    }
}

/** @brief lr_run_out() with a person at the panel. */
static void run_out(void)
{
    for (int i = 0; i < 1200 && servo_screen_limit_running(); ++i) {
        lr_ms(500u);
        write_ends();
    }
    lr_ms(2000u);
}

/** @brief LIMIT RUN, SEARCH+PROG, up to a write that changed the servo.
 *  @param first the list is still at its defaults  @return false without */
static bool to_a_write(bool first)
{
    const uint16_t a = servo(KST_F_LEFT_ANGLE), b = servo(KST_F_RIGHT_ANGLE);
    lr.armed = true;
    servo_screen_set_armed(true);
    if (first) {
        lr_start();
    } else {
        lr_hold_start();
    }
    CHECK(servo_screen_limit_running());
    for (int i = 0; i < 400000 && servo_screen_limit_running()
                    && servo(KST_F_LEFT_ANGLE) == a
                    && servo(KST_F_RIGHT_ANGLE) == b; ++i) {
        lr_ms(1u);
        write_ends();
    }
    return servo_screen_limit_running();
}

/** @brief The run ended by a person, its port given back. */
static void stop_run(void)
{
    servo_screen_cancel_arm();
    CHECK(!servo_screen_limit_running());
    lr_ms(3000u);
    lr.armed = false;
    lr_ms(100u);
}

/** @brief PROGRAM's KST page with the servo read. */
static void page_open(void)
{
    program_open();
    press_port();
    settle();
    lr_ms(60u);
    CHECK_EQ(kst_prog_state(M), KST_PROG_PROGRAMMING);
}

/** @brief And left, back to LIMIT RUN. */
static void page_leave(void)
{
    press_port();
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    settle();
    lr_ms(1000u);
}

/** @brief RESTORE's choice of the run, taken. */
static void restore(void)
{
    CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    tap(val(PG_SERVO, 3, 0));
    tap(kst_panel_choice_rect(choice(TR(KP_FROM_RUN))));
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    settle();
    lr_ms(60u);
}

/** @brief RESTORE's list of the records, opened on the page. */
static void list_open(unsigned n)
{
    char t[64];
    (void)snprintf(t, sizeof(t), TR(SOR_LIST), n);
    tap(val(PG_SERVO, 3, 0));
    tap(kst_panel_choice_rect(choice(t)));
    CHECK_EQ(kst_panel_editor(), 2);
}

/** @brief The button right of an entry. */
static gfx_rect_t drop_rect(int i)
{
    const gfx_rect_t r = kst_panel_choice_rect(i);
    return (gfx_rect_t){ (int16_t)(r.x + r.w + 8), r.y, 130, r.h };
}

/** @brief It held for @p secs. */
static void press_drop(int i, float secs)
{
    const gfx_rect_t r = drop_rect(i);
    ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 3);
    lr_ms((uint32_t)(secs * 1000.0f));
    ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 3);
    lr_ms(40u);
}

/** @brief The page says @p t. */
static bool page_line(const char *t)
{
    for (int i = 0; kst_panel_warning_line(i) != NULL; ++i) {
        if (strcmp(kst_panel_warning_line(i), t) == 0) {
            return true;
        }
    }
    return false;
}

/** @brief A line of LIMIT RUN's card, and one of the report, name @p what as
 *         the record of the values before the run. */
static void card_and_report(const char *what)
{
    char t[96];
    (void)snprintf(t, sizeof(t), TR(SV_LIM_RECORD), what);
    CHECK(lr_card_line(t));
    const char *b = strstr(lr.report, "Backup:");
    const char *w = b != NULL ? strstr(b, what) : NULL;
    CHECK(w != NULL && w < strchr(b, '\n'));
}

TEST_CASE(restore_after_failed_runs_gives_the_first_values)
{
    for (int runs = 1; runs <= 3; ++runs) {
        bench();
        char file[SERVO_ORIG_FILE] = "";
        for (int i = 0; i < runs; ++i) {
            const uint16_t was[2] = { servo(KST_F_LEFT_ANGLE),
                                      servo(KST_F_RIGHT_ANGLE) };
            CHECK(to_a_write(i == 0));
            stop_run();
            CHECK(servo(KST_F_LEFT_ANGLE) != was[0]
                  || servo(KST_F_RIGHT_ANGLE) != was[1]);
            const servo_orig_list_t l = kept();
            CHECK_EQ(l.n, 1u);
            CHECK_EQ(l.rec[0].value[0], 150u);
            CHECK_EQ(l.rec[0].value[1], 150u);
            if (i == 0) {
                (void)snprintf(file, sizeof(file), "%s", l.rec[0].file);
            }
            CHECK_STR_EQ(l.rec[0].file, file);
        }
        page_open();
        restore();
        CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
        CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 150u);
        CHECK_EQ(kept().n, 0u);
        page_leave();
    }
}

/* The panel restarts at a write of the first and of the second run: what the
 * memory held then is all it has. */
TEST_CASE(a_restart_inside_a_run_keeps_the_originals)
{
    for (int runs = 1; runs <= 2; ++runs) {
        bench();
        for (int i = 0; i < runs; ++i) {
            CHECK(to_a_write(i == 0));
            if (i + 1 < runs) {
                stop_run();
            }
        }
        uint8_t then[2][SERVO_ORIG_BYTES];
        memcpy(then, g_mem, sizeof(then));
        stop_run();
        memcpy(g_mem, then, sizeof(then));
        servo_orig_keep_start(g_mem, NULL, 0u);
        kst_prog_run_original(M, NULL);
        page_open();
        restore();
        CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
        CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 150u);
        CHECK_EQ(kept().n, 0u);
        page_leave();
    }
}

/* The flash gets the records after the run, on a frame that may write it,
 * once for each change; one it does not take is said and tried again.  A
 * start with both stores has each record once. */
TEST_CASE(the_flash_is_written_after_the_run)
{
    bench();
    servo_orig_keep_frame(true, 0u, flash_store);
    CHECK_EQ(g_flash.writes, 0u);
    CHECK(to_a_write(true));
    servo_orig_keep_frame(true, 0u, flash_store);
    CHECK_EQ(g_flash.writes, 0u);       /* the run goes */
    stop_run();
    servo_orig_keep_frame(false, 0u, flash_store);
    CHECK_EQ(g_flash.writes, 0u);       /* the supply is on */
    g_flash.bad = true;
    ui_router_set_alert(NULL);
    servo_orig_keep_frame(true, 1000u, flash_store);
    CHECK_EQ(g_flash.writes, 1u);
    CHECK(ui_router_alert() != NULL
          && strcmp(ui_router_alert(), TR(SOR_NO_FLASH)) == 0);
    servo_orig_keep_frame(true, 1000u + SERVO_ORIG_RETRY_MS - 1u,
                          flash_store);
    CHECK_EQ(g_flash.writes, 1u);
    g_flash.bad = false;
    servo_orig_keep_frame(true, 1000u + SERVO_ORIG_RETRY_MS, flash_store);
    servo_orig_keep_frame(true, 1000u + SERVO_ORIG_RETRY_MS, flash_store);
    CHECK_EQ(g_flash.writes, 2u);
    /* Both stores, the memory alone, the flash alone after a power loss. */
    for (int c = 0; c < 3; ++c) {
        if (c == 2) {
            memset(g_mem, 0xA5, sizeof(g_mem));
        }
        servo_orig_keep_start(g_mem, c == 1 ? NULL : g_flash.b,
                              c == 1 ? 0u : g_flash.n);
        kst_prog_run_original(M, NULL);
        page_open();
        CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
        page_leave();
    }
    /* What closed is written too: it does not come back. */
    page_open();
    restore();
    page_leave();
    servo_orig_keep_frame(true, 60000u, flash_store);
    CHECK_EQ(g_flash.writes, 3u);
    CHECK_EQ(g_flash.n, 46u);           /* the label's closed one */
    /* A run that passes leaves the list as the flash has it: the same servo
     * closed: no write. */
    const uint32_t seq = kept().seq;
    lr.len = 0u;
    lr.armed = true;
    servo_screen_set_armed(true);
    lr_hold_start();
    CHECK(servo_screen_limit_running());
    run_out();
    CHECK(strstr(lr.report, "Result:         PASS\n") != NULL);
    lr_ms(3000u);
    CHECK(kept().seq > seq);
    CHECK_EQ(kept().n, 0u);
    servo_orig_keep_frame(true, 70000u, flash_store);
    CHECK_EQ(g_flash.writes, 3u);
    /* The same after a start from the flash alone. */
    servo_orig_keep_start(g_mem, g_flash.b, g_flash.n);
    servo_orig_keep_frame(true, 80000u, flash_store);
    CHECK_EQ(g_flash.writes, 3u);
}

/* Each change goes past the cache before the write to the servo, and into
 * the copy that is not the last one: a restart in the middle of one leaves
 * the other. */
TEST_CASE(the_two_copies_take_turns)
{
    bench();
    g_syncs = 0u;
    g_synced = NULL;
    servo_orig_keep_sync(synced);
    const unsigned writes = g_rig.sim.n_writes;
    lr_start();
    unsigned seen = 0u;
    for (int i = 0; i < 400000 && servo_screen_limit_running()
                    && seen < 4u; ++i) {
        lr_ms(1u);
        if (g_syncs != seen) {
            if (seen == 0u) {
                CHECK_EQ(g_rig.sim.n_writes, writes);
            }
            seen = g_syncs;
        }
    }
    CHECK(seen >= 2u);
    servo_orig_list_t a, b;
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    CHECK(servo_orig_get(&a, g_mem[0], SERVO_ORIG_BYTES));
    CHECK(servo_orig_get(&b, g_mem[1], SERVO_ORIG_BYTES));
    CHECK_EQ(a.seq > b.seq ? a.seq - b.seq : b.seq - a.seq, 1u);
    CHECK_EQ(a.rec[0].value[0], 150u);
    CHECK_EQ(b.rec[0].value[0], 150u);
    stop_run();
    servo_orig_keep_sync(NULL);
}

/** @brief A field of the servo on the port, set behind the panel's back.
 *  @param id the field  @param raw its value */
static void set_reg(kst_field_id_t id, uint16_t raw)
{
    kst_image_t img;
    memcpy(img.r, g_rig.sim.reg, sizeof(img.r));
    CHECK(kst_field_set(&img, id, raw));
    memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
}

/* The run writes the pulses, the servo comes off the port between two of its
 * registers and the panel restarts: a value nobody set stands in it.  RESTORE
 * gives the servo's own back, all six ways, at once and after a further run
 * that fails on it. */
TEST_CASE(a_write_cut_in_the_middle_is_restored)
{
    for (int again = 0; again < 2; ++again) {
        for (unsigned in = 1u; in < 7u; ++in) {
            bench();
            const uint16_t was[2] = { servo(KST_F_PULSE_LOWER),
                                      servo(KST_F_PULSE_UPPER) };
            lr_start();
            servo_orig_list_t l = kept();
            for (int i = 0; i < 400000 && servo_screen_limit_running()
                            && (l.n == 0u || l.rec[0].sent[2] == was[0]);
                 ++i) {
                lr_ms(1u);
                l = kept();
            }
            CHECK_EQ(l.n, 1u);
            const uint16_t to[2] = { l.rec[0].sent[2], l.rec[0].sent[3] };
            CHECK(to[0] != was[0] && to[1] != was[1]);
            uint8_t then[2][SERVO_ORIG_BYTES];
            memcpy(then, g_mem, sizeof(then));
            for (int i = 0; i < 2000 && l.rec[0].left[2] == was[0]; ++i) {
                lr_ms(1u);              /* the write's own end */
                l = kept();
            }
            CHECK_EQ(l.rec[0].left[2], to[0]);
            stop_run();
            for (int i = 0; i < 200 && kst_panel_holds_port(); ++i) {
                lr_ms(100u);
            }
            CHECK(!kst_panel_holds_port());
            const uint16_t *hi_l = (in & 4u) != 0u ? to : was;
            const uint16_t at[2] = {
                (uint16_t)((((in & 1u) != 0u ? to : was)[0] & 0xFFu)
                           | (hi_l[0] & 0xF00u)),
                (uint16_t)((((in & 2u) != 0u ? to : was)[1] & 0xFFu)
                           | (hi_l[1] & 0xF00u)),
            };
            set_reg(KST_F_LEFT_ANGLE, 150u);
            set_reg(KST_F_RIGHT_ANGLE, 150u);
            set_reg(KST_F_PULSE_LOWER, at[0]);
            set_reg(KST_F_PULSE_UPPER, at[1]);
            memcpy(g_mem, then, sizeof(then));
            servo_orig_keep_start(g_mem, NULL, 0u);
            kst_prog_run_original(M, NULL);
            if (again != 0) {
                /* A further run reads it, and is stopped. */
                lr.armed = true;
                servo_screen_set_armed(true);
                lr_hold_start();
                lr_ms(20000u);
                stop_run();
                CHECK_EQ(kept().n, 1u);
            }
            page_open();
            restore();
            CHECK_EQ(servo(KST_F_PULSE_LOWER), was[0]);
            CHECK_EQ(servo(KST_F_PULSE_UPPER), was[1]);
            CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
            CHECK_EQ(kept().n, 0u);
            page_leave();
        }
    }
}

/* The three runs of a servo whose label is set after the first: it fails,
 * passes and fails.  RESTORE is the third run's own values and its own file,
 * on the card, in the report and on the servo; the first run's record stays
 * in the list. */
TEST_CASE(a_label_set_after_the_first_run)
{
    bench();
    label("");
    CHECK(to_a_write(true));
    stop_run();
    const servo_orig_list_t first = kept();
    CHECK_EQ(first.n, 1u);
    CHECK_EQ(first.rec[0].value[0], 150u);
    CHECK_STR_EQ(first.rec[0].who.id, "");      /* no "(null)" */
    label("KST_X10-0000A");
    lr.len = 0u;
    lr.armed = true;
    servo_screen_set_armed(true);
    lr_hold_start();
    run_out();
    CHECK(strstr(lr.report, "Result:         PASS\n") != NULL);
    lr_ms(3000u);
    CHECK_EQ(kept().n, 1u);
    const uint16_t good[4] = {
        servo(KST_F_LEFT_ANGLE), servo(KST_F_RIGHT_ANGLE),
        servo(KST_F_PULSE_LOWER), servo(KST_F_PULSE_UPPER),
    };
    CHECK(good[0] < 150u && good[1] < 150u && good[2] != 1125u);
    lr.len = 0u;
    lr.sv.cfg.stop_hi_us = 1780u;        /* another value is written */
    CHECK(to_a_write(false));
    stop_run();
    const servo_orig_list_t l = kept();
    CHECK_EQ(l.n, 2u);
    CHECK_EQ(memcmp(l.rec[1].value, good, sizeof(good)), 0);
    CHECK(l.rec[1].file[0] != '\0'
          && strcmp(l.rec[1].file, l.rec[0].file) != 0);
    card_and_report(l.rec[1].file);
    page_open();
    restore();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), good[0]);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), good[1]);
    CHECK_EQ(servo(KST_F_PULSE_LOWER), good[2]);
    CHECK_EQ(kept().n, 1u);
    CHECK_STR_EQ(kept().rec[0].file, first.rec[0].file);
    page_leave();
}

/* No label.  RESTORE writes nothing by itself: it has the list, the page
 * says whose values they may be, and only the hold writes.  A second failed
 * run's record stands under the first one's. */
TEST_CASE(without_a_label_a_person_picks)
{
    char t[128];
    bench();
    label("");
    CHECK(to_a_write(true));
    stop_run();
    CHECK(to_a_write(false));
    stop_run();
    servo_orig_list_t l = kept();
    CHECK_EQ(l.n, 2u);
    CHECK_EQ(l.rec[0].value[0], 150u);
    const uint16_t left = servo(KST_F_LEFT_ANGLE);
    page_open();
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    CHECK_EQ(servo_orig_keep_count(true), 2u);
    CHECK_EQ(servo_orig_keep_count(false), 0u);
    list_open(2u);
    (void)snprintf(t, sizeof(t), "150/150 900-2100us %s", l.rec[0].file);
    CHECK_EQ(choice(t), 0);
    /* CANCEL on the page: nothing is written, nothing is picked. */
    tap(kst_panel_choice_rect(0));
    CHECK_EQ(kst_panel_editor(), 3);
    for (int lang = 0; lang < 2; ++lang) {
        if (lang == 1) {
            tap(kst_panel_cancel_rect());
            ui_text_set_language(UI_LANG_DE);
            list_open(2u);
            tap(kst_panel_choice_rect(0));
        }
        (void)snprintf(t, sizeof(t), TR(SOR_FROM), l.rec[0].file);
        CHECK(page_line(t));
        CHECK(page_line(TR(SOR_NOT_SURE)));
    }
    ui_text_set_language(UI_LANG_EN);
    /* The first page has the limits' warnings; the one that writes names
     * the values, the old and the new. */
    hold(2.1f);
    CHECK_EQ(kst_panel_editor(), 3);
    (void)snprintf(t, sizeof(t), TR(SOR_FROM), l.rec[0].file);
    CHECK(page_line(t));
    CHECK(page_line(TR(SOR_NOT_SURE)));
    char want[32];
    (void)snprintf(want, sizeof(want), "%u -> 150", left);
    bool ends = false;
    for (int i = 0; kst_panel_warning_line(i) != NULL; ++i) {
        ends = ends || strstr(kst_panel_warning_line(i), want) != NULL;
    }
    CHECK(ends);
    tap(kst_panel_cancel_rect());
    lr_ms(200u);
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), left);
    CHECK_EQ(kept().n, 2u);
    list_open(2u);
    tap(kst_panel_choice_rect(0));
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    settle();
    lr_ms(60u);
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_PULSE_LOWER), 1125u);
    CHECK_EQ(kept().n, 1u);
    CHECK_STR_EQ(kept().rec[0].file, l.rec[1].file);
    page_leave();
}

/* A record picked closes once the servo reads all of its values.  A write
 * of one of them, the rest cut, leaves it. */
TEST_CASE(a_part_of_the_values_closes_nothing)
{
    bench();
    label("");
    CHECK(to_a_write(true));
    stop_run();
    const servo_orig_list_t l = kept();
    CHECK_EQ(l.n, 1u);
    page_open();
    CHECK(servo_orig_keep_pick(l.rec[0].no));
    set_reg(KST_F_PULSE_LOWER, l.rec[0].value[2]);
    set_reg(KST_F_LEFT_ANGLE, 77u);
    tap(val(PG_SERVO, 1, 0));                       /* READ ALL */
    settle();
    lr_ms(60u);
    CHECK_EQ(kept().n, 1u);
    static const kst_field_id_t k_f[4] = {
        KST_F_LEFT_ANGLE, KST_F_RIGHT_ANGLE, KST_F_PULSE_LOWER,
        KST_F_PULSE_UPPER,
    };
    for (unsigned f = 0u; f < 4u; ++f) {
        set_reg(k_f[f], l.rec[0].value[f]);
    }
    tap(val(PG_SERVO, 1, 0));
    settle();
    lr_ms(60u);
    CHECK_EQ(kept().n, 0u);
    page_leave();
}

/* A twin without a label passes a run: servo A's record stays.  So it does
 * where the twin is read on the page. */
TEST_CASE(a_twin_closes_nothing)
{
    bench();
    label("");
    CHECK(to_a_write(true));
    stop_run();
    const servo_orig_list_t was = kept();
    CHECK_EQ(was.n, 1u);
    page_open();
    page_leave();
    CHECK_EQ(kept().n, 1u);
    lr.len = 0u;
    lr.armed = true;
    servo_screen_set_armed(true);
    lr_hold_start();
    run_out();
    CHECK(strstr(lr.report, "Result:         PASS\n") != NULL);
    lr_ms(3000u);
    CHECK_EQ(kept().n, 1u);
    CHECK_EQ(memcmp(&kept().rec[0], &was.rec[0], sizeof(was.rec[0])), 0);
}

/* A run without a card: the report, the card and the list name the values,
 * and RESTORE writes them back. */
TEST_CASE(without_a_card_the_values_are_the_name)
{
    static const char k_values[] = "150/150 900-2100us";
    bench();
    g_rig.card = false;
    lr_ms(100u);
    CHECK(to_a_write(true));
    stop_run();
    CHECK_EQ(kept().n, 1u);
    CHECK_STR_EQ(kept().rec[0].file, "");
    card_and_report(k_values);
    label("");                          /* the label is not at hand */
    page_open();
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    list_open(1u);
    char t[96];
    (void)snprintf(t, sizeof(t), "%s %s  %s", k_values, TR(SOR_NO_FILE),
                   TR(SOR_FITS));
    CHECK_EQ(choice(t), 0);
    tap(kst_panel_choice_rect(0));
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    settle();
    lr_ms(60u);
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(kept().n, 0u);
    page_leave();
    g_rig.card = true;
}

/* Nine failed runs: the last eight, four a page and the way to the next,
 * then from the first again.  DISMISS takes a hold of 2s, a shorter one
 * leaves the record. */
TEST_CASE(nine_failed_runs_in_the_list)
{
    servo_orig_list_t l;
    char t[96];
    bench();
    label("");
    memset(&l, 0, sizeof(l));
    for (unsigned k = 0u; k < 9u; ++k) {
        static const int8_t k_side[2] = { -1, -1 };
        servo_orig_read_t r;
        memset(&r, 0, sizeof(r));
        r.who.family = SERVO_LIMRUN_FAM_KST;
        r.now[0] = r.now[1] = (uint16_t)(140u + k);
        r.now[2] = 1125u;
        r.now[3] = 2625u;
        const uint16_t want[SERVO_ORIG_FIELDS] = { (uint16_t)(20u + k), 30u, 1125u, 2625u };
        servo_orig_write(&l, &r, want, 1797000000u);
        servo_orig_landed(&l, want);
        servo_orig_end(&l, false, true, k_side);
    }
    CHECK_EQ(l.n, 8u);
    (void)servo_orig_put(&l, g_mem[0]);
    servo_orig_keep_start(g_mem, NULL, 0u);
    lr.armed = false;
    lr_ms(100u);
    page_open();
    list_open(8u);
    for (unsigned k = 0u; k < 12u; ++k) {
        const unsigned v = 148u - k % 8u;
        (void)snprintf(t, sizeof(t), "%u/%u 900-2100us %s", v, v,
                       TR(SOR_NO_FILE));
        CHECK_EQ(choice(t), (int)(k % 4u));
        if (k % 4u == 3u) {
            tap(kst_panel_choice_rect(choice(TR(SOR_MORE))));
        }
    }
    /* 144 to 141 show now. */
    press_drop(0, 1.0f);
    CHECK_EQ(kept().n, 8u);
    CHECK_EQ(kst_panel_editor(), 2);
    press_drop(1, 2.2f);
    CHECK_EQ(kept().n, 7u);
    for (unsigned i = 0u; i < 7u; ++i) {
        CHECK(kept().rec[i].value[0] != 143u);
    }
    CHECK_EQ(kst_panel_editor(), 2);    /* open again, from the first */
    for (unsigned i = 0u; i < 7u; ++i) {
        press_drop(0, 2.2f);
    }
    CHECK_EQ(kept().n, 0u);
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    page_leave();
}

/* RESTORE is cut between two registers of the pulses and the panel restarts:
 * the record it came from has what it sent, so the label tells the servo and
 * RESTORE goes on; and a run that fails in between joins that record. */
TEST_CASE(a_restore_cut_in_the_middle_goes_on)
{
    bench();
    CHECK(to_a_write(true));
    stop_run();
    CHECK_EQ(servo(KST_F_PULSE_UPPER), 2500u);
    page_open();
    tap(val(PG_SERVO, 3, 0));
    tap(kst_panel_choice_rect(choice(TR(KP_FROM_RUN))));
    servo_orig_list_t l = kept();
    for (int k = 0; k < 4 && kst_panel_editor() == 3; ++k) {
        hold(2.1f);
    }
    uint8_t then[2][SERVO_ORIG_BYTES];
    memcpy(then, g_mem, sizeof(then));
    CHECK_EQ(l.n, 1u);
    settle();
    lr_ms(100u);
    page_leave();
    set_reg(KST_F_LEFT_ANGLE, l.rec[0].left[0]);
    set_reg(KST_F_RIGHT_ANGLE, 150u);
    set_reg(KST_F_PULSE_LOWER, 1125u);
    set_reg(KST_F_PULSE_UPPER, 2369u);
    memcpy(g_mem, then, sizeof(then));
    servo_orig_keep_start(g_mem, NULL, 0u);
    kst_prog_run_original(M, NULL);
    page_open();
    CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    /* The values sent are the first ones now: the list names the ends, not
     * a NEUTRAL that no run wrote. */
    list_open(1u);
    CHECK(strncmp(kst_panel_choice_label(0), "150/150 ", 8) == 0);
    tap(kst_panel_cancel_rect());
    page_leave();
    CHECK(to_a_write(false));
    stop_run();
    l = kept();
    CHECK_EQ(l.n, 1u);
    CHECK_EQ(l.rec[0].value[0], 150u);
    CHECK_EQ(l.rec[0].value[3], 2625u);
    page_open();
    restore();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_PULSE_UPPER), 2625u);
    CHECK_EQ(kept().n, 0u);
    page_leave();
}

/* A failed run, 120 and 121 set by hand, a failed run: RESTORE offers 120 and
 * 121, says whose they are without a doubt, and the list still has 150 and 150.
 * The values typed over again, RESTORE offers none by itself. */
TEST_CASE(values_set_by_hand_are_restored_and_not_the_older_ones)
{
    char t[128], own[128];
    bench();
    CHECK(to_a_write(true));
    stop_run();
    set_reg(KST_F_LEFT_ANGLE, 120u);
    set_reg(KST_F_RIGHT_ANGLE, 121u);
    lr.len = 0u;
    CHECK(to_a_write(false));
    stop_run();
    const servo_orig_list_t l = kept();
    CHECK_EQ(l.n, 2u);
    CHECK_EQ(l.rec[1].value[0], 120u);
    CHECK_EQ(l.rec[1].value[1], 121u);
    card_and_report(l.rec[1].file);
    page_open();
    CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    tap(val(PG_SERVO, 3, 0));
    tap(kst_panel_choice_rect(choice(TR(KP_FROM_RUN))));
    (void)snprintf(own, sizeof(own), TR(SOR_FROM_LABEL), l.rec[1].file,
                   "KST_X10-0000A");
    CHECK(page_line(own));
    CHECK(!page_line(TR(SOR_NOT_SURE)));
    tap(kst_panel_cancel_rect());
    list_open(2u);
    /* The first run had set the pulses. */
    (void)snprintf(t, sizeof(t), "120/121 1000-2000us %s  %s", l.rec[1].file,
                   TR(SOR_FITS));
    CHECK_EQ(choice(t), 0);
    CHECK(strncmp(kst_panel_choice_label(1), "150/150 ", 8) == 0);
    CHECK(strstr(kst_panel_choice_label(1), TR(SOR_FITS)) == NULL);
    tap(kst_panel_cancel_rect());
    page_leave();
    set_reg(KST_F_LEFT_ANGLE, 33u);
    page_open();
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    CHECK_EQ(servo_orig_keep_count(true), 2u);
    page_leave();
}

/* LIMIT RUN writes no NEUTRAL: one a person sets after the stopped run is
 * theirs.  RESTORE is offered by itself all the same and leaves it. */
TEST_CASE(a_center_set_by_hand_stays_through_a_restore)
{
    bench();
    const uint16_t was = servo(KST_F_NEUTRAL);
    CHECK(to_a_write(true));
    stop_run();
    page_open();
    edit(KST_F_NEUTRAL, (uint16_t)(was + 20u));
    hold_write();
    settle();
    lr_ms(60u);
    CHECK_EQ(servo(KST_F_NEUTRAL), was + 20u);
    CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    page_leave();
    page_open();
    CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    restore();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_NEUTRAL), was + 20u);
    CHECK_EQ(kept().n, 0u);
    CHECK_EQ(servo_run_center_back("KST_X10-0000A"), 0u);
    page_leave();
}

/* FINE CENTER's record puts NEUTRAL back, and says so for the batch. */
TEST_CASE(a_center_of_a_run_comes_back_with_a_restore)
{
    bench();
    const uint16_t was = servo(KST_F_NEUTRAL);
    servo_orig_list_t l = kept();
    servo_orig_read_t r;
    memset(&r, 0, sizeof(r));
    r.who.family = SERVO_LIMRUN_FAM_KST;
    (void)snprintf(r.who.id, sizeof(r.who.id), "KST_X10-0000A");
    static const kst_field_id_t k_f[SERVO_ORIG_FIELDS] = {
        KST_F_LEFT_ANGLE, KST_F_RIGHT_ANGLE, KST_F_PULSE_LOWER,
        KST_F_PULSE_UPPER, KST_F_NEUTRAL,
    };
    for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f) {
        r.now[f] = servo(k_f[f]);
    }
    uint16_t want[SERVO_ORIG_FIELDS];
    memcpy(want, r.now, sizeof(want));
    want[SERVO_ORIG_F_NEUTRAL] = (uint16_t)(was + 20u);
    servo_orig_write(&l, &r, want, 0u);
    servo_orig_end_center(&l, false, true);
    (void)servo_orig_put(&l, g_mem[0]);
    servo_orig_keep_start(g_mem, NULL, 0u);
    set_reg(KST_F_NEUTRAL, (uint16_t)(was + 20u));
    lr.armed = false;
    lr_ms(100u);
    page_open();
    restore();
    CHECK_EQ(servo(KST_F_NEUTRAL), was);
    int32_t dus = 0;
    CHECK(kst_field_display(KST_F_NEUTRAL, was, &dus));
    CHECK_EQ(servo_run_center_back("KST_X10-0000A"), dus);
    page_leave();
}

/* A run reads the servo, finds its values right and passes with no write: the
 * record it read as its own closes, another label's stays. */
TEST_CASE(a_pass_without_a_write_closes_the_servos_record)
{
    static const int8_t k_none[2] = { -1, -1 };
    for (int own = 0; own < 2; ++own) {
        servo_limrun_servo_t sv;
        memset(&sv, 0, sizeof(sv));
        bench();
        CHECK(to_a_write(true));
        stop_run();
        CHECK_EQ(kept().n, 1u);
        label(own != 0 ? "KST_X10-0000A" : "KST_X10-0000B");
        page_open();
        servo_orig_keep_begin();
        CHECK(servo_orig_keep_first(SERVO_LIMRUN_FAM_KST, &sv));
        CHECK_EQ(sv.base[0], own != 0 ? 150u : 0u);
        servo_orig_keep_end(true, false, k_none);
        CHECK_EQ(kept().n, own != 0 ? 0u : 1u);
        page_leave();
    }
}

/* A record picked is picked for the page it opened and the write that page
 * starts: no page, a page closed, the port given back and a run each end it. */
TEST_CASE(a_pick_ends_with_its_page)
{
    uint16_t reg[2];
    bench();
    label("");
    CHECK(to_a_write(true));
    stop_run();
    const servo_orig_list_t l = kept();
    CHECK_EQ(l.n, 1u);
    /* The home tag on the page is its CANCEL. */
    page_open();
    list_open(1u);
    tap(kst_panel_choice_rect(0));
    CHECK_EQ(kst_panel_editor(), 3);
    CHECK(servo_orig_keep_ends(reg));
    kst_panel_back();
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK(!servo_orig_keep_ends(reg));
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    /* The port given back with a pick that stands. */
    CHECK(servo_orig_keep_pick(l.rec[0].no));
    CHECK(servo_orig_keep_ends(reg));
    page_leave();
    CHECK(!servo_orig_keep_ends(reg));
    /* The servo holds the record's values: nothing to write, no page. */
    static const kst_field_id_t k_f[4] = {
        KST_F_LEFT_ANGLE, KST_F_RIGHT_ANGLE, KST_F_PULSE_LOWER,
        KST_F_PULSE_UPPER,
    };
    for (unsigned f = 0u; f < 4u; ++f) {
        set_reg(k_f[f], l.rec[0].value[f]);
    }
    page_open();
    list_open(1u);
    tap(kst_panel_choice_rect(0));
    CHECK_EQ(kst_panel_editor(), 0);
    CHECK(!servo_orig_keep_ends(reg));
    CHECK_EQ(kept().n, 1u);
    /* A run. */
    CHECK(servo_orig_keep_pick(l.rec[0].no));
    servo_orig_keep_begin();
    CHECK(!servo_orig_keep_ends(reg));
    page_leave();
}

int main(void)
{
    RUN(restore_after_failed_runs_gives_the_first_values);
    RUN(a_restart_inside_a_run_keeps_the_originals);
    RUN(the_flash_is_written_after_the_run);
    RUN(the_two_copies_take_turns);
    RUN(a_write_cut_in_the_middle_is_restored);
    RUN(a_label_set_after_the_first_run);
    RUN(without_a_label_a_person_picks);
    RUN(a_part_of_the_values_closes_nothing);
    RUN(a_twin_closes_nothing);
    RUN(without_a_card_the_values_are_the_name);
    RUN(nine_failed_runs_in_the_list);
    RUN(a_restore_cut_in_the_middle_goes_on);
    RUN(values_set_by_hand_are_restored_and_not_the_older_ones);
    RUN(a_center_set_by_hand_stays_through_a_restore);
    RUN(a_center_of_a_run_comes_back_with_a_restore);
    RUN(a_pass_without_a_write_closes_the_servos_record);
    RUN(a_pick_ends_with_its_page);
    return test_summary("kst_panel_orig");
}
