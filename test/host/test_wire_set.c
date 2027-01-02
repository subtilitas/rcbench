/**
 * @file
 * @brief The rules over the programmer families (shared/outputs/wire_set.c), on
 *         the facts the real ports answer (<name>_port_facts() of kst_port.c,
 *         hitec_port.c, esc_port.c and yge_port.c).
 *
 * Under test: every rule against the expression that names each family by
 * hand, over every combination of the four ports' states, pins, writes and
 * frames; each fact of a port under its own name; the masks the IOmcu's ports_exclusive() hands out, with each of a
 * receiver session, a firmware update, a PD mini not attached, a rail that
 * refuses and a port the rail refuses; the hold of the SUPPLY page and of
 * PROG_SUPPLY with and without a supply of the ports' own; the session flag
 * of the PASS page.  The kind of every family.  Each family's own hold and
 * write by itself, on the family's own port.
 *
 * Two places where a family is left out on purpose, by name:
 * - an ESC or a YGE frame does not hold an OFF back (frame_out);
 * - rsn_esc_open_ok() reads the servo families only (wire_servo_quiet()):
 *   the ESC_WIRE page refuses the OPEN before it while YGE has a port.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "esc_port.h"
#include "hitec_port.h"
#include "kst_port.h"
#include "link_pages_esc.h"
#include "link_pages_hitec.h"
#include "link_pages_kst.h"
#include "link_pages_prog.h"
#include "link_pages_yge.h"
#include "rx_port.h"
#include "wire_set.h"
#include "yge_port.h"

/** @brief The clock every fact is read at, ms. */
#define NOW 1000u

static kst_port_t   g_kst;
static hitec_port_t g_hitec;
static esc_port_t   g_esc;
static yge_port_t   g_yge;

/** @brief The facts as the IOmcu's ports_facts() reads them. */
static void read_facts(wire_facts_t f[WIRE_COUNT])
{
#define READ(name, NAME, kind) \
    name##_port_facts(&g_##name, NOW, &f[WIRE_##NAME]);
    WIRE_FAMILIES(READ)
#undef READ
}

/** @brief The KST port's states: PWM or held, port 0 or 3, the pin, a write's
 *         tail, a frame.  @return false past the last */
static bool set_kst(unsigned i)
{
    memset(&g_kst, 0, sizeof(g_kst));
    g_kst.state = (uint8_t)((i & 1u) != 0u ? LINK_KST_PROGRAMMING
                                           : LINK_KST_PWM);
    g_kst.port = (i & 2u) != 0u ? 3u : 0u;
    g_kst.has_pin = (i & 4u) != 0u ? 1u : 0u;
    g_kst.tail = (i & 8u) != 0u ? 1u : 0u;
    g_kst.running = (i & 16u) != 0u ? 1u : 0u;
    return i < 32u;
}

/** @brief The HITEC port's: free, open or busy with an answer awaited.
 *  @return false past the last */
static bool set_hitec(unsigned i)
{
    static const uint8_t k_state[] = { LINK_HITEC_FREE, LINK_HITEC_OPEN,
                                       LINK_HITEC_BUSY };

    memset(&g_hitec, 0, sizeof(g_hitec));
    if (i >= 24u) {
        return false;
    }
    g_hitec.state = k_state[i / 8u];
    g_hitec.port = (i & 1u) != 0u ? 3u : 1u;
    g_hitec.has_pin = (i & 2u) != 0u ? 1u : 0u;
    g_hitec.more = (i & 4u) != 0u ? 1u : 0u;
    g_hitec.xfer.answer = 1u;
    return true;
}

/** @brief The ESC_WIRE page's: free or open, port 0, port 3 or slot 2, the
 *         pin, a write's tail.  @return false past the last */
static bool set_esc(unsigned i)
{
    static const uint16_t k_target[] = { LINK_EW_TARGET_PORT,
                                         LINK_EW_TARGET_PORT | 3u, 2u };

    memset(&g_esc, 0, sizeof(g_esc));
    if (i >= 24u) {
        return false;
    }
    g_esc.target = k_target[i / 8u];
    g_esc.pin = 20u;
    g_esc.state = (uint8_t)((i & 1u) != 0u ? LINK_ESC_OPEN : LINK_ESC_FREE);
    g_esc.has_pin = (i & 2u) != 0u;
    g_esc.tail = (i & 4u) != 0u;
    return true;
}

/** @brief The YGE_PROG page's: free or open, port 0 or 3, the pin, a write.
 *  @return false past the last */
static bool set_yge(unsigned i)
{
    memset(&g_yge, 0, sizeof(g_yge));
    g_yge.state = (uint8_t)((i & 1u) != 0u ? LINK_YGE_OPEN : LINK_YGE_FREE);
    g_yge.port = (i & 2u) != 0u ? 3u : 0u;
    g_yge.has_pin = (i & 4u) != 0u;
    g_yge.ses.wrote = (i & 8u) != 0u;
    g_yge.ses.state = OY_ST_WRITE;
    return i < 16u;
}

/** @brief The rules as expressions that name every family. */
typedef struct {
    uint8_t  kst, hitec, esc, yge; /* the quiet masks */
    bool     kst_held, hitec_held, esc_held, yge_held;
    bool     servo_wr, esc_wr, yge_wr, frame;
} by_hand_t;

static by_hand_t by_hand(void)
{
    const by_hand_t h = {
        .kst = kst_port_quiet_mask(&g_kst),
        .hitec = hitec_port_quiet_mask(&g_hitec),
        .esc = esc_port_quiet_mask(&g_esc),
        .yge = yge_port_quiet_mask(&g_yge),
        .kst_held = kst_port_state(&g_kst) != LINK_KST_PWM,
        .hitec_held = hitec_port_supply_hold(&g_hitec),
        .esc_held = esc_port_supply_hold(&g_esc),
        .yge_held = yge_port_supply_hold(&g_yge),
        .servo_wr = kst_port_writing(&g_kst) || hitec_port_writing(&g_hitec),
        .esc_wr = esc_port_writing(&g_esc),
        .yge_wr = yge_port_writing(&g_yge),
        .frame = kst_port_frame_out(&g_kst)
                 || hitec_port_frame_out(&g_hitec, NOW),
    };
    return h;
}

/** @brief The masks and the holds.  @return true when all agree */
static bool same_reads(const wire_facts_t f[WIRE_COUNT], const by_hand_t *h)
{
    const bool session =
        (h->kst | kst_port_pin_mask(&g_kst) | h->hitec
         | hitec_port_pin_mask(&g_hitec) | esc_port_pin_mask(&g_esc)) != 0u
        || h->esc_held || esc_port_pins(&g_esc) != 0u
        || (h->yge | yge_port_pin_mask(&g_yge)) != 0u;

    return wire_quiet(f) == (uint8_t)(h->kst | h->hitec | h->esc | h->yge)
           && wire_pins(f) == (uint8_t)(kst_port_pin_mask(&g_kst)
                                        | hitec_port_pin_mask(&g_hitec)
                                        | esc_port_pin_mask(&g_esc)
                                        | yge_port_pin_mask(&g_yge))
           && wire_servo_quiet(f) == (uint8_t)(h->kst | h->hitec)
           && wire_port_quiet(f) == (uint8_t)(h->kst | h->hitec | h->yge)
           && wire_esc_port_quiet(f) == h->yge
           && wire_slot_pins(f) == esc_port_pins(&g_esc)
           && wire_target_pins(f) == esc_port_target_pins(&g_esc)
           && wire_esc_held(f) == (h->esc_held || h->yge_held)
           && wire_slot_held(f) == h->esc_held
           && wire_held(f) == (h->kst_held || h->hitec_held || h->esc_held
                               || h->yge_held)
           && wire_writing(f) == (h->servo_wr || h->esc_wr || h->yge_wr)
           && wire_session(f) == session
           && wire_open_ports(f) == (uint8_t)(h->kst | h->hitec | h->yge
                                              | (h->esc_held ? 0xFFu : 0u));
}

/** @brief The masks each page is refused by.  @return true when all agree */
static bool same_others(const wire_facts_t f[WIRE_COUNT], const by_hand_t *h,
                        const wire_bench_t *b)
{
    const uint8_t esc = h->esc_held ? 0xFFu : 0u;
    const uint8_t yge = h->yge_held ? 0xFFu : 0u;
    const uint8_t rx = b->rx || b->bustel ? 0xFFu : 0u;
    const uint8_t update = b->update ? 0xFFu : 0u;
    const uint8_t servo = (uint8_t)(h->kst | h->hitec);

    return wire_others(f, WIRE_KST, b)
               == (uint8_t)(h->hitec | esc | yge | rx | update | b->rail)
           && wire_others(f, WIRE_HITEC, b)
                  == (uint8_t)(h->kst | esc | yge | rx | update | b->rail)
           && wire_others(f, WIRE_ESC, b)
                  == (uint8_t)(servo | h->yge | (b->update ? 0x80u : 0u)
                               | (b->attach ? 0x40u : 0u)
                               | (b->bec ? 0x20u : 0u)
                               | (rx & 0x10u))
           && wire_others(f, WIRE_YGE, b)
                  == yge_port_others((uint8_t)(servo | rx), esc != 0u,
                                     b->attach, b->update, b->rail)
           && wire_rx_others(f, b)
                  == (uint8_t)(rx_port_others(servo, esc != 0u, yge != 0u,
                                              b->update, b->rail)
                               | (b->bustel ? RX_PORT_OTHER_ALL : 0u))
           && wire_bustel_others(f, b)
                  == (uint8_t)(rx_port_others(servo, esc != 0u, yge != 0u,
                                              b->update, b->rail)
                               | (b->rx ? RX_PORT_OTHER_ALL : 0u));
}

/** @brief The two supplies.  @return true when all agree */
static bool same_supply(const wire_facts_t f[WIRE_COUNT], const by_hand_t *h,
                        bool own)
{
    const wire_supply_t s = wire_supply(f, own);
    const bool hold = h->kst_held || h->hitec_held;
    const bool esc = h->esc_held || h->yge_held;

    return s.hold == ((!own && hold) || esc)
           && s.writing == ((!own && h->servo_wr) || h->esc_wr || h->yge_wr)
           && s.frame == (!own && h->frame)
           && s.own_hold == ((own && hold) || esc)
           && s.own_writing == (own && h->servo_wr)
           && s.own_frame == (own && h->frame);
}

TEST_CASE(each_fact_is_the_one_its_name_says)
{
    /* A different value in each. */
    const wire_facts_t a = wire_facts(1u, 2u, 4u, 8u, true, false, false);
    const wire_facts_t b = wire_facts(1u, 2u, 4u, 8u, false, true, false);
    const wire_facts_t c = wire_facts(1u, 2u, 4u, 8u, false, false, true);

    CHECK_EQ(a.quiet, 1u);
    CHECK_EQ(a.pins, 2u);
    CHECK_EQ(a.slot_pins, 4u);
    CHECK_EQ(a.target_pins, 8u);
    CHECK(a.held && !a.writing && !a.frame_out);
    CHECK(!b.held && b.writing && !b.frame_out);
    CHECK(!c.held && !c.writing && c.frame_out);
}

TEST_CASE(every_familys_port_gives_each_fact_its_own_answer)
{
    /* States in which the two masks differ, a family: quiet without the
     * pin, and the pin without quiet.  A fact swapped in a port's
     * <name>_port_facts() reads wrong there. */
    unsigned quiet_only[WIRE_COUNT] = { 0u };
    unsigned pin_only[WIRE_COUNT] = { 0u };

    for (unsigned i = 0u; i < 32u; ++i) {
        wire_facts_t f[WIRE_COUNT];

#define SET(name, NAME, kind) (void)set_##name(i);
        WIRE_FAMILIES(SET)
#undef SET
        read_facts(f);
#define SAME(name, NAME, kind)                                              \
        CHECK_EQ(f[WIRE_##NAME].quiet, name##_port_quiet_mask(&g_##name));  \
        CHECK_EQ(f[WIRE_##NAME].pins, name##_port_pin_mask(&g_##name));     \
        CHECK_EQ(f[WIRE_##NAME].writing, name##_port_writing(&g_##name));
        WIRE_FAMILIES(SAME)
#undef SAME
        for (unsigned w = 0u; w < (unsigned)WIRE_COUNT; ++w) {
            quiet_only[w] += f[w].quiet != 0u && f[w].pins == 0u ? 1u : 0u;
            pin_only[w] += f[w].quiet == 0u && f[w].pins != 0u ? 1u : 0u;
        }
    }
    for (unsigned w = 0u; w < (unsigned)WIRE_COUNT; ++w) {
        CHECK(quiet_only[w] != 0u);
        CHECK(pin_only[w] != 0u);
    }
}

TEST_CASE(every_rule_reads_as_the_families_named_by_hand)
{
    static const uint8_t k_rail[] = { 0u, 0x01u, 0x0Fu };
    unsigned n = 0u;
    unsigned bad = 0u;

    for (unsigned k = 0u; set_kst(k); ++k) {
        for (unsigned t = 0u; set_hitec(t); ++t) {
            for (unsigned e = 0u; set_esc(e); ++e) {
                for (unsigned y = 0u; set_yge(y); ++y) {
                    wire_facts_t f[WIRE_COUNT];
                    const by_hand_t h = by_hand();
                    /* The bench's 192 settings go round over the ports'
                     * states, one further in every round. */
                    const unsigned c = (n * 17u + n / 192u) % 192u;
                    const wire_bench_t b = {
                        .rx = (c & 1u) != 0u,
                        .update = (c & 2u) != 0u,
                        .attach = (c & 4u) != 0u,
                        .bec = (c & 8u) != 0u,
                        .rail = k_rail[c / 32u % 3u],
                        .bustel = c >= 96u,
                    };
                    read_facts(f);
                    bad += same_reads(f, &h) ? 0u : 1u;
                    bad += same_others(f, &h, &b) ? 0u : 1u;
                    bad += same_supply(f, &h, false) ? 0u : 1u;
                    bad += same_supply(f, &h, true) ? 0u : 1u;
                    ++n;
                }
            }
        }
    }
    CHECK_EQ(n, 32u * 24u * 24u * 16u);
    CHECK_EQ(bad, 0u);
}

TEST_CASE(the_list_names_four_families_and_their_kinds)
{
    CHECK_EQ(WIRE_COUNT, 4);
    CHECK_EQ(wire_kind(WIRE_KST), WIRE_SERVO);
    CHECK_EQ(wire_kind(WIRE_HITEC), WIRE_SERVO);
    CHECK_EQ(wire_kind(WIRE_ESC), WIRE_ESC_ANY);
    CHECK_EQ(wire_kind(WIRE_YGE), WIRE_ESC_PORT);
    CHECK_EQ(wire_kind(WIRE_COUNT), WIRE_SERVO);
}

/** @brief Every port free. */
static void all_free(void)
{
    (void)set_kst(0u);
    (void)set_hitec(0u);
    (void)set_esc(0u);
    (void)set_yge(0u);
}

TEST_CASE(each_familys_session_by_itself_counts)
{
    for (unsigned who = 0u; who <= (unsigned)WIRE_COUNT; ++who) {
        wire_facts_t f[WIRE_COUNT];

        all_free();
        /* Held, with a write under way. */
        g_kst.state = (uint8_t)(who == (unsigned)WIRE_KST
                                    ? LINK_KST_PROGRAMMING : LINK_KST_PWM);
        g_kst.tail = who == (unsigned)WIRE_KST ? 1u : 0u;
        if (who == (unsigned)WIRE_HITEC) {
            (void)set_hitec(8u + 4u);
        }
        if (who == (unsigned)WIRE_ESC) {
            (void)set_esc(16u + 1u + 4u);       /* on output slot 2 */
        }
        if (who == (unsigned)WIRE_YGE) {
            (void)set_yge(1u + 8u);
        }
        read_facts(f);
        const bool one = who < (unsigned)WIRE_COUNT;
        CHECK_EQ(wire_held(f), one);
        CHECK_EQ(wire_writing(f), one);
        CHECK_EQ(wire_session(f), one);
        CHECK_EQ(wire_quiet(f) != 0u, one);
        CHECK_EQ(wire_open_ports(f) != 0u, one);
        CHECK_EQ(wire_supply(f, false).hold, one);
        CHECK_EQ(wire_supply(f, false).writing, one);
        CHECK_EQ(wire_supply(f, true).own_hold, one);
        for (unsigned me = 0u; me < (unsigned)WIRE_COUNT; ++me) {
            const wire_bench_t b = { 0 };
            CHECK_EQ(wire_others(f, (wire_family_t)me, &b) != 0u,
                     one && me != who);
        }
    }
}

TEST_CASE(a_line_that_still_has_its_pin_is_a_session)
{
    /* FLAGS bit 1 of the PASS page: its line's edges flood the capture. */
    wire_facts_t f[WIRE_COUNT];

    all_free();
    g_kst.has_pin = 1u;                 /* back in PWM, the pin not yet */
    read_facts(f);
    CHECK(wire_session(f));
    all_free();
    g_hitec.has_pin = 1u;
    read_facts(f);
    CHECK(wire_session(f));
    all_free();
    g_esc.target = 2u;                  /* on an output slot, FREE */
    g_esc.has_pin = true;
    g_esc.pin = 20u;
    read_facts(f);
    CHECK_EQ(wire_pins(f), 0u);
    CHECK(wire_session(f));
    all_free();
    g_yge.has_pin = true;
    read_facts(f);
    CHECK(wire_session(f));
    all_free();
    read_facts(f);
    CHECK(!wire_session(f));
}

TEST_CASE(a_port_that_is_not_there_holds_nothing)
{
    wire_facts_t f[WIRE_COUNT];

    kst_port_facts(NULL, NOW, &f[WIRE_KST]);
    hitec_port_facts(NULL, NOW, &f[WIRE_HITEC]);
    esc_port_facts(NULL, NOW, &f[WIRE_ESC]);
    yge_port_facts(NULL, NOW, &f[WIRE_YGE]);
    CHECK(!wire_session(f));
    CHECK(!wire_writing(f));
    CHECK(!wire_supply(f, false).frame);
}

TEST_CASE(a_firmware_update_keeps_every_family_out)
{
    const wire_bench_t b = { .update = true };
    wire_facts_t f[WIRE_COUNT];

    all_free();
    read_facts(f);
    for (unsigned me = 0u; me < (unsigned)WIRE_COUNT; ++me) {
        CHECK((wire_others(f, (wire_family_t)me, &b) & 0xF0u) != 0u);
    }
    for (unsigned port = 0u; port < LINK_PG_PORTS_MAX; ++port) {
        CHECK((wire_others(f, WIRE_KST, &b) & (1u << port)) != 0u);
        CHECK((wire_others(f, WIRE_HITEC, &b) & (1u << port)) != 0u);
    }
}

int main(void)
{
    RUN(each_fact_is_the_one_its_name_says);
    RUN(every_familys_port_gives_each_fact_its_own_answer);
    RUN(every_rule_reads_as_the_families_named_by_hand);
    RUN(the_list_names_four_families_and_their_kinds);
    RUN(each_familys_session_by_itself_counts);
    RUN(a_line_that_still_has_its_pin_is_a_session);
    RUN(a_port_that_is_not_there_holds_nothing);
    RUN(a_firmware_update_keeps_every_family_out);
    return test_summary("wire_set");
}
