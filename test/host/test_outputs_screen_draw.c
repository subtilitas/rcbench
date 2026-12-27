/**
 * @file test_outputs_screen_draw.c
 * @brief The outputs screen's rendering, its read-back of the binding, a change of
 * board, and the fit of its strings.
 *
 * Cases:
 * - the_longest_protocol_name_fits_the_list_and_a_cell
 * - a_selection_from_the_picker_is_a_pick
 * - an_empty_read_back_does_not_clear_the_chosen_protocol
 * - a_protocol_named_from_outside_lands_over_the_one_on_screen
 * - a_second_protocol_survives_the_read_back
 * - a_change_of_board_takes_the_protocol_with_it
 * - a_pick_made_for_one_board_is_not_carried_to_another
 * - every_state_renders_without_reading_off_the_canvas
 * - a_board_that_can_take_nothing_says_why
 * - a_protocol_that_has_all_its_pins_says_so
 * - the_binding_survives_being_set_from_outside
 * - a_protocol_index_from_outside_cannot_run_off_the_table
 * - null_events_are_refused_rather_than_dereferenced
 * - every_two_line_string_of_the_column_breaks_into_two
 * - a_number_goes_down_with_the_word_before_it
 * - a_cell_names_its_pin_gpio_and_its_number
 * - a_held_cells_holder_line_is_full_ink_in_every_protocol_view
 *
 * SPDX-License-Identifier: MIT
 */

#include "link_pages_bind.h"
#include "link_pages_outputs.h"
#include "outputs_screen_rig.h"
#include "picker_screen.h"
#include "text_mask.h"
#include "ui_pinlist.h"
#include "ui_widgets.h"

/* The programming port on GPIO 13, for the clash lines. */
static const uint8_t k_gp13[1] = { 13u };

/* --------------------------------------------------------------- rendering */

/* Every protocol with every pin ticked, and its list open over that:
 * each frame paints the whole canvas and no pixel beside it, and each
 * protocol's grid is a picture of its own. */
TEST_CASE(every_state_renders_without_reading_off_the_canvas)
{
    static gfx_color_t px[GUARD_CANVAS_PIXELS(SCREEN_W, SCREEN_H)];
    guard_canvas_t g;
    gfx_canvas_t c;
    uint32_t sum[OUTBIND_PROTOS];

    fresh();
    /* COPY S.BUS is offered beside an S.BUS pin only: test_out_copy. */
    for (int p = 0; p < (int)OUTBIND_PROTO_COPY; ++p) {
        guard_canvas_init(&g, &c, px, SCREEN_W, SCREEN_H);
        choose_proto(p);
        for (uint8_t pin = 0; pin < 29u; ++pin) {
            if (outbind_index_of(OUTBIND_BOARD_PICO_HEADER, pin) < outbind_pin_count(OUTBIND_BOARD_PICO_HEADER)) {
                tap_pin(pin);
            }
        }
        scr()->render(&c, 0);
        CHECK_EQ(guard_canvas_touched(&g), 0u);
        CHECK_EQ(guard_canvas_unpainted(&g), 0u);
        sum[p] = guard_canvas_sum(&g);
        for (int q = 0; q < p; ++q) {
            CHECK(sum[p] != sum[q]);
        }
        /* And with the list open over the top of whatever was chosen. */
        tap(DD_X + DD_W / 2, DD_Y + DD_H / 2);
        scr()->render(&c, 1);
        CHECK_EQ(guard_canvas_touched(&g), 0u);
        CHECK_EQ(guard_canvas_unpainted(&g), 0u);
        CHECK(guard_canvas_sum(&g) != sum[p]);
        tap(700, 400);
    }
    for (int r = 0; r <= (int)OUTPUTS_REFUSED; ++r) {
        outputs_screen_set_result((outputs_result_t)r);
        scr()->render(&c, 2);
        CHECK_EQ(guard_canvas_touched(&g), 0u);
        CHECK_EQ(guard_canvas_unpainted(&g), 0u);
    }
}

TEST_CASE(a_board_that_can_take_nothing_says_why)
{
    /*
     * The rules refusing every pin are out_bind's and they are right; what
     * is under test is that the screen states them. A board drawn entirely
     * in grey with nothing beside it reads as a fault, and an operator
     * reported it as one.
     */
    static gfx_color_t px[SCREEN_W * SCREEN_H];
    gfx_canvas_t c = { px, SCREEN_W, SCREEN_H, SCREEN_W, { 0, 0, SCREEN_W, SCREEN_H } };

    fresh();
    choose_named("SERVO PWM");
    scr()->render(&c, 0);
    const unsigned quiet = reason_ink(&c);

    /*
     * Four servo pins, then PPM: eight channels needed against four free,
     * so nothing can be ticked at all. This is the state that was asked
     * about.
     */
    static const uint8_t gp[4] = { 0, 1, 2, 4 };
    for (unsigned i = 0; i < 4u; ++i) {
        tap_pin(gp[i]);
    }
    choose_named("PPM");
    scr()->render(&c, 0);
    CHECK(reason_ink(&c) != quiet);

    /* And it goes away again when the protocol can take a pin. */
    choose_named("SERVO PWM");
    scr()->render(&c, 0);
    CHECK_EQ(reason_ink(&c), quiet);
}

TEST_CASE(a_protocol_that_has_all_its_pins_says_so)
{
    static gfx_color_t px[SCREEN_W * SCREEN_H];
    gfx_canvas_t c = { px, SCREEN_W, SCREEN_H, SCREEN_W, { 0, 0, SCREEN_W, SCREEN_H } };

    fresh();
    choose_named("SERVO PWM");                    /* eight pins */
    scr()->render(&c, 0);
    const unsigned quiet = reason_ink(&c);

    uint8_t taken = 0;
    for (uint8_t g = 0; g < 29u && taken < 8u; ++g) {
        const uint8_t i = outbind_index_of(OUTBIND_BOARD_PICO_HEADER, g);
        if (i < outbind_pin_count(OUTBIND_BOARD_PICO_HEADER)
            && outbind_can_add(outputs_screen_binding(), i)) {
            tap_pin(g);
            ++taken;
        }
    }
    CHECK_EQ(taken, 8u);
    scr()->render(&c, 0);
    CHECK(reason_ink(&c) != quiet);
}

TEST_CASE(the_binding_survives_being_set_from_outside)
{
    fresh();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    const int dshot600 = proto_row("DSHOT600");
    outbind_set_proto(&b, (uint8_t)dshot600);
    (void)outbind_toggle(&b, outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 7));
    outputs_screen_set_binding(&b);

    /* What was loaded from storage is what the screen now shows, on the
     * overview the board's first answer opened, and edits once its
     * protocol is picked. */
    CHECK_EQ(outputs_screen_binding()->proto, 0);
    CHECK_EQ(outputs_screen_cell(idx(7), NULL, 0), OUTPUTS_CELL_HELD);
    choose_named("DSHOT600");
    CHECK_EQ(outputs_screen_binding()->proto, dshot600);
    CHECK_EQ(outbind_chosen(outputs_screen_binding()), 1);
    tap_pin(13);
    CHECK_EQ(outbind_chosen(outputs_screen_binding()), 2);
}

TEST_CASE(a_protocol_index_from_outside_cannot_run_off_the_table)
{
    /* The binding arrives from the wire and from flash, so the index is not
     * this screen's to trust.  Reading past the protocol table would render
     * a name from whatever followed it. */
    static gfx_color_t px[SCREEN_W * SCREEN_H];
    gfx_canvas_t c = { px, SCREEN_W, SCREEN_H, SCREEN_W, { 0, 0, SCREEN_W, SCREEN_H } };

    fresh();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    b.proto = (uint8_t)(OUTBIND_PROTOS + 40u);
    for (uint8_t g = 0; g < OUTBIND_PROTOS; ++g) {
        b.pins[g] = 0xFFFFFFFFu;
    }
    outputs_screen_set_binding(&b);
    scr()->render(&c, 0);

    /* And it is still usable: the list picks up from OFF rather than wedging. */
    choose_named("SERVO PWM");
    CHECK_EQ(outputs_screen_binding()->proto, 1);
}

TEST_CASE(null_events_are_refused_rather_than_dereferenced)
{
    fresh();
    scr()->event(NULL);
    scr()->enter();
    scr()->leave();
    CHECK(scr()->title != NULL);
}

/*
 * A protocol the operator has just picked survives an empty binding arriving
 * from the far end.
 *
 * A pick writes nothing, but a binding is read at every link-up and after
 * every write.  With nothing bound yet -- every first boot on an unwritten
 * store -- what is read is empty, and an empty binding says nothing about
 * which protocol is being worked in: OFF there is indistinguishable from
 * "nothing is configured".  Letting it land wholesale puts the list back to
 * OFF, and no pin can be ticked, because OFF takes none.
 */
TEST_CASE(an_empty_read_back_does_not_clear_the_chosen_protocol)
{
    fresh();
    const int bidir = proto_row("DSHOT600 BIDIR");

    /* The operator picks a protocol on the screen.  Nothing is ticked yet,
     * which is the only way to reach a first pin: OFF takes none. */
    choose_named("DSHOT600 BIDIR");
    CHECK_EQ((int)outputs_screen_binding()->proto, bidir);

    /* A read arrives: the link came up.  With an empty store -- every first
     * boot on this build -- what is read is empty, and an empty binding says
     * nothing about which protocol is being worked in. */
    outbind_t empty;
    outbind_init(&empty);
    outbind_set_board(&empty, OUTBIND_BOARD_PICO_HEADER);
    CHECK_EQ((int)outbind_chosen_total(&empty), 0);
    outputs_screen_set_binding(&empty);

    /* Still the operator's protocol, so a pin can be ticked at all. */
    CHECK_EQ((int)outputs_screen_binding()->proto, bidir);
    tap_pin(7);
    CHECK_EQ((int)outbind_chosen_total(outputs_screen_binding()), 1);

    /* And nothing at all leaves the screen as it was.  The caller passes what
     * the far end gave it, and a link that answered nothing gives NULL. */
    outputs_screen_set_binding(NULL);
    CHECK_EQ((int)outputs_screen_binding()->proto, bidir);
    CHECK_EQ((int)outbind_chosen_total(outputs_screen_binding()), 1);
}

/*
 * A protocol being started while another is already bound survives the
 * read-back as well.
 *
 * A page carries pins, and the protocol read back out of one is the lowest
 * that holds a pin -- there is nowhere on the page to say which one is being
 * edited.  A protocol just chosen holds no pin yet, so the read-back names
 * the one already bound and, landing whole, moves the screen off the choice
 * within one poll.  A bench wired for an ESC and then for servos meets this
 * on its second protocol.
 */
TEST_CASE(a_second_protocol_survives_the_read_back)
{
    fresh();
    const int dshot = proto_row("DSHOT600");
    const int servo = proto_row("SERVO PWM");

    choose_named("DSHOT600");
    tap_pin(7);
    CHECK_EQ((int)outbind_chosen_total(outputs_screen_binding()), 1);

    /* The second protocol, with no pin of its own yet. */
    choose_named("SERVO PWM");
    CHECK_EQ((int)outputs_screen_binding()->proto, servo);

    /* What the far end answers: the page this binding renders to, read back
     * through the code the panel reads it with, rather than a page written
     * here to say what this test wants said. */
    uint16_t slots[LINK_OS_COUNT], cc[LINK_CC_COUNT];
    (void)outbind_to_slots(outputs_screen_binding(), slots);
    outbind_to_chan_cfg(outputs_screen_binding(), cc, 1000u, 2000u);
    outbind_t back;
    CHECK(outbind_from_slots(&back, OUTBIND_BOARD_PICO_HEADER, slots, cc));
    CHECK_EQ((int)back.proto, dshot);      /* the page can say nothing else */
    outputs_screen_set_binding(&back);

    /* Still the protocol being worked in, so its first pin can be ticked. */
    CHECK_EQ((int)outputs_screen_binding()->proto, servo);
    tap_pin(13);
    CHECK_EQ((int)outbind_chosen(outputs_screen_binding()), 1);
    CHECK_EQ((int)outbind_chosen_total(outputs_screen_binding()), 2);
}

/*
 * A change of board takes the protocol with it.
 *
 * outbind_set_board() clears the selection because a pin index means a
 * different pin -- or no pin -- in another catalogue.  A protocol chosen for
 * the hardware that was there is worth no more than the pins were, and
 * keeping it would let the first tap on the board now in front of the
 * operator bind under it.
 */
TEST_CASE(a_change_of_board_takes_the_protocol_with_it)
{
    fresh();
    choose_named("DSHOT600");
    CHECK_EQ(outputs_screen_binding()->proto, proto_row("DSHOT600"));

    outbind_t other;
    outbind_init(&other);
    outbind_set_board(&other, (uint16_t)(OUTBIND_BOARD_PICO_HEADER + 1u));
    CHECK_EQ((int)other.proto, 0);
    outputs_screen_set_binding(&other);

    CHECK_EQ((int)outputs_screen_binding()->proto, 0);
    CHECK_EQ((int)outbind_chosen_total(outputs_screen_binding()), 0);

    /* Back to the Pico header with pins bound: OFF, not the protocol the
     * pins name and not the one picked before, and a tap writes nothing. */
    outbind_t b;
    three_protocols(&b);
    bind_reading_t r;
    read_back(&b, &r);
    outputs_screen_set_reading(&r);
    CHECK_EQ((int)outputs_screen_binding()->proto, 0);
    tap_pin(4);
    CHECK_EQ(s_applied, 0);
}

/*
 * A protocol picked while the IOmcu is not there -- the list works
 * with the link down -- is not carried to the board that then answers: the
 * selection goes to OFF, and the next tap writes nothing.  The same for an
 * IOmcu swapped for another board after a pick.
 */
TEST_CASE(a_pick_made_for_one_board_is_not_carried_to_another)
{
    outbind_t b;
    three_protocols(&b);
    bind_reading_t r;
    read_back(&b, &r);

    scr()->reset();
    outputs_screen_set_apply(on_apply);
    s_applied = 0;
    bind_reading_t none;
    (void)bind_link_classify(&none, 0u, NULL, NULL);
    outputs_screen_set_reading(&none);
    scr()->enter();
    choose_named("DSHOT600");
    CHECK_EQ((int)outputs_screen_binding()->proto, proto_row("DSHOT600"));

    outputs_screen_set_reading(&r);
    CHECK(outputs_screen_editable());
    CHECK_EQ((int)outputs_screen_binding()->proto, 0);
    CHECK_STR_EQ(reason(), "CHOOSE A PROTOCOL, THEN TAP PINS");
    tap_pin(4);
    CHECK_EQ(s_applied, 0);

    /* Swapped after a pick: by binding, and by a reading with no pin map. */
    choose_named("DSHOT600");
    outbind_t other;
    outbind_init(&other);
    outbind_set_board(&other, (uint16_t)(OUTBIND_BOARD_PICO_HEADER + 1u));
    outputs_screen_set_binding(&other);
    outputs_screen_set_reading(&r);
    CHECK_EQ((int)outputs_screen_binding()->proto, 0);
    tap_pin(4);
    CHECK_EQ(s_applied, 0);

    choose_named("MOTOR PWM");
    bind_reading_t unmapped = r;
    unmapped.state = BIND_READ_NO_BOARD;
    outbind_init(&unmapped.bind);
    outbind_set_board(&unmapped.bind, (uint16_t)0xBEEFu);
    outputs_screen_set_reading(&unmapped);
    CHECK_EQ((int)outputs_screen_binding()->proto, 0);
    outputs_screen_set_reading(&r);
    CHECK_EQ((int)outputs_screen_binding()->proto, 0);
    tap_pin(4);
    CHECK_EQ(s_applied, 0);

    /* The link comes up on another board and its first read fails: the
     * failed read names the board, and the read that follows names the
     * same one.  The pick made before is still not carried. */
    scr()->reset();
    outputs_screen_set_apply(on_apply);
    outputs_screen_set_reading(&none);
    scr()->enter();
    choose_named("DSHOT600");
    bind_reading_t failed;
    (void)bind_link_classify(&failed, OUTBIND_BOARD_PICO_HEADER, NULL, NULL);
    outputs_screen_set_reading(&failed);
    CHECK_EQ((int)outputs_screen_binding()->proto, 0);
    outputs_screen_set_reading(&r);
    CHECK_EQ((int)outputs_screen_binding()->proto, 0);
    tap_pin(4);
    CHECK_EQ(s_applied, 0);

    /* The same board read again keeps a pick made on it. */
    choose_named("DSHOT600");
    outputs_screen_set_reading(&r);
    CHECK_EQ((int)outputs_screen_binding()->proto, proto_row("DSHOT600"));
    tap_pin(4);
    CHECK_EQ(s_applied, 1);
    CHECK_EQ(outbind_group_of(&s_last, idx(4)), proto_row("DSHOT600"));
}

/*
 * A protocol somebody names still lands, over the one on screen.
 *
 * The rule turns on what a page could have said.  A caller naming a protocol
 * the pins do not name is not a page -- it is the screen being posed, or told
 * what to show at start-up -- and what it names is the choice.
 */
TEST_CASE(a_protocol_named_from_outside_lands_over_the_one_on_screen)
{
    fresh();
    const int ppm = proto_row("PPM");
    choose_named("DSHOT600");
    tap_pin(7);

    /* PPM with the DShot pin still bound: no page renders to this, because
     * the protocol a page names is the lowest one holding a pin. */
    outbind_t b = *outputs_screen_binding();
    outbind_set_proto(&b, (uint8_t)ppm);
    CHECK(b.proto != outbind_wire_proto(&b));
    outputs_screen_set_binding(&b);

    CHECK_EQ(outputs_screen_binding()->proto, ppm);
}

/* ------------------------------------------------------------------ the fit */

/*
 * The longest protocol names inside what they are drawn in: the closed list
 * in the 16 x 28 face between its 12px inset and the chevron's 11px
 * column 28px from its right edge, 4px clear of it; every shorter name
 * in 20 x 36 there; and the line under a pin in 8 x 16 inside the cell,
 * left of its 8px chamfer.  One cell more than the longest name does not
 * fit the face.
 */
TEST_CASE(the_longest_protocol_name_fits_the_list_and_a_cell)
{
    int longest = 0;
    int second = 0;
    for (unsigned i = 0; i < OUTBIND_PROTOS; ++i) {
        const int n = (int)strlen(outbind_protos()[i].name);
        if (n > longest) {
            second = longest;
            longest = n;
        } else if (n > second) {
            second = n;
        }
    }
    CHECK_EQ(longest, 14);                      /* "DSHOT600 BIDIR" */
    CHECK_EQ(second, 14);                       /* "DSHOT300 BIDIR" */
    const int head = gfx_text_width(UI_FONT_HEAD, "DSHOT600 BIDIR", 1);
    const int fine = gfx_text_width(&gfx_font_8x16, "DSHOT600 BIDIR", 1);
    CHECK_EQ(head, 224);
    CHECK_EQ(fine, 112);
    /* The face: text from x + 12, 4px clear of the chevron's column. */
    const int room = DD_W - 12 - 28 - 11 - 4;
    CHECK(head <= room);
    /* "MOTOR PWM" and "PROG PORT 4" in the 20 x 36 face. */
    CHECK(ui_choice_text_font(DD_H, room, "PROG PORT 4") == UI_FONT_TAG);
    CHECK(ui_choice_text_font(DD_H, room, "DSHOT600 BIDIR") == UI_FONT_HEAD);
    /* A port of the carrier whose version is not read. */
    CHECK(ui_choice_text_font(DD_H, room, "GPIO 15 PROG-PORT 4")
          == UI_FONT_BODY);
    CHECK(gfx_text_width(UI_FONT_BODY, "GPIO 15 PROG-PORT 4", 1) <= room);
    /* A cell: 18 cells of 8 x 16 from x + 8, left of the chamfer at
     * x + w - 8. */
    CHECK(OU_CELL_PAD + 18 * 8 <= CELL_W - 8);
    CHECK(OU_CELL_PAD + fine <= CELL_W - 8);
    /* And the grid ends inside the screen with its 8px margin, 8px right
     * of the column, and above the alert band. */
    CHECK_EQ(GRID_X + 4 * CELL_W + 3 * CELL_GAP, SCREEN_W - 8);
    CHECK_EQ(DD_X + DD_W + 8, GRID_X);
    CHECK_EQ(GRID_Y + 7 * CELL_H + 6 * ROW_GAP, OU_FOOT);
}

/* The two entry points the pin picker uses: a selection from outside goes
 * through the same checks as a pick, and the reason by itself takes no
 * missing binding or buffer. */
TEST_CASE(a_selection_from_the_picker_is_a_pick)
{
    fresh();
    outputs_screen_select((uint8_t)proto_row("DSHOT300"));
    CHECK_EQ(outputs_screen_binding()->proto, proto_row("DSHOT300"));
    CHECK_EQ(s_applied, 0);
    outputs_screen_select((uint8_t)OUTBIND_PROTOS);
    CHECK_EQ(outputs_screen_binding()->proto, proto_row("DSHOT300"));
    outputs_screen_select(0u);
    CHECK_STR_EQ(reason(), TR(OUT_OFF_VIEW));
    CHECK_EQ(s_applied, 0);

    char buf[8] = "x";
    CHECK(!outputs_reason_of(NULL, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "");
    CHECK(!outputs_reason_of(outputs_screen_binding(), NULL, 0));

    /* The PWM clash lines take no missing binding, buffer or pin either. */
    strcpy(buf, "x");
    CHECK(!outputs_clash_reason(NULL, 0, k_gp13, 1u, buf, sizeof(buf)));
    CHECK_STR_EQ(buf, "");
    CHECK(!outputs_clash_reason(outputs_screen_binding(), -1, k_gp13, 1u, buf,
                                sizeof(buf)));
    CHECK(!outputs_clash_reason(outputs_screen_binding(),
                                (int)OUTBIND_PINS, k_gp13, 1u, buf,
                                sizeof(buf)));
    CHECK(!outputs_clash_reason(outputs_screen_binding(), 0, k_gp13, 1u,
                                NULL, 0));
    strcpy(buf, "x");
    CHECK(!outputs_clash_label(outputs_screen_binding(), 0u, k_gp13, 1u, buf,
                               sizeof(buf)));
    CHECK_STR_EQ(buf, "");
    CHECK(!outputs_clash_label(outputs_screen_binding(), 0u, k_gp13, 1u,
                               NULL, 0));
}

/*
 * The column's lines that break onto a second line where they need it: the
 * reason under the protocol (300px, 30 cells of 10 x 20), the label of
 * the button that unbinds every pin (280px inside it) and the last write
 * in 20 x 36 (300px, 15 cells) into two; the PROG PORT entry's reason
 * (300px) into three.  Each has to break into its lines in every
 * language, a pin number at its widest, its last line inside the width
 * as well.
 */
TEST_CASE(every_two_line_string_of_the_column_breaks_into_two)
{
    static const struct {
        ui_text_id_t id;
        int w;
        bool head;
        int lines;
    } k[] = {
        { TX_OUT_OFF_VIEW, 300, false, 2 },
        { TX_OUT_NOT_READ, 300, false, 2 },
        { TX_OUT_NOT_MAPPED, 300, false, 2 },
        { TX_OUT_SLICE_WHY, 300, false, 2 },
        { TX_OUT_COMPARE_WHY, 300, false, 2 },
        { TX_OUT_HOLD_UNBIND, 280, false, 2 },
        { TX_OUT_WRITTEN, 300, true, 2 },
        { TX_OUT_REFUSED, 300, true, 2 },
        { TX_OUT_NOT_WRITTEN, 300, true, 2 },
        { TX_OUT_NO_LINK, 300, true, 2 },
        { TX_OUT_WHY_VALUE, 300, false, 2 },
        { TX_OUT_WHY_PREPARED, 300, false, 2 },
        { TX_OUT_WHY_ESC_WIRE, 300, false, 2 },
        { TX_OUT_WHY_ARMED, 300, false, 2 },
        { TX_OUT_WHY_BOARD, 300, false, 2 },
        { TX_OUT_WHY_PORT, 300, false, 2 },
        { TX_OUT_WHY_SUPPLY, 300, false, 2 },
        { TX_OUT_WHY_SENSE, 300, false, 2 },
        { TX_OUT_WHY_TONE, 300, false, 2 },
        { TX_OUT_WHY_RATE, 300, false, 2 },
        { TX_OUT_WHY_PULSE, 300, false, 2 },
        { TX_OUT_WHY_SILICON, 300, false, 2 },
        { TX_OUT_WHY_PD_UART, 300, false, 2 },
        { TX_OUT_PORT_HELD, 300, false, 3 },
        { TX_OUT_PORT_HELD_ESC, 300, false, 3 },
        { TX_OUT_PORT_HELD_HITEC, 300, false, 3 },
        { TX_OUT_PORT_LOCKED, 300, false, 3 },
        { TX_OUT_PORT_PWM_NEEDS, 300, false, 3 },
        { TX_PC_PWM_WAITS_5V, 300, false, 3 },
        { TX_OUT_PORT_NOT_READ, 300, false, 3 },
        { TX_OUT_PORT_FN_OLD, 300, false, 3 },
        { TX_OUT_PORT_ASK_WAIT, 300, false, 3 },
        { TX_OUT_PORT_WAIT_READ, 300, false, 3 },
        { TX_OUT_PORT_WAIT_KST, 300, false, 3 },
        { TX_OUT_PORT_WAIT_HITEC, 300, false, 3 },
        { TX_OUT_PORT_WAIT_ESC, 300, false, 3 },
        { TX_OUT_PORT_WAIT_SAFE, 300, false, 3 },
        { TX_OUT_PORT_WAIT_TEST, 300, false, 3 },
        { TX_OUT_PORT_ASK_REFUSED, 300, false, 3 },
        { TX_OUT_PORT_ASK_LOST, 300, false, 3 },
        { TX_OUT_PORT_TESTER_PWM, 300, false, 3 },
        { TX_OUT_PORT_TESTER_ON, 300, false, 3 },
    };
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
            char s[96];
            if (k[i].id == TX_OUT_PORT_TESTER_ON) {
                snprintf(s, sizeof(s), ui_tr_in((ui_lang_t)l, k[i].id),
                         "PROG-PORT 4");
            } else {
                snprintf(s, sizeof(s), ui_tr_in((ui_lang_t)l, k[i].id), 28u,
                         13u);
            }
            const gfx_font_t *f = k[i].head ? &gfx_font_20x36
                                            : &gfx_font_10x20;
            const int n = outputs_wrap(NULL, gfx_rect_make(0, 0, k[i].w, 20),
                                       22, s, k[i].lines + 1, f, 0, false);
            if (n > k[i].lines) {
                T_FAIL("%s in language %d takes %d lines",
                       ui_text_name(k[i].id), l, n);
            }
        }
    }
}

/**
 * @brief The rightmost inked column of line @p line, -1 for none.
 *
 * @param px     The canvas's pixels, @p w wide.
 * @param w      The canvas's width, px.
 * @param line   The line, 0 the first, on a 22px pitch of 20px lines.
 * @return The column, or -1 when the line has no ink.
 */
static int last_ink(const gfx_color_t *px, int w, int line)
{
    int last = -1;
    for (int y = line * 22; y < line * 22 + 20; ++y) {
        for (int x = 0; x < w; ++x) {
            if (px[(size_t)y * (size_t)w + (size_t)x] != 0u && x > last) {
                last = x;
            }
        }
    }
    return last;
}

/*
 * The port reason is 31 cells in English and 32 in German, the column 30:
 * a break at the last space would leave the port's number alone on the
 * second line.  The number goes down with PORT, and the second line holds
 * more than one cell; a word that is not digits alone breaks as before.
 */
TEST_CASE(a_number_goes_down_with_the_word_before_it)
{
    enum { W = 300, H = 44 };
    static gfx_color_t px[W * H];
    gfx_canvas_t c;
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        for (unsigned port = 1u; port <= 4u; ++port) {
            char s[96];
            char name[24];
            snprintf(name, sizeof(name),
                     ui_tr_in((ui_lang_t)l, TX_SV_TARGET_PN), port);
            snprintf(s, sizeof(s), ui_tr_in((ui_lang_t)l,
                                            TX_OUT_PORT_TESTER_ON), name);
            memset(px, 0, sizeof(px));
            gfx_canvas_init(&c, px, W, H, W);
            CHECK_EQ(outputs_wrap(&c, gfx_rect_make(0, 0, W, 20), 22, s, 3,
                                  &gfx_font_10x20, 0xFFFFu, false),
                     2);
            /* "PORT 1" or "PROG-PORT 1": at least 6 cells of 10px. */
            CHECK(last_ink(px, W, 1) >= 50);
        }
    }
    /* Not digits alone: "PORTS" and "1A" break at the last space. */
    CHECK_EQ(outputs_wrap(NULL, gfx_rect_make(0, 0, 50, 20), 22,
                          "ABC PORTS", 3, &gfx_font_10x20, 0, false),
             2);
    memset(px, 0, sizeof(px));
    gfx_canvas_init(&c, px, W, H, W);
    CHECK_EQ(outputs_wrap(&c, gfx_rect_make(0, 0, 60, 20), 22, "AB CD 1A",
                          3, &gfx_font_10x20, 0xFFFFu, false),
             2);
    CHECK(last_ink(px, W, 1) < 20);   /* "1A" alone, 2 cells */
    /* A number after the line's only word cannot go down with it. */
    CHECK_EQ(outputs_wrap(NULL, gfx_rect_make(0, 0, 40, 20), 22, "PORT 1",
                          3, &gfx_font_10x20, 0, false),
             2);
}

/* A cell names its pin as every screen does, ui_pin_name()'s "GPIO 0" to
 * "GPIO 28", in the 16 x 28 face in the top 40px of the cell beside the
 * tick box, in English and in German: a free pin, a reserved one, the
 * programming port's default and the highest.  The short form "GP13" is
 * in neither face. */
TEST_CASE(a_cell_names_its_pin_gpio_and_its_number)
{
    static gfx_color_t px[SCREEN_W * SCREEN_H];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, SCREEN_W, SCREEN_H, SCREEN_W);
    static const uint8_t k_pins[] = { 0u, 8u, 13u, 28u };
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        fresh();
        choose_named("SERVO PWM");
        scr()->render(&c, 0);
        for (size_t k = 0; k < sizeof(k_pins); ++k) {
            int cx, cy;
            cell_center(k_pins[k], &cx, &cy);
            const gfx_rect_t top = { (int16_t)(cx - CELL_W / 2),
                                     (int16_t)(cy - CELL_H / 2),
                                     (int16_t)CELL_W, 40 };
            char want[UI_PIN_NAME_SIZE];
            CHECK(ui_pin_name(want, sizeof(want), k_pins[k]) > 0u);
            if (!text_mask_found(px, SCREEN_W, SCREEN_H, top,
                                 &gfx_font_16x28, want)) {
                T_FAIL("language %d: no \"%s\" in its cell", l, want);
            }
            char old[8];
            snprintf(old, sizeof(old), "GP%u", (unsigned)k_pins[k]);
            CHECK(!text_mask_found(px, SCREEN_W, SCREEN_H, top,
                                   &gfx_font_16x28, old));
            CHECK(!text_mask_found(px, SCREEN_W, SCREEN_H, top,
                                   &gfx_font_20x36, old));
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* Whether the line under GP@p gpio's name, 18 cells of 8 x 16, has a pixel
 * of @p ink. */
static bool holder_inked(const gfx_canvas_t *c, uint8_t gpio, gfx_color_t ink)
{
    int x, y;
    cell_center(gpio, &x, &y);
    const int x0 = x - CELL_W / 2 + OU_CELL_PAD;
    const int y0 = y - CELL_H / 2 + OU_CELL_LABEL_Y;
    for (int yy = y0; yy < y0 + 16; ++yy) {
        for (int xx = x0; xx < x0 + 144; ++xx) {
            if (c->pixels[yy * c->stride + xx] == ink) {
                return true;
            }
        }
    }
    return false;
}

/*
 * A pin another protocol holds names its holder in full ink in every
 * protocol's view, OFF's included, in both languages: GP0 DSHOT600 and GP2
 * SERVO PWM.  A PWM clash's line (GP18 under SERVO PWM: GP2's compare
 * register) stays dim, and so does every holder's line while the binding
 * is not confirmed.
 */
TEST_CASE(a_held_cells_holder_line_is_full_ink_in_every_protocol_view)
{
    static gfx_color_t px[SCREEN_W * SCREEN_H];
    gfx_canvas_t c = { px, SCREEN_W, SCREEN_H, SCREEN_W,
                       { 0, 0, SCREEN_W, SCREEN_H } };
    const uint8_t d600 = (uint8_t)proto_row("DSHOT600");
    const uint8_t servo = (uint8_t)proto_row("SERVO PWM");
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        fresh();
        outbind_t b;
        outbind_init(&b);
        outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
        outbind_set_proto(&b, d600);
        CHECK(outbind_toggle(&b, idx(0)));
        outbind_set_proto(&b, servo);
        CHECK(outbind_toggle(&b, idx(2)));
        bind_reading_t r;
        read_back(&b, &r);
        outputs_screen_set_reading(&r);
        CHECK(outputs_screen_editable());
        for (uint8_t p = 0; p < OUTBIND_PROTOS; ++p) {
            outputs_screen_select(p);
            outputs_screen_invalidate();
            scr()->render(&c, 0);
            if (p != d600 && !holder_inked(&c, 0, UI_TEXT)) {
                T_FAIL("language %d, protocol %u: GP0's DSHOT600 is dim", l,
                       (unsigned)p);
            }
            if (p != servo && !holder_inked(&c, 2, UI_TEXT)) {
                T_FAIL("language %d, protocol %u: GP2's SERVO PWM is dim", l,
                       (unsigned)p);
            }
            /* A free pin's pad number stays faint. */
            CHECK(!holder_inked(&c, 4, UI_TEXT));
        }
        outputs_screen_select(servo);
        outputs_screen_invalidate();
        scr()->render(&c, 0);
        char line[32];
        CHECK_EQ(outputs_screen_cell(idx(18), line, sizeof(line)),
                 OUTPUTS_CELL_HELD);
        CHECK(!holder_inked(&c, 18, UI_TEXT));
        CHECK(holder_inked(&c, 18, UI_TEXT_DIM));
        /* The binding not confirmed: dim. */
        outputs_screen_select(servo);
        bind_reading_t none;
        (void)bind_link_classify(&none, OUTBIND_BOARD_PICO_HEADER, NULL, NULL);
        outputs_screen_set_reading(&none);
        CHECK(!outputs_screen_editable());
        outputs_screen_invalidate();
        scr()->render(&c, 0);
        CHECK(!holder_inked(&c, 0, UI_TEXT));
        CHECK(holder_inked(&c, 0, UI_TEXT_DIM));
    }
    ui_text_set_language(UI_LANG_EN);
}

/*
 * A write the IOmcu refused with a cause says it on the reason line of
 * both views, in both languages, while the result reads REFUSED and no
 * other line stands.  No cause (an IOmcu before 4.38) and a number this
 * build has no text for say nothing.  On the board view every cause wraps
 * into 35 cells and 17 (350px and 170px of 10 x 20).
 */
TEST_CASE(a_refused_write_says_its_cause_on_the_reason_line)
{
    char pk[96];
    fresh();
    ui_text_set_language(UI_LANG_EN);
    choose_named("SERVO PWM");
    picker_screen_set_binding(outputs_screen_binding());
    picker_screen_follow(outputs_screen_binding()->proto, true);
    CHECK_STR_EQ(reason(), "");
    outputs_screen_set_result(OUTPUTS_REFUSED);
    outputs_screen_set_why(LINK_BW_NONE);
    CHECK_STR_EQ(reason(), "");
    outputs_screen_set_why(LINK_BW_SILICON);
    CHECK_STR_EQ(reason(), "NO ROOM FOR ONE MORE PROTOCOL: SWITCH ONE OFF");
    CHECK(picker_screen_reason(pk, sizeof(pk)));
    CHECK_STR_EQ(pk, "NO ROOM FOR ONE MORE PROTOCOL: SWITCH ONE OFF");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(reason(), "KEIN PLATZ FÜR NOCH EIN PROTOKOLL: SCHALTE EINS AUS");
    ui_text_set_language(UI_LANG_EN);

    /* Another line stands first, and the cause goes with the result. */
    choose_named("OFF");
    CHECK_STR_EQ(reason(), "CHOOSE A PROTOCOL, THEN TAP PINS");
    choose_named("SERVO PWM");
    outputs_screen_set_result(OUTPUTS_OK);
    CHECK_STR_EQ(reason(), "");
    outputs_screen_set_result(OUTPUTS_REFUSED);
    outputs_screen_set_why((uint8_t)LINK_BW_COUNT);
    CHECK_STR_EQ(reason(), "");
    outputs_screen_set_why(200u);
    CHECK_STR_EQ(reason(), "");

    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        for (uint8_t w = 1u; w < (uint8_t)LINK_BW_COUNT; ++w) {
            static gfx_color_t px[720 * 48];
            gfx_canvas_t c = { px, 720, 48, 720, { 0, 0, 720, 48 } };
            memset(px, 0, sizeof(px));
            outputs_screen_set_why(w);
            if (reason()[0] == '\0') {
                T_FAIL("language %d: cause %u has no text", l, (unsigned)w);
            }
            (void)outputs_wrap(&c, gfx_rect_make(0, 0, 350, 20), 22,
                               reason(), 2, &gfx_font_10x20,
                               GFX_RGB(255, 255, 255), false);
            for (int y = 0; y < 48; ++y) {
                for (int x = (y < 22) ? 350 : 170; x < 720; ++x) {
                    if (px[y * 720 + x] != 0) {
                        T_FAIL("language %d: \"%s\" leaves its room", l,
                               reason());
                        y = 48;
                        break;
                    }
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    outputs_screen_set_why(LINK_BW_NONE);
    outputs_screen_set_result(OUTPUTS_IDLE);
}

int main(void)
{
    /* The IOmcu reports S.BUS output: its two entries are in the list. */
    outbind_set_sbus(true);
    RUN(the_longest_protocol_name_fits_the_list_and_a_cell);
    RUN(a_selection_from_the_picker_is_a_pick);
    RUN(an_empty_read_back_does_not_clear_the_chosen_protocol);
    RUN(a_protocol_named_from_outside_lands_over_the_one_on_screen);
    RUN(a_second_protocol_survives_the_read_back);
    RUN(a_change_of_board_takes_the_protocol_with_it);
    RUN(a_pick_made_for_one_board_is_not_carried_to_another);
    RUN(every_state_renders_without_reading_off_the_canvas);
    RUN(a_board_that_can_take_nothing_says_why);
    RUN(a_protocol_that_has_all_its_pins_says_so);
    RUN(the_binding_survives_being_set_from_outside);
    RUN(a_protocol_index_from_outside_cannot_run_off_the_table);
    RUN(null_events_are_refused_rather_than_dereferenced);
    RUN(every_two_line_string_of_the_column_breaks_into_two);
    RUN(a_number_goes_down_with_the_word_before_it);
    RUN(a_cell_names_its_pin_gpio_and_its_number);
    RUN(a_held_cells_holder_line_is_full_ink_in_every_protocol_view);
    RUN(a_refused_write_says_its_cause_on_the_reason_line);
    return test_summary("outputs_screen_draw");
}
