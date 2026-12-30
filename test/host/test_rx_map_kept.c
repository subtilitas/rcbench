/**
 * @file
 * @brief The receiver map as the settings keep it: a restart, a settings file
 *        and a DISCARD meet a binding that is not the one the map was saved
 *        with, and every output keeps its own receiver channel or has none.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_map_rig.h"

#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "settings_file.h"

/** @brief What the panel's flash holds, one value a key. */
static float g_flash[SETTING_COUNT];
static bool  g_flash_has[SETTING_COUNT];
/** @brief The power goes after this many keys of a save; -1 never. */
static int   g_cut = -1;

static bool flash_load(float *values, int count)
{
    bool any = false;
    for (int i = 0; i < count; ++i) {
        if (g_flash_has[i]) {
            values[i] = g_flash[i];
            any = true;
        }
    }
    return any;
}

/** @brief The key the flash refuses; -1 none. */
static int   g_refused = -1;

/** @brief One key after the other in the settings' order, as nvs_save(): none
 *         of the receiver map's after one that was refused. */
static bool flash_save(const float *values, int count)
{
    bool wrote = true;
    for (int i = 0; i < count; ++i) {
        if (g_cut >= 0 && i >= g_cut) {
            return false;
        }
        if (i == g_refused || (!wrote && i >= (int)SET_RXP_SUM
                               && i <= (int)SET_RXP_SUM_END)) {
            wrote = false;
            continue;
        }
        g_flash[i] = values[i];
        g_flash_has[i] = true;
    }
    return wrote;
}

static const settings_store_t k_flash = { flash_load, flash_save, NULL, NULL };

/** @brief J2's outputs in @p bound (bit n, J2-n+1) as SERVO PWM. */
static outbind_t j2(unsigned bound)
{
    uint8_t pin[4] = { 0u };
    unsigned n = 0u;
    for (unsigned i = 0u; i < 4u; ++i) {
        if ((bound >> i & 1u) != 0u) {
            pin[n++] = k_j2[i];
        }
    }
    return servos(RBMOD, pin, n);
}

static bool armed_always(void) { return true; }

/** @brief The panel starts on what its flash holds. */
static void restart(void)
{
    g_cut = -1;
    rxp_map_reset();
    settings_init();
    rxp_map_publish();
}

/** @brief A bench whose panel keeps its settings, the map of @p bound saved. */
static void kept_bench(unsigned bound)
{
    memset(g_flash_has, 0, sizeof(g_flash_has));
    g_cut = -1;
    settings_set_observer(rxp_map_settings_changed);
    settings_set_store(&k_flash);
    settings_init();
    four(OUTBIND_RBMOD_V2);
    const outbind_t b = j2(bound);
    reads(&b);
    CHECK(settings_save());
    ui_router_set_alert(NULL);
}

static void kept_done(void)
{
    settings_set_observer(NULL);
    settings_set_store(NULL);
    settings_init();
    rxp_map_reset();
}

/** @brief The outputs of @p bound follow their own channel, those of @p none
 *         no channel. */
static void own_or_none(unsigned bound, unsigned none, const char *what)
{
    for (unsigned n = 1u; n <= 4u; ++n) {
        const unsigned bit = 1u << (n - 1u);
        const uint16_t want = (bound & bit) == 0u ? 0xFFFFu
                              : (none & bit) != 0u ? 0u : own(n);
        const uint16_t got = follows(k_j2[n - 1u]);
        if (got != want) {
            T_FAIL("%s: J2-%u follows 0x%X, want 0x%X", what, n, got, want);
        }
    }
}

/* One of the two saves landed: the panel saved the map of @p saved, the IOmcu
 * comes up with @p bound. */
TEST_CASE(a_start_on_another_binding_leaves_every_output_its_own_channel)
{
    for (unsigned saved = 0u; saved < 16u; ++saved) {
        for (unsigned bound = 0u; bound < 16u; ++bound) {
            char what[40];
            (void)snprintf(what, sizeof(what), "saved %X, bound %X", saved,
                           bound);
            kept_bench(saved);
            restart();
            const outbind_t b = j2(bound);
            reads(&b);
            own_or_none(bound, bound & ~saved, what);
            CHECK_EQ(ui_router_alert() != NULL, (saved & ~bound) != 0u);
        }
    }
    kept_done();
}

/* DISCARD after a save that failed: the map of the binding before. */
TEST_CASE(a_discard_leaves_every_output_its_own_channel)
{
    kept_bench(0xFu);
    const outbind_t less = j2(0x7u);
    reads(&less);
    own_or_none(0x7u, 0u, "unbound");
    g_cut = 0;
    CHECK(!settings_save());
    g_cut = -1;
    (void)settings_discard();
    rxp_ui_feed(NULL);
    own_or_none(0x7u, 0u, "discarded");
    kept_done();
}

/** @brief The settings file of the map now, and LOAD SETTINGS of @p l. */
static char g_file[SF_FILE_MAX];

static void file_save(void)
{
    CHECK(settings_save());
    const size_t n = sf_format(g_file, sizeof(g_file), "0", "");
    CHECK(n > 0u && n < sizeof(g_file));
}

static void file_load(void)
{
    static sf_load_t l;
    CHECK_EQ(sf_parse(g_file, strlen(g_file), &l, NULL), SF_OK);
    (void)sf_apply(&l);
}

TEST_CASE(a_file_of_another_binding_leaves_every_output_its_own_channel)
{
    for (unsigned saved = 1u; saved < 16u; ++saved) {
        for (unsigned bound = 1u; bound < 16u; ++bound) {
            char what[40];
            (void)snprintf(what, sizeof(what), "file %X, bound %X", saved,
                           bound);
            kept_bench(saved);
            file_save();
            const outbind_t b = j2(bound);
            reads(&b);
            file_load();
            rxp_ui_feed(NULL);
            own_or_none(bound, bound & ~saved, what);
        }
    }
    kept_done();
}

/** @brief The panel's flash as an older image leaves it: no key it does not
 *         know, or, @p again, the ones a newer image wrote before it. */
static void older_wrote(bool again)
{
    for (int i = (int)SET_RXP_SUM; i <= (int)SET_RXP_SUM_END; ++i) {
        if (!again && (i < (int)SET_RXP_MAP0 || i > (int)SET_RXP_MAP15)) {
            g_flash_has[i] = false;
        }
    }
}

/** @brief The file of an older image: the channels of all four outputs. */
static void older_file(void)
{
    (void)snprintf(g_file, sizeof(g_file), "%s",
                   "rcbench settings, format 1\nrxp_map0 = 260\n"
                   "rxp_map1 = 3\nrxp_map2 = 258\nrxp_map3 = 1\nend\n");
}

/* An older image's settings and files: each entry on its channel, as there. */
TEST_CASE(an_older_images_map_keeps_its_channels)
{
    for (unsigned way = 0u; way < 2u; ++way) {
        kept_bench(0xFu);
        if (way == 0u) {
            older_wrote(false);
        } else {
            older_file();
            for (unsigned k = 0u; k < 4u; ++k) {
                CHECK(rxp_map_set(k, 9u));
            }
            file_load();
            rxp_ui_feed(NULL);
            own_or_none(0xFu, 0u, "older file");
            CHECK(settings_save());
        }
        restart();
        const outbind_t b = j2(0xFu);
        reads(&b);
        own_or_none(0xFu, 0u, "older image");
        CHECK(ui_router_alert() == NULL);
        CHECK(settings_save());             /* and by its outputs from now */
        restart();
        const outbind_t less = j2(0x7u);
        reads(&less);
        own_or_none(0x7u, 0u, "its next start");
    }
    kept_done();
}

/* The first save after an update, cut after any key: the older image's
 * channels stay the map's word until the last key is there. */
TEST_CASE(the_first_save_after_an_older_image_can_be_cut)
{
    for (int at = (int)SET_RXP_SUM; at <= (int)SET_RXP_SUM_END + 1; ++at) {
        kept_bench(0xFu);
        older_wrote(false);
        restart();
        const outbind_t b = j2(0xFu);
        reads(&b);
        CHECK(settings_save_asked());
        g_cut = at;
        (void)settings_save();
        restart();
        reads(&b);
        own_or_none(0xFu, 0u, "first save");
    }
    kept_done();
}

/* Down to an older image and up again.  It left the map: the outputs' own
 * entries stand, whatever it bound.  It changed the map: its channels do. */
TEST_CASE(after_an_older_image_its_changes_of_the_map_win_and_nothing_else)
{
    for (unsigned changed = 0u; changed < 2u; ++changed) {
        kept_bench(0xFu);
        older_wrote(true);
        const unsigned bound = 0x7u;            /* it unbound J2-4 */
        if (changed != 0u) {
            /* J2-3, J2-2, J2-1 by hand; its fourth channel cleared. */
            g_flash[SET_RXP_MAP0] = 11.0f;
            g_flash[SET_RXP_MAP1] = 12.0f;
            g_flash[SET_RXP_MAP2] = 13.0f;
            g_flash[SET_RXP_MAP3] = 0.0f;
        }
        restart();
        const outbind_t b = j2(bound);
        reads(&b);
        if (changed == 0u) {
            own_or_none(bound, 0u, "left alone");
        } else {
            CHECK_EQ(follows(4u), 11u);
            CHECK_EQ(follows(2u), 12u);
            CHECK_EQ(follows(1u), 13u);
        }
    }
    kept_done();
}

/* The channels an older image reads are the binding's, as it wrote them. */
TEST_CASE(an_older_image_finds_the_channels_of_the_binding)
{
    kept_bench(0xFu);
    const outbind_t less = j2(0xBu);            /* J2-3 goes */
    reads(&less);
    CHECK(settings_save());
    CHECK_EQ((int)g_flash[SET_RXP_MAP0], own(4u));
    CHECK_EQ((int)g_flash[SET_RXP_MAP1], own(2u));
    CHECK_EQ((int)g_flash[SET_RXP_MAP2], own(1u));
    CHECK_EQ((int)g_flash[SET_RXP_MAP3], 0);
    kept_done();
}

/* The power goes after any key of the save that follows an edit, and the
 * IOmcu saved its binding or did not: no output follows another's channel. */
TEST_CASE(a_save_cut_after_any_key_gives_no_output_anothers_channel)
{
    static const unsigned k_edit[][2] = {
        { 0xFu, 0x7u }, { 0xFu, 0xEu }, { 0xFu, 0xBu }, { 0xFu, 0x5u },
        { 0x7u, 0xFu }, { 0x5u, 0xAu },
    };
    for (unsigned e = 0u; e < sizeof(k_edit) / sizeof(k_edit[0]); ++e) {
        for (int at = (int)SET_RXP_SUM; at <= (int)SET_RXP_SUM_END + 1; ++at) {
            for (unsigned took = 0u; took < 2u; ++took) {
                char what[48];
                (void)snprintf(what, sizeof(what), "edit %u, key %d, took %u",
                               e, at - (int)SET_RXP_SUM, took);
                kept_bench(k_edit[e][0]);
                const outbind_t to = j2(k_edit[e][1]);
                reads(&to);
                g_cut = at;
                (void)settings_save();
                restart();
                const unsigned bound = k_edit[e][took];
                const outbind_t b = j2(bound);
                reads(&b);
                /* The entry of an output the edit took can be gone. */
                for (unsigned n = 1u; n <= 4u; ++n) {
                    const uint16_t got = follows(k_j2[n - 1u]);
                    const unsigned bit = 1u << (n - 1u);
                    const bool stays = (k_edit[e][0] & k_edit[e][1] & bit) != 0u;
                    if ((bound & bit) != 0u && got != own(n)
                        && (got != 0u || stays)) {
                        T_FAIL("%s: J2-%u follows 0x%X", what, n, got);
                    }
                }
            }
        }
    }
    kept_done();
}

/** @brief Outputs that follow another's channel once the panel has started on
 *         its flash and read @p bound. */
static unsigned wrong_after(unsigned bound)
{
    unsigned wrong = 0u;

    restart();
    const outbind_t b = j2(bound);
    reads(&b);
    for (unsigned n = 1u; n <= 4u; ++n) {
        const uint16_t got = follows(k_j2[n - 1u]);
        wrong += got != 0xFFFFu && got != 0u && got != own(n) ? 1u : 0u;
    }
    return wrong;
}

/* Two saves in a row, each cut after any key: that of an edit, and that of the
 * start after it, which has the binding of the edit or the one before, or an
 * edit of its own.  The IOmcu then has either binding. */
TEST_CASE(two_cut_saves_in_a_row_give_no_output_anothers_channel)
{
    static const unsigned k_edit[][2] = {
        { 0xFu, 0x7u }, { 0xFu, 0xEu }, { 0xFu, 0xBu }, { 0xFu, 0x5u },
        { 0x7u, 0xFu }, { 0x5u, 0xAu },
    };
    const int end = (int)SET_RXP_SUM_END + 1;
    unsigned runs = 0u, wrong = 0u;

    for (unsigned at = 0u; at < 6u * 4u; ++at) {
        const unsigned *e = k_edit[at / 4u];
        const unsigned took = at & 1u, again = (at >> 1) & 1u;
        for (int c1 = (int)SET_RXP_SUM; c1 <= end; ++c1) {
            float kept[SETTING_COUNT];
            bool has[SETTING_COUNT];
            kept_bench(e[0]);
            const outbind_t to = j2(e[1]);
            reads(&to);
            g_cut = c1;
            (void)settings_save();
            memcpy(kept, g_flash, sizeof(kept));
            memcpy(has, g_flash_has, sizeof(has));
            for (int c2 = (int)SET_RXP_SUM; c2 <= end; ++c2) {
                memcpy(g_flash, kept, sizeof(kept));
                memcpy(g_flash_has, has, sizeof(has));
                unsigned bad = wrong_after(e[took]);
                if (again != 0u) {
                    const outbind_t back = j2(e[1u - took]);
                    reads(&back);
                }
                g_cut = c2;
                (void)settings_save();
                float then[SETTING_COUNT];
                memcpy(then, g_flash, sizeof(then));
                bad += wrong_after(e[0]);
                memcpy(g_flash, then, sizeof(then));
                bad += wrong_after(e[1]);
                ++runs;
                wrong += bad != 0u ? 1u : 0u;
            }
        }
    }
    if (wrong != 0u) {
        T_FAIL("%u of %u pairs of cuts", wrong, runs);
    }
    kept_done();
}

/* A save that failed after any key, the edit taken back or not, DISCARD, and
 * the save DISCARD asks for cut as well. */
TEST_CASE(a_cut_save_after_a_failed_one_and_a_discard_is_safe)
{
    const int end = (int)SET_RXP_SUM_END + 1;
    unsigned wrong = 0u;

    for (int c1 = (int)SET_RXP_SUM; c1 <= end; ++c1) {
        for (int c2 = (int)SET_RXP_SUM; c2 <= end; ++c2) {
            kept_bench(0xFu);
            const outbind_t less = j2(0x7u);
            reads(&less);
            g_cut = c1;
            (void)settings_save();
            g_cut = -1;
            if ((c1 & 1) != 0) {
                const outbind_t all = j2(0xFu);
                reads(&all);
            }
            (void)settings_discard();
            rxp_ui_feed(NULL);
            g_cut = c2;
            (void)settings_save();
            float then[SETTING_COUNT];
            memcpy(then, g_flash, sizeof(then));
            wrong += wrong_after(0xFu);
            memcpy(g_flash, then, sizeof(then));
            wrong += wrong_after(0x7u);
        }
    }
    CHECK_EQ(wrong, 0u);
    kept_done();
}

/* A start on a whole save, and the readings after it, write nothing. */
TEST_CASE(a_saved_map_read_again_asks_for_no_save)
{
    kept_bench(0xFu);
    restart();
    settings_cancel_save();
    const outbind_t b = j2(0xFu);
    for (unsigned i = 0u; i < 3u; ++i) {
        reads(&b);
        rxp_ui_feed(NULL);
        CHECK(!settings_save_asked());
        CHECK_EQ(settings_changes(), 0);
    }
    kept_done();
}

/* The flash refuses one key of the map and takes the others. */
TEST_CASE(a_refused_key_gives_no_output_anothers_channel)
{
    for (int key = (int)SET_RXP_SUM; key <= (int)SET_RXP_SUM_END; ++key) {
        for (unsigned bound = 0u; bound < 2u; ++bound) {
            for (unsigned less = 0u; less < 2u; ++less) {
                kept_bench(less != 0u ? 0xFu : 0x7u);
                const outbind_t to = j2(less != 0u ? 0x7u : 0xFu);
                reads(&to);
                g_refused = key;
                (void)settings_save();
                g_refused = -1;
                const unsigned wrong = wrong_after(bound != 0u ? 0xFu : 0x7u);
                if (wrong != 0u) {
                    T_FAIL("key %d, bound %u, less %u: %u wrong",
                           key - (int)SET_RXP_SUM, bound, less, wrong);
                }
            }
        }
    }
    kept_done();
}

/* The map's settings are held as one while the bench is ARMED: a file cannot
 * move the outputs' entries under channels that stay. */
TEST_CASE(an_armed_bench_holds_every_key_of_the_map)
{
    kept_bench(0xFu);
    settings_set_armed(armed_always);
    for (int i = (int)SET_RXP_SUM; i <= (int)SET_RXP_SUM_END; ++i) {
        const setting_id_t id = (setting_id_t)i;
        const int was = settings_get_int(id);
        CHECK(settings_safe_only(id));
        settings_set(id, was == 5 ? 6.0f : 5.0f);
        CHECK_EQ(settings_get_int(id), was);
    }
    settings_set_armed(NULL);
    kept_done();
}

/* Channels alone are loaded and the next binding is read before the frame
 * that follows the load: they are of the binding they met, not of that. */
TEST_CASE(loaded_channels_are_of_the_binding_they_met)
{
    kept_bench(0xFu);
    older_file();
    file_load();
    const outbind_t less = j2(0x7u);
    reads(&less);
    own_or_none(0x7u, 0u, "read after the load");
    kept_done();
}

/* A load while an edit waits for its reading: the map waits with it, MAPPING
 * stays closed, and a refused edit has its entry back. */
TEST_CASE(a_load_during_an_edit_is_followed_with_the_reading)
{
    kept_bench(0xFu);
    file_save();
    const outbind_t less = j2(0x7u), all = j2(0xFu);
    (void)rxp_map_rekey(&less, false);
    file_load();
    rxp_ui_feed(NULL);
    CHECK(rxp_map_locked() != NULL);
    reads(&all);
    CHECK(rxp_map_locked() == NULL);
    own_or_none(0xFu, 0u, "the edit refused");
    kept_done();
}

/* A panel that never mapped an output: its first reading writes nothing. */
TEST_CASE(a_panel_without_a_map_asks_for_no_save)
{
    memset(g_flash_has, 0, sizeof(g_flash_has));
    settings_set_observer(rxp_map_settings_changed);
    settings_set_store(&k_flash);
    fresh();
    restart();
    settings_cancel_save();
    const outbind_t b = j2(0xFu);
    reads(&b);
    rxp_ui_feed(NULL);
    CHECK(!settings_save_asked());
    CHECK_EQ(settings_changes(), 0);
    kept_done();
}

/* An output twice in a file: one entry when both say the same, else none. */
TEST_CASE(an_output_that_stands_twice_with_two_entries_has_none)
{
    /* Three places: any two that differ are enough for none. */
    for (unsigned odd = 0u; odd < 3u; ++odd) {
        kept_bench(0xFu);
        for (unsigned i = 0u; i < 3u; ++i) {
            for (unsigned k = 0u; k < 16u && i == 0u; ++k) {
                settings_set((setting_id_t)((unsigned)SET_RXP_OUT0 + k), 0.0f);
            }
            settings_set((setting_id_t)((unsigned)SET_RXP_OUT5 + i),
                         (float)((4u << 9) | (i == odd ? 8u : own(3u))));
        }
        rxp_ui_feed(NULL);
        CHECK_EQ(follows(4u), 0u);
    }
    for (unsigned same = 0u; same < 2u; ++same) {
        kept_bench(0xFu);
        settings_set(SET_RXP_OUT9, (float)((4u << 9) | (same != 0u ? own(3u)
                                                                   : 8u)));
        CHECK_EQ(rx_pass_link_map_diff(NULL), 0u);
        rxp_ui_feed(NULL);
        own_or_none(0xFu, same != 0u ? 0u : 0x4u, "twice");
        CHECK_EQ(ui_router_alert() != NULL, same == 0u);
    }
    kept_done();
}

/* ------------------------------------------------------------- both ends */

/* LOAD SETTINGS and DISCARD under a confirmed number: no ARM from the first
 * setting on, until the screens have laid the map out. */
TEST_CASE(a_load_takes_the_maps_number_back_before_an_entry_moves)
{
    kept_bench(0x7u);
    file_save();
    kept_bench(0xFu);
    bench();
    CHECK(rx_pass_link_arm_ok(&ctl.l));
    file_load();
    ctl_pass(true, "loaded");
    CHECK(!rx_pass_link_arm_ok(&ctl.l));
    CHECK_EQ(far.p.map[0], own(4u));            /* no frame of it went */
    CHECK(rxp_map_locked() != NULL);
    ui_frame();
    CHECK(rxp_map_locked() == NULL);
    for (int i = 0; i < 10; ++i) {
        ctl_pass(true, "laid out");
    }
    CHECK(rx_pass_link_arm_ok(&ctl.l));
    own_or_none(0xFu, 0x8u, "the file had no J2-4");
    CHECK_EQ(far.p.map[1], own(3u));
    kept_done();
}

/** @brief The binding the IOmcu's flash holds. */
static outbind_t g_far_kept;

/** @brief The link goes and comes back, @p both_new with an IOmcu started. */
static void link_again(bool far_new)
{
    rx_pass_link_lost(&ctl.l);
    ctl.queued = 0u;
    ctl.mute = true;
    ctl_read();
    ctl.mute = false;
    if ((ctl.ms & 8u) != 0u) {
        ui_frame();             /* the screens saw it, or did not */
    }
    if (far_new) {
        outputs_init(&far.o, ctl.ms);
        rx_pass_init(&far.p, &far.o);
        far_bind(&g_far_kept);
    }
    rx_pass_link_came_up(&ctl.l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    ctl_read();
}

/* Everything of the live bench, and starts of either side on a flash cut at
 * any key, lost links, files of another binding, the board view's edits. */
TEST_CASE(in_any_order_with_starts_losses_and_files_none_is_armed_wrong)
{
    uint32_t seed = 11u;
    unsigned seen = 0u;

    for (unsigned run = 0u; run < 60u; ++run) {
        char what[24];
        (void)snprintf(what, sizeof(what), "run %u", run);
        kept_bench(1u + run % 15u);
        file_save();
        kept_bench(0xFu);
        bench();
        g_far_kept = far.b;
        for (unsigned step = 0u; step < 150u; ++step) {
            seed = seed * 1103515245u + 12345u;
            const unsigned r = (seed >> 16) & 0xFFu, x = (seed >> 24) & 0x3Fu;
            if (r < 14u && outputs_screen_editable()) {
                tap_j2(1u + (r & 3u));
            } else if (r < 28u && outputs_screen_editable()) {
                outbind_t b = *outputs_screen_binding();    /* board view */
                outbind_set_proto(&b, (uint8_t)proto_row("SERVO PWM"));
                (void)outbind_toggle(&b, outbind_index_of(RBMOD, k_j2[r & 3u]));
                (void)rxp_map_rekey(&b, false);
                queue(&b);
            } else if (r < 90u) {
                ui_frame();
            } else if (r < 96u) {
                g_far_kept = far.b;                         /* it saves */
            } else if (r < 104u) {
                g_cut = (r & 1u) != 0u ? (int)SET_RXP_SUM + (int)(x % 36u) : -1;
                (void)settings_save();
                if (g_cut >= 0) {
                    restart();                              /* cut: a start */
                    rx_pass_link_init(&ctl.l);
                    rx_pass_link_set_stop_source(&ctl.l, no_stops);
                    link_again((r & 2u) != 0u);
                }
            } else if (r < 108u) {
                link_again((r & 1u) != 0u);
            } else if (r < 112u) {
                file_load();
            } else if (r < 115u) {
                (void)settings_discard();
            } else if (r < 118u) {
                ctl.refuse = !ctl.refuse;
            } else if (r < 122u) {
                uint16_t map[LINK_RP_CHANNELS];             /* ON */
                rx_pass_link_take(&ctl.l, map);
                rx_pass_link_ask(&ctl.l, 1u, 0u, (uint8_t)RXBUS_SBUS, map,
                                 false, ctl.ms);
            } else {
                ctl_pass((r & 1u) != 0u, what);
            }
            armed_is_right(what);
            seen += rx_pass_link_arm_ok(&ctl.l) ? 1u : 0u;
        }
        uint16_t map[LINK_RP_CHANNELS];
        rx_pass_link_take(&ctl.l, map);
        rx_pass_link_ask(&ctl.l, 1u, 0u, (uint8_t)RXBUS_SBUS, map, false,
                         ctl.ms);
        settle(what);
    }
    CHECK(seen > 500u);
    kept_done();
}

int main(void)
{
    RUN(a_start_on_another_binding_leaves_every_output_its_own_channel);
    RUN(a_discard_leaves_every_output_its_own_channel);
    RUN(a_file_of_another_binding_leaves_every_output_its_own_channel);
    RUN(an_older_images_map_keeps_its_channels);
    RUN(the_first_save_after_an_older_image_can_be_cut);
    RUN(after_an_older_image_its_changes_of_the_map_win_and_nothing_else);
    RUN(an_older_image_finds_the_channels_of_the_binding);
    RUN(a_save_cut_after_any_key_gives_no_output_anothers_channel);
    RUN(two_cut_saves_in_a_row_give_no_output_anothers_channel);
    RUN(a_cut_save_after_a_failed_one_and_a_discard_is_safe);
    RUN(a_saved_map_read_again_asks_for_no_save);
    RUN(a_refused_key_gives_no_output_anothers_channel);
    RUN(an_armed_bench_holds_every_key_of_the_map);
    RUN(loaded_channels_are_of_the_binding_they_met);
    RUN(a_load_during_an_edit_is_followed_with_the_reading);
    RUN(a_panel_without_a_map_asks_for_no_save);
    RUN(an_output_that_stands_twice_with_two_entries_has_none);
    RUN(a_load_takes_the_maps_number_back_before_an_entry_moves);
    RUN(in_any_order_with_starts_losses_and_files_none_is_armed_wrong);
    return test_summary("rx_map_kept");
}
