/*
 * What a servo held before failed runs, through the screens: LIMIT RUN run
 * after run, KST's RESTORE, a restart of the panel inside a run, two servos
 * that cannot be told apart, and the stores (shared/ui/servo_orig_keep.c).
 * The bench is kst_limrun_rig.h; the records alone are test_servo_orig.c's.
 *
 * The failures this is about: RESTORE that writes a failed run's values;
 * the originals lost by a restart; a run that writes a servo two records fit,
 * and a refusal with no way out of it; a flash write while a run goes.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_limrun_rig.h"

#include "servo_orig_keep.h"

/* servo_screen_int.h's: its macros have this file's short names. */
bool servo_orig_keep_two(char *buf, size_t n);
void servo_orig_keep_how(char *buf, size_t n, bool kst);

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

/** @brief A bench whose servo has 150 and 150 and the pulses 900us and 2100us,
 *         which the run sets to 1000us and 2000us first, and no record. */
static void bench(void)
{
    lr_fresh(false);
    memset(g_mem, 0, sizeof(g_mem));
    memset(&g_flash, 0, sizeof(g_flash));
    servo_orig_keep_start(g_mem, NULL, 0u);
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

/* One end set by hand on the page after a failed run: RESTORE gives the other
 * one its value before the run, and leaves the person's. */
TEST_CASE(a_value_set_by_hand_stays_at_restore)
{
    bench();
    CHECK(to_a_write(true));
    stop_run();
    page_open();
    edit(KST_F_RIGHT_ANGLE, 140u);
    hold_write();
    settle();
    lr_ms(60u);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 140u);
    CHECK_EQ(kept().n, 1u);
    restore();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 140u);
    CHECK_EQ(kept().n, 0u);
    page_leave();
}

/* Two servos of one model left at the same values, 150 and 150 before the
 * run or 145 and 145: the second one on the port.  The run ends before a
 * write and names both files, RESTORE offers none; its own values written on
 * the page, the run goes to its PASS, and the first servo's record stays. */
TEST_CASE(two_alike_find_their_way_from_the_refusal_to_a_pass)
{
    bench();
    CHECK(to_a_write(true));
    stop_run();
    servo_orig_list_t l = kept();
    CHECK_EQ(l.n, 1u);
    l.rec[1] = l.rec[0];
    l.rec[1].value[0] = l.rec[1].value[1] = 145u;
    (void)snprintf(l.rec[0].file, sizeof(l.rec[0].file), "KST00001.KST");
    (void)snprintf(l.rec[1].file, sizeof(l.rec[1].file), "KST00002.KST");
    for (unsigned g = 0u; g < 2u; ++g) {
        /* What the run did not write stands at each one's own value. */
        if (l.rec[0].left[g] == 150u) {
            l.rec[0].left[g] = l.rec[1].left[g] = 100u;
            l.rec[0].sent[g] = l.rec[1].sent[g] = 100u;
            kst_image_t img;
            memcpy(img.r, g_rig.sim.reg, sizeof(img.r));
            (void)kst_field_set(&img, g == 0u ? KST_F_LEFT_ANGLE
                                              : KST_F_RIGHT_ANGLE, 100u);
            memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
        }
    }
    l.n = 2u;
    ++l.seq;
    (void)servo_orig_put(&l, g_mem[0]);
    servo_orig_keep_start(g_mem, NULL, 0u);
    const uint16_t at[2] = { servo(KST_F_LEFT_ANGLE),
                             servo(KST_F_RIGHT_ANGLE) };
    lr.len = 0u;
    lr.armed = true;
    servo_screen_set_armed(true);
    lr_hold_start();
    lr_run_out();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), at[0]);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), at[1]);
    CHECK(strstr(lr.report, "FAIL - two failed runs fit this servo\n")
          != NULL);
    for (int lang = 0; lang < 2; ++lang) {
        char want[96];
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        snprintf(want, sizeof(want), TR(SOR_TWO), "KST00001.KST",
                 "KST00002.KST");
        CHECK(lr_card_line(want));
        snprintf(want, sizeof(want), TR(SOR_TWO_HOW), TR(SVH_KST));
        CHECK(lr_card_line(want));
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK_EQ(kept().n, 2u);
    lr.armed = false;
    lr_ms(100u);
    page_open();
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    CHECK(ui_router_alert() != NULL
          && strstr(ui_router_alert(), "KST00002.KST") != NULL);
    edit(KST_F_LEFT_ANGLE, 145u);
    edit(KST_F_RIGHT_ANGLE, 145u);
    edit(KST_F_PULSE_LOWER, l.rec[1].value[SERVO_ORIG_F_LOWER]);
    edit(KST_F_PULSE_UPPER, l.rec[1].value[SERVO_ORIG_F_UPPER]);
    hold_write();
    settle();
    lr_ms(60u);
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 145u);
    CHECK_EQ(kept().n, 1u);
    CHECK_STR_EQ(kept().rec[0].file, "KST00001.KST");
    page_leave();
    lr.len = 0u;
    lr.armed = true;
    servo_screen_set_armed(true);
    lr_hold_start();
    CHECK(servo_screen_limit_running());
    lr_run_out();
    CHECK(strstr(lr.report, "Result:         PASS\n") != NULL);
    CHECK_EQ(kept().n, 1u);
    CHECK_STR_EQ(kept().rec[0].file, "KST00001.KST");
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
    CHECK_EQ(g_flash.n, 48u);           /* the label's closed one */
    /* A run that passes leaves the list as the flash has it: the same servo
     * closed: no write. */
    const uint32_t seq = kept().seq;
    lr.len = 0u;
    lr.armed = true;
    servo_screen_set_armed(true);
    lr_hold_start();
    CHECK(servo_screen_limit_running());
    lr_run_out();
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

/** @brief A run that fails after its write is read back. */
static void fails_read_back(bool first)
{
    CHECK(to_a_write(first));
    uint16_t left = 0u;
    for (int i = 0; i < 5000 && left != servo(KST_F_LEFT_ANGLE); ++i) {
        lr_ms(1u);
        const servo_orig_list_t l = kept();
        left = l.n != 0u ? l.rec[l.n - 1u].left[0] : 0u;
    }
    CHECK_EQ(left, servo(KST_F_LEFT_ANGLE));
    stop_run();
}

/** @brief The registers of the servo on the port taken off it, and another
 *         servo of the model plugged in.  @param to what it holds
 *  @param was receives what the one before held */
static void swap(const uint8_t *to, uint8_t *was)
{
    memcpy(was, g_rig.sim.reg, sizeof(g_rig.sim.reg));
    memcpy(g_rig.sim.reg, to, sizeof(g_rig.sim.reg));
}

/* A run fails on servo A.  Its twin B, one end at A's value by right, comes
 * onto the KST page straight after, with A read there before or not: RESTORE
 * offers B nothing, and A its own values after it. */
TEST_CASE(restore_offers_a_twin_nothing)
{
    for (int first = 0; first < 2; ++first) {
        bench();
        fails_read_back(true);
        CHECK_EQ(kept().n, 1u);
        if (first != 0) {
            page_open();
            CHECK(kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
            page_leave();
        }
        uint8_t a[sizeof(g_rig.sim.reg)], b[sizeof(g_rig.sim.reg)];
        memcpy(a, g_rig.sim.reg, sizeof(a));
        set_reg(KST_F_RIGHT_ANGLE, 120u);
        set_reg(KST_F_LEFT_ANGLE, (uint16_t)(servo(KST_F_LEFT_ANGLE) + 1u));
        page_open();
        CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
        page_leave();
        swap(a, b);
        page_open();
        restore();
        CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
        CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 150u);
        CHECK_EQ(kept().n, 0u);
        page_leave();
    }
}

/* Servo A after a failed run that wrote the pulses and an end.  Its twin at
 * the originals but for the same pulses is read and changes nothing: A fits
 * its record still, also after its next failed run. */
TEST_CASE(a_twin_that_is_read_leaves_the_record)
{
    bench();
    fails_read_back(true);
    CHECK(servo(KST_F_LEFT_ANGLE) != 150u);
    const servo_orig_list_t was = kept();
    CHECK_EQ(was.n, 1u);
    uint8_t a[sizeof(g_rig.sim.reg)], b[sizeof(g_rig.sim.reg)];
    memcpy(a, g_rig.sim.reg, sizeof(a));
    set_reg(KST_F_LEFT_ANGLE, 150u);
    set_reg(KST_F_RIGHT_ANGLE, 150u);
    page_open();
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    page_leave();
    CHECK_EQ(memcmp(kept().rec[0].left, was.rec[0].left,
                    sizeof(was.rec[0].left)), 0);
    swap(a, b);
    CHECK(to_a_write(false));
    stop_run();
    CHECK_EQ(kept().n, 1u);
    CHECK_EQ(kept().rec[0].value[0], 150u);
    CHECK_EQ(kept().rec[0].value[1], 150u);
    CHECK_EQ(kept().rec[0].value[SERVO_ORIG_F_LOWER], 1125u);
    page_open();
    restore();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_RIGHT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_PULSE_LOWER), 1125u);
    CHECK_EQ(kept().n, 0u);
    page_leave();
}

/* One end changed on another programmer after a failed run, then a run that
 * fails: the other end's leftover is no original.  No RESTORE, and the card
 * names the file of the first run in its place. */
TEST_CASE(a_leftover_is_not_offered)
{
    bench();
    fails_read_back(true);
    const uint16_t left = servo(KST_F_LEFT_ANGLE);
    CHECK(left != 150u);
    set_reg(KST_F_RIGHT_ANGLE, 140u);
    fails_read_back(false);
    const servo_orig_list_t l = kept();
    CHECK_EQ(l.n, 2u);
    CHECK_EQ(l.rec[1].value[0], left);
    CHECK((l.rec[1].doubt & 1u) != 0u);
    char no[64];
    (void)snprintf(no, sizeof(no), TR(SV_LIM_RESTORE), TR(SVH_KST));
    CHECK(lr_card_line(TR(SOR_DOUBT)));
    CHECK(!lr_card_line(no));
    page_open();
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    page_leave();
}

/* RESTORE is cut between two registers of the pulses and the panel restarts:
 * its record tells the servo, and RESTORE goes on. */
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
    for (int i = 0; i < 4000 && l.n == 1u && !l.rec[0].by_hand; ++i) {
        lr_ms(1u);
        l = kept();
    }
    CHECK(l.n == 1u && l.rec[0].by_hand);
    CHECK_EQ(l.rec[0].sent[SERVO_ORIG_F_UPPER], 2625u);
    uint8_t then[2][SERVO_ORIG_BYTES];
    memcpy(then, g_mem, sizeof(then));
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
    restore();
    CHECK_EQ(servo(KST_F_LEFT_ANGLE), 150u);
    CHECK_EQ(servo(KST_F_PULSE_UPPER), 2625u);
    CHECK_EQ(kept().n, 0u);
    page_leave();
}

/* Two alike without a card, the same ends before and other pulses: the line
 * names both, and what it names, typed on the page, is the way out. */
TEST_CASE(two_alike_without_a_file_are_told_by_their_pulses)
{
    bench();
    CHECK(to_a_write(true));
    stop_run();
    servo_orig_list_t l = kept();
    CHECK_EQ(l.n, 1u);
    l.rec[0].file[0] = '\0';
    l.rec[1] = l.rec[0];
    l.rec[1].value[SERVO_ORIG_F_LOWER] = 1127u;     /* 901.6us */
    l.rec[1].value[SERVO_ORIG_F_UPPER] = 2500u;
    l.n = 2u;
    ++l.seq;
    (void)servo_orig_put(&l, g_mem[0]);
    servo_orig_keep_start(g_mem, NULL, 0u);
    page_open();
    CHECK(!kst_prog_restore_offered(M, KST_PROG_FROM_RUN));
    CHECK(ui_router_alert() != NULL
          && strcmp(ui_router_alert(),
                    "WRITE ITS VALUES: 150/150 900-2100us OR "
                    "150/150 902-2000us") == 0);
    char how[96];
    servo_orig_keep_how(how, sizeof(how), true);
    CHECK_STR_EQ(how, "ON THE KST PAGE: LOAD OR SET THEM, WRITE. THEN START");
    for (int lang = 0; lang < 2; ++lang) {
        char t[96];
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        CHECK(servo_orig_keep_two(t, sizeof(t)));
        CHECK(gfx_text_width(UI_FONT_LABEL, t, 1) <= 600);
        servo_orig_keep_how(t, sizeof(t), false);
        CHECK(gfx_text_width(UI_FONT_LABEL, t, 1) <= 600);
    }
    ui_text_set_language(UI_LANG_EN);
    /* 902.0us, as the line names it, is one count beside the servo's own. */
    uint16_t lo = 0u;
    CHECK(kst_field_raw_from_display(KST_F_PULSE_LOWER, 9020, &lo));
    CHECK_EQ(lo, 1128u);
    edit(KST_F_LEFT_ANGLE, 150u);
    edit(KST_F_RIGHT_ANGLE, 150u);
    hold_write();
    settle();
    lr_ms(60u);
    CHECK_EQ(kept().n, 2u);             /* the pulses are a run's still */
    edit(KST_F_PULSE_LOWER, lo);
    edit(KST_F_PULSE_UPPER, 2500u);
    hold_write();
    settle();
    lr_ms(60u);
    CHECK_EQ(kept().n, 1u);
    CHECK_EQ(kept().rec[0].value[SERVO_ORIG_F_UPPER], 2625u);
    page_leave();
}

int main(void)
{
    RUN(restore_after_failed_runs_gives_the_first_values);
    RUN(a_restart_inside_a_run_keeps_the_originals);
    RUN(a_value_set_by_hand_stays_at_restore);
    RUN(two_alike_find_their_way_from_the_refusal_to_a_pass);
    RUN(the_flash_is_written_after_the_run);
    RUN(the_two_copies_take_turns);
    RUN(a_write_cut_in_the_middle_is_restored);
    RUN(restore_offers_a_twin_nothing);
    RUN(a_twin_that_is_read_leaves_the_record);
    RUN(a_leftover_is_not_offered);
    RUN(a_restore_cut_in_the_middle_goes_on);
    RUN(two_alike_without_a_file_are_told_by_their_pulses);
    return test_summary("kst_panel_orig");
}
