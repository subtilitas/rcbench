/*
 * Programming for YGE ESCs on what the operator meets beside the straight way,
 * on the bench of yge_panel_rig.h: a card that answers a write, and one that
 * answers after the write was given up.
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_panel_rig.h"

/** @brief The bench run until no flow is out. */
static void settle(void)
{
    for (int i = 0; i < 8000 && prog_slot_busy(&yge_panel_model()->s); ++i) {
        bench_run(5u);
    }
    bench_run(300u);
}

/** @brief A finger's event at the middle of @p r. */
static void touch(touch_event_type_t type, gfx_rect_t r)
{
    const touch_event_t e = { .type = type,
                              .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                         .y = (int16_t)(r.y + r.h / 2), .strength = 40 } };

    yge_pages.event(&e);
}

/** @brief The BEC row on MODE & BEC set to 8.0V. */
static void bec_to_8v(void)
{
    yg_tap(yge_panel_value_rect(row_named(1, "BEC VOLTAGE")));
    kp_type("8");
}

/* A write with the card silent, given up by ABORT or by its 10s: the card's
 * answer then says the backup is there, and not that a write goes on. */
TEST_CASE(a_backup_saved_after_its_write_was_given_up_says_no_writing)
{
    for (int by_abort = 0; by_abort < 2; ++by_abort) {
        session_up();
        connected();
        bec_to_8v();
        g_card_wait = true;
        yg_hold_ms(2100u);
        CHECK(yge_panel_card_take(&g_req));      /* the card's task has it */
        CHECK_EQ(yge_panel_stage(), ESC_STAGE_RUNNING);
        if (by_abort != 0) {
            touch(TOUCH_EVENT_DOWN, yge_panel_action_rect(0));
            touch(TOUCH_EVENT_UP, yge_panel_action_rect(0));
        } else {
            bench_run(YGE_PROG_CARD_WAIT_MS);
        }
        settle();
        CHECK(!yge_prog_card_waits(yge_panel_model()));
        yge_card_run(&k_yg_io, &g_req, &g_done);
        yge_panel_card_done(&g_done);
        CHECK_STR_EQ(yge_panel_message(), "Backup saved as YGE001-5712.");
        settle();
        CHECK_EQ(commands_of(LINK_YGE_OP_WRITE), 0);
        CHECK_EQ(sim.table[OY_I_BEC], 74u);
    }
}

/* With the write still waiting the same answer says that it goes on. */
TEST_CASE(a_backup_saved_for_a_write_says_it_goes_on)
{
    session_up();
    connected();
    bec_to_8v();
    g_card_wait = true;
    yg_hold_ms(2100u);
    CHECK(yge_panel_card_take(&g_req));
    yge_card_run(&k_yg_io, &g_req, &g_done);
    yge_panel_card_done(&g_done);
    CHECK_STR_EQ(yge_panel_message(), "Backup saved as YGE001-5712. Writing.");
    settle();
    CHECK_EQ(sim.table[OY_I_BEC], 80u);
}

int main(void)
{
    RUN(a_backup_saved_after_its_write_was_given_up_says_no_writing);
    RUN(a_backup_saved_for_a_write_says_it_goes_on);
    return test_summary("yge_panel_walk");
}
