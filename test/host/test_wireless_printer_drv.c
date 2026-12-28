/**
 * @file
 * @brief SETUP > WIRELESS > PRINTER's printer files
 *        (wireless_printer_drv.c, wireless_printer.c, wl_search.c): the
 *        Driver row's value for a file in force on the card or built in,
 *        a refused card file and an id no file loads; the driver list in
 *        its order, its pick into `prn_drv`, its notices and RESCAN FILES,
 *        its 8 rows with RESCAN FILES last; the refusals while a job, a
 *        scan or an update runs; SEARCH fed by the controller's scan over
 *        an index naming each printer's file, BIND keeping that file in
 *        `prn_drv`, and NO PRINTER FILE MATCHES with the devices heard;
 *        the Roll row's list for a file of `roll source fixed`.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "settings_rig.h"
#include "wl_bind_rig.h"

#include "print_ctl.h"
#include "print_rig.h"
#include "prn_fixture.h"
#include "prn_index.h"
#include "wireless_printer.h"
#include "../../shared/label/print_ctl_test.h"
#include "../../shared/ui/wireless/wireless_printer_test.h"

/** @brief Fail the case and return when @p c is false. */
#define REQUIRE(c)                                                         \
    do {                                                                   \
        if (!(c)) {                                                        \
            T_FAIL("required: %s", #c);                                    \
            return;                                                        \
        }                                                                  \
    } while (0)

/** @brief The bound printer. @{ */
#define ADDR_A "A4:93:40:30:FA:71 P"
#define NAME_A "T0205C2608247368"
/** @} */

/** @brief The controller's rig, too big for a stack frame. */
static pr_rig_t s_r;
/** @brief The T50M Pro text of record and its length. */
static char s_txt[PRN_FILE_MAX + 1u];
static size_t s_n;
/** @brief A changed copy. */
static char s_out[PRN_FILE_MAX + 2u];
/** @brief The parse scratch. */
static prn_spec_t s_scratch;
/** @brief The index the cases fill. */
static prn_index_t s_x;
/** @brief RESCAN FILES asked. */
static int s_rescans;
/** @brief What the fake rescan answers. */
static bool s_rescan_ok;

/** @brief The panel's rescan, counted. @return s_rescan_ok. */
static bool fake_rescan(void)
{
    ++s_rescans;
    return s_rescan_ok;
}

/**
 * @brief The T50M Pro text with its `id`, `name`, `version` and `match`
 *        lines replaced.
 * @return the length of s_out
 */
static size_t variant(const char *id, const char *name, unsigned version,
                      const char *match)
{
    size_t o = 0u;
    const char *p = s_txt;
    const char *end = s_txt + s_n;
    bool matched = false;
    while (p < end) {
        const char *lf = memchr(p, '\n', (size_t)(end - p));
        const size_t len = lf != NULL ? (size_t)(lf - p) : (size_t)(end - p);
        char line[160];
        int k = -1;
        if (len >= 3u && strncmp(p, "id ", 3u) == 0) {
            k = snprintf(line, sizeof(line), "id %s\n", id);
        } else if (len >= 5u && strncmp(p, "name ", 5u) == 0) {
            k = snprintf(line, sizeof(line), "name %s\n", name);
        } else if (len >= 8u && strncmp(p, "version ", 8u) == 0) {
            k = snprintf(line, sizeof(line), "version %u\n", version);
        } else if (match != NULL && len >= 6u
                   && strncmp(p, "match ", 6u) == 0) {
            k = matched ? 0 : snprintf(line, sizeof(line), "%s", match);
            matched = true;
        }
        if (k < 0) {
            memcpy(s_out + o, p, len);
            o += len;
            s_out[o++] = '\n';
        } else {
            memcpy(s_out + o, line, (size_t)k);
            o += (size_t)k;
        }
        p += len + 1u;
    }
    return o;
}

/** @brief Add a card file built by variant(). @return its entry. */
static int add_card(const char *id, const char *name, unsigned version,
                    const char *match)
{
    char file[PRN_INDEX_FILE];
    snprintf(file, sizeof(file), "%s.prn", id);
    const size_t n = variant(id, name, version, match);
    return prn_index_add(&s_x, file, s_out, n, false, &s_scratch);
}

/** @brief The index with the built-in files, shown to the frame task. */
static void fresh_index(void)
{
    prn_index_clear(&s_x);
    (void)prn_index_add_builtins(&s_x, &s_scratch);
}

/** @brief The bench ARMED or SAFE, on the router's status. */
static void set_armed(bool armed)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof st);
    st.armed = armed;
    ui_router_set_status(&st);
}

/** @brief The requests the screen posted, dropped. */
static void drain(void)
{
    print_req_t q;
    while (print_ctl_take(&q)) {
    }
}

/** @brief The view @p v kept with a rev of its own, and a frame's tick. */
static void show(const print_view_t *v)
{
    static uint32_t rev;
    print_view_t c = *v;
    c.rev = ++rev;
    print_ctl_show(&c);
    wireless_printer_tick();
    ui_router_tick(0.02f);
}

/** @brief A view of the printer bound, idle, the T50M Pro file in force. */
static print_view_t idle_view(void)
{
    print_view_t v;
    memset(&v, 0, sizeof v);
    v.bound = true;
    v.left = -1;
    v.has_file = true;
    snprintf(v.drv, sizeof v.drv, "supvan-t50m-pro");
    snprintf(v.addr, sizeof v.addr, "%s", ADDR_A);
    snprintf(v.name, sizeof v.name, "%s", NAME_A);
    snprintf(v.printer, sizeof v.printer, "%s", NAME_A);
    return v;
}

/** @brief SETUP > WIRELESS opened on PRINTER, SAFE, English, ADDR_A
 *         bound or none, `prn_drv` its default, the index shown. */
static void open_printer(bool bound)
{
    fresh_hub();
    ui_text_set_language(UI_LANG_EN);
    set_armed(false);
    print_ctl_reset();
    wireless_printer_reset();
    wireless_printer_set_rescan(fake_rescan);
    s_rescans = 0;
    s_rescan_ok = true;
    settings_set_text(SET_TEXT_PRN_ADDR, bound ? ADDR_A : "");
    settings_set_text(SET_TEXT_PRN_NAME, bound ? NAME_A : "");
    settings_set_text(SET_TEXT_PRN_DRV, "supvan-t50m-pro");
    settings_set_text(SET_TEXT_PRN_ROLL, "");
    prn_index_show(&s_x);
    open_category(SET_CAT_WIRELESS);
    tap(entry_x(WL_ENTRY_PRINTER), entry_y(WL_ENTRY_PRINTER));
    drain();
    wireless_printer_tick();
    ui_router_set_alert("");
}

/** @brief The Driver list's rows, as a tap opens it. */
static int list_rows(void)
{
    return wireless_printer_drv_row.choices();
}

/** @brief Row @p i of the Driver list. */
static const char *list_row(int i)
{
    return wireless_printer_drv_row.choice(i);
}

TEST_CASE(the_entry_holds_nine_rows_with_driver_third)
{
    REQUIRE(prn_load_t50m(&s_scratch, s_txt, &s_n));
    fresh_index();
    open_printer(true);
    wl_row_t rows[WL_ENTRY_ROWS_MAX];
    CHECK_EQ(wireless_pane_rows(WL_ENTRY_PRINTER, rows, WL_ENTRY_ROWS_MAX),
             9);
    CHECK(rows[2].custom == &wireless_printer_drv_row);
    CHECK(rows[5].custom == &wireless_printer_roll_row);
    CHECK(rows[8].custom == &wireless_printer_test_row);
    CHECK_STR_EQ(wbr_value(&wireless_printer_drv_row),
                 "T50M PRO V1 BUILT IN");
    CHECK_STR_EQ(settings_text_default(SET_TEXT_PRN_DRV), "supvan-t50m-pro");
    CHECK_STR_EQ(settings_text_default(SET_TEXT_PRN_ROLL), "");
}

TEST_CASE(the_driver_row_names_the_file_in_force_or_its_absence)
{
    fresh_index();
    open_printer(true);
    /* A card file of version 2: CARD V2. */
    (void)add_card("supvan-t50m-pro", "T50M Pro", 2u, NULL);
    prn_index_show(&s_x);
    CHECK_STR_EQ(wbr_value(&wireless_printer_drv_row), "T50M PRO V2 CARD");
    /* An id no file loads. */
    settings_set_text(SET_TEXT_PRN_DRV, "niimbot-b1");
    CHECK_STR_EQ(wbr_value(&wireless_printer_drv_row), "NO PRINTER FILE: SEE UPDATES");
    /* Its card file refused: the code and the line. */
    size_t n = variant("niimbot-b1", "NIIMBOT B1", 2u, NULL);
    char *mtu = strstr(s_out, "mtu_min ");
    REQUIRE(mtu != NULL);
    memcpy(mtu, "mtu_min 999", 11u);
    unsigned line = 1u;
    for (const char *q = s_out; q < mtu; ++q) {
        line += *q == '\n' ? 1u : 0u;
    }
    REQUIRE(prn_index_add(&s_x, "niimbot-b1.prn", s_out, n, false,
                          &s_scratch) >= 0);
    prn_index_show(&s_x);
    char want[48];
    snprintf(want, sizeof want, "FILE ERROR E07 LINE %u", line);
    CHECK_STR_EQ(wbr_value(&wireless_printer_drv_row), want);
    /* German. */
    ui_text_set_language(UI_LANG_DE);
    snprintf(want, sizeof want, "DATEIFEHLER E07 ZEILE %u", line);
    CHECK_STR_EQ(wbr_value(&wireless_printer_drv_row), want);
    settings_set_text(SET_TEXT_PRN_DRV, "supvan-t50m-pro");
    CHECK_STR_EQ(wbr_value(&wireless_printer_drv_row), "T50M PRO V2 KARTE");
    ui_text_set_language(UI_LANG_EN);
    /* A name of 23 characters shows its first 10. */
    (void)add_card("long-name", "abcdefghijklmnopqrstuvw", 3u, NULL);
    prn_index_show(&s_x);
    settings_set_text(SET_TEXT_PRN_DRV, "long-name");
    CHECK_STR_EQ(wbr_value(&wireless_printer_drv_row), "ABCDEFGHIJ V3 CARD");
}

TEST_CASE(the_driver_list_orders_its_rows_and_a_pick_takes_a_file)
{
    fresh_index();
    const int b1 = add_card("niimbot-b1", "Niimbot B1", 2u,
                            "match name T02\n");
    REQUIRE(b1 > 0);
    (void)prn_index_add(&s_x, "bad.prn", "x", 1u, false, &s_scratch);
    (void)add_card("supvan-t50m-pro", "T50M PRO", 1u, NULL);
    s_x.over = 2u;
    open_printer(true);
    /* The bound printer's name starts with T02: the Niimbot file scores 2,
     * the T50M Pro's OUI 4, so the T50M Pro comes first. */
    REQUIRE(list_rows() == 6);
    CHECK_STR_EQ(list_row(0), "T50M PRO V1 BUILT IN");
    CHECK_STR_EQ(list_row(1), "NIIMBOT B1 V2 CARD");
    CHECK_STR_EQ(list_row(2), "bad E05 LINE 1");
    CHECK_STR_EQ(list_row(3), "T50M P V1 UNUSED");
    CHECK_STR_EQ(list_row(4), "E31: 2 NOT READ");
    CHECK_STR_EQ(list_row(5), "RESCAN FILES");
    CHECK_STR_EQ(list_row(6), "");
    CHECK_EQ(wireless_printer_drv_row.chosen(), 0);
    /* A printer the Niimbot file matches better comes first. */
    settings_set_text(SET_TEXT_PRN_ADDR, "C0:01:02:03:04:05 P");
    REQUIRE(list_rows() == 6);
    CHECK_STR_EQ(list_row(0), "NIIMBOT B1 V2 CARD");
    CHECK_STR_EQ(list_row(1), "T50M PRO V1 BUILT IN");
    CHECK_EQ(wireless_printer_drv_row.chosen(), 1);
    /* The pick: prn_drv and a save. */
    wireless_printer_drv_row.pick(0);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_DRV), "niimbot-b1");
    CHECK(settings_save_asked());
    CHECK_EQ(wireless_printer_drv_row.chosen(), 0);
    CHECK_STR_EQ(wbr_value(&wireless_printer_drv_row), "NIIMBOT B1 V2 CARD");
    /* The other rows: their notices on the band, prn_drv kept. */
    wireless_printer_drv_row.pick(2);
    CHECK_STR_EQ(wbr_band(), "bad.prn: FILE ERROR E05 LINE 1");
    wireless_printer_drv_row.pick(3);
    CHECK_STR_EQ(wbr_band(), ui_tr(TX_PRN_DRV_SHADOWED));
    wireless_printer_drv_row.pick(4);
    CHECK_STR_EQ(wbr_band(), ui_tr(TX_PRN_DRV_MANY_NOTE));
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_DRV), "niimbot-b1");
    /* RESCAN FILES: the panel's rescan; refused: the band says so. */
    wireless_printer_drv_row.pick(5);
    CHECK_EQ(s_rescans, 1);
    ui_router_set_alert("");
    s_rescan_ok = false;
    wireless_printer_drv_row.pick(5);
    CHECK_EQ(s_rescans, 2);
    CHECK_STR_EQ(wbr_band(), ui_tr(TX_PRN_DRV_RESCAN_BUSY));
    wireless_printer_set_rescan(NULL);
    ui_router_set_alert("");
    wireless_printer_drv_row.pick(5);
    CHECK_STR_EQ(wbr_band(), ui_tr(TX_PRN_DRV_RESCAN_BUSY));
    /* Out of range: nothing. */
    wireless_printer_drv_row.pick(-1);
    wireless_printer_drv_row.pick(9);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_DRV), "niimbot-b1");
}

TEST_CASE(a_pick_and_rescan_are_refused_during_a_job_a_scan_and_an_update)
{
    fresh_index();
    (void)add_card("niimbot-b1", "NIIMBOT B1", 2u, "match name B1-\n");
    open_printer(true);
    print_view_t v = idle_view();
    v.kind = PRINT_REQ_LABEL;
    v.phase = PRINT_SENDING;
    v.jobs = 1u;
    show(&v);
    REQUIRE(list_rows() == 3);
    wireless_printer_drv_row.pick(1);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_DRV), "supvan-t50m-pro");
    CHECK_STR_EQ(wbr_band(), ui_tr(TX_PRN_DRV_BUSY));
    wireless_printer_drv_row.pick(2);
    CHECK_EQ(s_rescans, 0);
    v = idle_view();
    v.scanning = true;
    show(&v);
    ui_router_set_alert("");
    wireless_printer_drv_row.pick(1);
    CHECK_STR_EQ(wbr_band(), ui_tr(TX_PRN_DRV_BUSY));
    v = idle_view();
    v.update = true;
    show(&v);
    ui_router_set_alert("");
    wireless_printer_drv_row.pick(1);
    CHECK_STR_EQ(wbr_band(), ui_tr(TX_PRN_BIND_UPD));
    wireless_printer_drv_row.pick(2);
    CHECK_EQ(s_rescans, 0);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_DRV), "supvan-t50m-pro");
    /* Idle again: taken. */
    v = idle_view();
    show(&v);
    wireless_printer_drv_row.pick(1);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_DRV), "niimbot-b1");
}

TEST_CASE(a_list_longer_than_8_rows_keeps_rescan_files_last)
{
    fresh_index();
    for (unsigned i = 0u; i < PRN_INDEX_CARD; ++i) {
        char id[PRN_ID_MAX + 1u];
        snprintf(id, sizeof id, "printer-%02u", i);
        (void)add_card(id, "P", 1u, NULL);
    }
    open_printer(true);
    CHECK_EQ(list_rows(), UI_SL_CHOICES_MAX);
    CHECK_STR_EQ(list_row(0), "T50M PRO V1 BUILT IN");
    CHECK_STR_EQ(list_row(UI_SL_CHOICES_MAX - 1), "RESCAN FILES");
    wireless_printer_drv_row.pick(UI_SL_CHOICES_MAX - 1);
    CHECK_EQ(s_rescans, 1);
}

TEST_CASE(search_names_each_printers_file_and_bind_keeps_it)
{
    fresh_index();
    const int b1 = add_card("niimbot-b1", "NIIMBOT B1", 2u,
                            "match name B1-\n");
    open_printer(false);
    pr_rig_t *r = &s_r;
    pr_init(r);
    print_ctl_bind(&r->c, "", "", r->now);
    print_ctl_index(&r->c, &s_x);
    tap(entry_x(WL_ENTRY_PRINTER), entry_y(WL_ENTRY_PRINTER));
    int x, y;
    wbr_row_mid(WL_ENTRY_PRINTER, &wireless_printer_scan_row, &x, &y);
    tap(x, y);
    print_req_t q;
    REQUIRE(print_ctl_take(&q));
    CHECK(print_ctl_request(&r->c, &q, r->now));
    for (int k = 0; k < 5; ++k) {
        pr_ms(r);
    }
    pr_adv(r, ADDR_A, NAME_A, -55);
    pr_adv(r, "C0:01:02:03:04:05 P", "B1-1234", -60);
    pr_adv(r, "11:22:33:44:55:66 P", "OTHER", -40);
    for (int k = 0; k < 10100; ++k) {
        pr_ms(r);
    }
    print_view_t v;
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.found_n, 2u);
    CHECK_EQ(v.heard, 1u);
    CHECK_STR_EQ(v.found[0].drv, "supvan-t50m-pro");
    CHECK_STR_EQ(v.found[1].drv, "niimbot-b1");
    CHECK_STR_EQ(v.found[1].drv_name, "NIIMBOT B1");
    CHECK(b1 > 0);
    show(&v);
    wls_view_t w;
    wl_search_view(&w);
    CHECK_STR_EQ(w.found[0].file, "T50M PRO");
    CHECK_STR_EQ(w.found[1].file, "NIIMBOT B1");
    CHECK_EQ(w.hidden, 1u);
    char line[96];
    CHECK_STR_EQ(wl_search_dev_line(&w.found[1], line, sizeof line),
                 "B1-1234  NIIMBOT B1  -60dBm");
    /* BIND of the Niimbot: its address, its name and its file. */
    gfx_rect_t row;
    REQUIRE(wbr_found(1, &row));
    tap(row.x + row.w / 2, row.y + row.h / 2);
    REQUIRE(wl_search_asking());
    const gfx_rect_t b = wbr_part(WLS_PART_BIND);
    tap(b.x + b.w / 2, b.y + b.h / 2);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_ADDR), "C0:01:02:03:04:05 P");
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_DRV), "niimbot-b1");
    /* A scan with no index lists by the driver's lines and names no file:
     * BIND keeps prn_drv. */
    print_ctl_index(&r->c, NULL);
    CHECK(pr_ask(r, PRINT_REQ_SCAN, NULL, NULL));
    for (int k = 0; k < 5; ++k) {
        pr_ms(r);
    }
    pr_adv(r, "A4:93:40:00:00:01 P", "T0205C2600000001", -50);
    for (int k = 0; k < 10100; ++k) {
        pr_ms(r);
    }
    print_ctl_view_of(&r->c, &v);
    CHECK_EQ(v.found_n, 1u);
    CHECK_STR_EQ(v.found[0].drv, "");
    CHECK_EQ(v.heard, 0u);
}

TEST_CASE(a_scan_that_matches_nothing_says_no_printer_file_matches)
{
    fresh_index();
    open_printer(false);
    print_view_t v = idle_view();
    v.bound = false;
    v.scan_done = true;
    v.heard = 2u;
    show(&v);
    int x, y;
    wbr_row_mid(WL_ENTRY_PRINTER, &wireless_printer_bind_row, &x, &y);
    tap(x, y);
    show(&v);
    CHECK_STR_EQ(wbr_state(), "NO PRINTER FILE FITS (2 HEARD): SEE UPDATES");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(wbr_state(), "KEINE DRUCKERDATEI PASST (2 GEHÖRT): SIEHE UPDATES");
    ui_text_set_language(UI_LANG_EN);
    /* Nothing heard: NONE FOUND as for every device. */
    v.heard = 0u;
    show(&v);
    CHECK_STR_EQ(wbr_state(), ui_tr(TX_DIAL_SCAN_NONE));
}

TEST_CASE(a_file_of_fixed_rolls_lists_them_and_a_pick_keeps_one)
{
    fresh_index();
    open_printer(true);
    print_view_t v = idle_view();
    show(&v);
    /* A file that reads its roll: no list. */
    CHECK_EQ(wireless_printer_roll_row.choices(), 0);
    v.roll_fixed = true;
    v.nroll = 2u;
    v.rolls[0] = (prn_roll_t){ 40u, 30u, 3u };
    v.rolls[1] = (prn_roll_t){ 50u, 30u, 2u };
    v.roll_pick = 0u;
    show(&v);
    REQUIRE(wireless_printer_roll_row.choices() == 2);
    CHECK_STR_EQ(wireless_printer_roll_row.choice(0), "40x30mm GAP 3mm");
    CHECK_STR_EQ(wireless_printer_roll_row.choice(1), "50x30mm GAP 2mm");
    CHECK_EQ(wireless_printer_roll_row.chosen(), 0);
    CHECK_STR_EQ(wbr_value(&wireless_printer_roll_row), "40x30mm GAP 3mm");
    /* The roll picked, not the one the last job read. */
    v.w_mm = 40u;
    v.h_mm = 30u;
    v.gap_mm = 3u;
    v.roll_pick = 1u;
    show(&v);
    CHECK_STR_EQ(wbr_value(&wireless_printer_roll_row), "50x30mm GAP 2mm");
    v.roll_pick = 0u;
    show(&v);
    wireless_printer_roll_row.pick(1);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_ROLL), "50x30");
    uint8_t w = 0u, h = 0u;
    wireless_printer_roll_of(&w, &h);
    CHECK_EQ(w, 50u);
    CHECK_EQ(h, 30u);
    /* Refused while a job runs; out of range nothing. */
    v.kind = PRINT_REQ_LABEL;
    v.phase = PRINT_SENDING;
    v.jobs = 1u;
    show(&v);
    wireless_printer_roll_row.pick(0);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_ROLL), "50x30");
    CHECK_STR_EQ(wbr_band(), ui_tr(TX_PRN_DRV_BUSY));
    wireless_printer_roll_row.pick(2);
    CHECK_STR_EQ(settings_text(SET_TEXT_PRN_ROLL), "50x30");
    /* A setting that names no roll. */
    settings_set_text(SET_TEXT_PRN_ROLL, "wide");
    wireless_printer_roll_of(&w, &h);
    CHECK_EQ(w, 0u);
    CHECK_EQ(h, 0u);
    settings_set_text(SET_TEXT_PRN_ROLL, "300x30");
    wireless_printer_roll_of(&w, &h);
    CHECK_EQ(w, 0u);
}

int main(void)
{
    RUN(the_entry_holds_nine_rows_with_driver_third);
    RUN(the_driver_row_names_the_file_in_force_or_its_absence);
    RUN(the_driver_list_orders_its_rows_and_a_pick_takes_a_file);
    RUN(a_pick_and_rescan_are_refused_during_a_job_a_scan_and_an_update);
    RUN(a_list_longer_than_8_rows_keeps_rescan_files_last);
    RUN(search_names_each_printers_file_and_bind_keeps_it);
    RUN(a_scan_that_matches_nothing_says_no_printer_file_matches);
    RUN(a_file_of_fixed_rolls_lists_them_and_a_pick_keeps_one);
    return test_summary("wireless_printer_drv");
}
