/*
 * The panel's update of its IOmcu as a sequence (shared/fwupdate/fw_cu.c).
 *
 * The failures this is about: an update that starts under the panel's own
 * install or radio; one that starts for an image replaced since the hold; one
 * that does not take the link down before its first block, so the arm and the
 * supplies outlive it; one that gives up and keeps the link, the busy flag or
 * the screen; and a decline that is forgotten or never ends.
 *
 * link_uph_step() is a stub that ends as the case says; the blocks are
 * test_link_update's.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "fw_cu.h"

static const uint8_t k_bytes[64];

/** @brief The bench around the sequence. */
static struct {
    uint32_t  now;
    uint32_t  step_ms;     /* a step's time                               */
    unsigned  steps_left;  /* steps until the run ends                    */
    uint8_t   result;      /* and how                                     */
    unsigned  steps, own_steps;
    unsigned  downs, backs, publishes;
    unsigned  steps_at_down;
    bool      may, busy, busy_at_may;
    unsigned  mays;
    bool      have, have_la, on_rbmod;
    unsigned  said[FW_CU_SAY_FAILED + 1];
    fw_cu_say_t last;
    fw_cu_view_t v;
} b;
static fw_cu_t    c;
static fw_cu_in_t in;

static bool io_image(void *ctx, uint16_t board, bool la,
                     fw_coproc_image_t *out)
{
    (void)ctx;
    if (board != 1u || !(la ? b.have_la : b.have)) {
        return false;
    }
    *out = (fw_coproc_image_t){ board, k_bytes, la ? 48u : 64u };
    return true;
}

static bool io_rbmod(void *ctx, uint16_t board, bool la,
                     fw_coproc_image_t *out)
{
    (void)ctx;
    if (!b.on_rbmod || la || board != 1u) {
        return false;
    }
    *out = (fw_coproc_image_t){ 2u, k_bytes, 32u };
    return true;
}

static void io_busy(void *ctx, bool on)
{
    (void)ctx;
    b.busy = on;
}

static bool io_may(void *ctx)
{
    (void)ctx;
    ++b.mays;
    b.busy_at_may = b.busy;
    return b.may;
}

static link_uph_phase_t io_step(void *ctx, link_uph_t *u, bool own)
{
    (void)ctx;
    ++b.steps;
    b.own_steps += own ? 1u : 0u;
    b.now += b.step_ms;
    if (b.steps_left > 1u) {
        --b.steps_left;
        u->phase = LINK_UPH_BUY;
        u->block = (uint16_t)b.own_steps;
        u->blocks = 64u;
        return u->phase;
    }
    u->phase = LINK_UPH_DONE;
    u->result = b.result;
    return LINK_UPH_DONE;
}

static uint32_t io_now(void *ctx)
{
    (void)ctx;
    return b.now;
}

static void io_down(void *ctx)
{
    (void)ctx;
    ++b.downs;
    b.steps_at_down = b.own_steps;
}

static void io_back(void *ctx)
{
    (void)ctx;
    ++b.backs;
}

static void io_publish(void *ctx, const fw_cu_view_t *v)
{
    (void)ctx;
    ++b.publishes;
    b.v = *v;
}

static void io_say(void *ctx, fw_cu_say_t what)
{
    (void)ctx;
    ++b.said[what];
    b.last = what;
}

static const cu_version_t k_v1 = { 0u, 24u, 0u, 0u };
static const cu_version_t k_v2 = { 0u, 24u, 1u, 0u };

static void fresh(void)
{
    static const fw_cu_io_t k_io = {
        io_image, io_rbmod, io_busy, io_may, io_step, io_now, io_down,
        io_back, io_publish, io_say, NULL,
    };
    memset(&b, 0, sizeof(b));
    memset(&in, 0, sizeof(in));
    b.now = 0xFFFFFFF0u;           /* the clock wraps in every case */
    b.step_ms = 1u;
    b.may = b.have = b.have_la = true;
    in.link_up = true;
    fw_cu_init(&c, &k_io);
}

/** @brief A pass; the busy flag is the state's after each. */
static bool pass(void)
{
    const bool holds = fw_cu_pass(&c, &in);
    in.said = in.unsaid = false;
    CHECK_EQ(b.busy, c.state == FW_CU_UPDATING
                     || c.state == FW_CU_CONFIRMING);
    CHECK_EQ(holds, c.state == FW_CU_UPDATING);
    return holds;
}

/** @brief The next run ends after @p n steps with @p result. */
static void ends(unsigned n, uint8_t result)
{
    b.steps_left = n;
    b.result = result;
}

/** @brief A link-up of board 1, its check ended with @p result. */
static void link_up(cu_version_t v, uint8_t result)
{
    CHECK(fw_cu_answered(&c, 1u, false));
    fw_cu_check(&c, v);
    CHECK_EQ(c.state, FW_CU_CHECKING);
    CHECK_EQ(b.v.check, CU_CHECK_RUNNING);
    CHECK(!b.v.offered);
    ends(2u, result);
    (void)pass();
    CHECK_EQ(c.state, FW_CU_CHECKING);
    (void)pass();
}

/** @brief Another build runs and its update is on offer. */
static void offered(void)
{
    fresh();
    link_up(k_v1, LINK_UPH_DIFFERENT);
    CHECK_EQ(c.state, FW_CU_OFFERED);
    CHECK(b.v.offered);
}

/** @brief A START held for the offer the render side sees. */
static void start(void)
{
    in.start_gen = b.v.offer_gen;
    ++in.starts;
}

TEST_CASE(a_check_ends_in_what_it_found)
{
    static const struct {
        uint8_t result;
        fw_cu_state_t st;
        cu_check_t check;
        fw_cu_say_t said;
    } k[] = {
        { LINK_UPH_SAME, FW_CU_IDLE, CU_CHECK_SAME, FW_CU_SAY_SAME },
        { LINK_UPH_DIFFERENT, FW_CU_OFFERED, CU_CHECK_DIFFERENT,
          FW_CU_SAY_OFFERED },
        { LINK_UPH_TRIAL, FW_CU_CONFIRMING, CU_CHECK_UPDATING,
          FW_CU_SAY_TRIAL },
        { LINK_UPH_NEEDS_USB, FW_CU_IDLE, CU_CHECK_USB, FW_CU_SAY_CHECK_USB },
        { LINK_UPH_NO_ANSWER, FW_CU_IDLE, CU_CHECK_FAILED,
          FW_CU_SAY_CHECK_FAILED },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        fresh();
        link_up(k_v1, k[i].result);
        CHECK_EQ(c.state, k[i].st);
        CHECK_EQ(b.v.check, k[i].check);
        CHECK_EQ(b.said[k[i].said], 1u);
        CHECK_EQ(b.v.offered, k[i].st == FW_CU_OFFERED);
        CHECK_EQ(memcmp(&b.v.running, &k_v1, sizeof(k_v1)), 0);
        CHECK_EQ(b.downs, 0u);     /* the check shares the poll's link */
        CHECK_EQ(b.own_steps, 0u);
    }
    /* No image for the board: no check, and no other board's image. */
    fresh();
    link_up(k_v1, LINK_UPH_SAME);
    CHECK_EQ(c.img.len, 64u);
    CHECK(fw_cu_answered(&c, 7u, false));
    fw_cu_check(&c, k_v1);
    CHECK_EQ(c.state, FW_CU_IDLE);
    CHECK_EQ(b.v.check, CU_CHECK_NO_BOARD);
    CHECK_EQ(c.img.len, 0u);
    /* The logic analyser image with none carried says nothing of the board. */
    b.have_la = false;
    CHECK(fw_cu_answered(&c, 1u, true));
    fw_cu_check(&c, k_v1);
    CHECK_EQ(b.v.check, CU_CHECK_NONE);
    CHECK_EQ(b.last, FW_CU_SAY_LA_UNCHECKED);
}

TEST_CASE(an_image_on_trial_is_bought_and_checked_again)
{
    fresh();
    link_up(k_v1, LINK_UPH_TRIAL);
    ends(1u, LINK_UPH_UPDATED);
    CHECK(!pass());
    CHECK_EQ(b.last, FW_CU_SAY_KEPT);
    CHECK_EQ(c.state, FW_CU_CHECKING);
    CHECK_EQ(b.v.check, CU_CHECK_RUNNING);

    fresh();
    link_up(k_v1, LINK_UPH_TRIAL);
    ends(1u, LINK_UPH_NO_ANSWER);
    CHECK(!pass());
    CHECK_EQ(b.last, FW_CU_SAY_NOT_KEPT);
    CHECK_EQ(c.state, FW_CU_IDLE);
    CHECK_EQ(b.v.check, CU_CHECK_FAILED);
}

TEST_CASE(a_start_takes_the_link_down_before_its_first_block)
{
    offered();
    const uint32_t gen = b.v.offer_gen;
    CHECK(!pass());                        /* nothing asked */
    start();
    ends(1000u, LINK_UPH_UPDATED);
    const unsigned pubs = b.publishes;
    CHECK(pass());
    CHECK(b.busy_at_may);                  /* busy before the question */
    CHECK_EQ(b.said[FW_CU_SAY_STARTED], 1u);
    CHECK_EQ(b.v.check, CU_CHECK_UPDATING);
    /* The START taken and the update in one view. */
    CHECK_EQ(b.publishes, pubs + 2u);
    CHECK(b.v.active && !b.v.offered);
    CHECK_EQ(b.v.starts_taken, 1u);
    CHECK_EQ(b.v.offer_gen, gen);
    CHECK_EQ(b.own_steps, 0u);
    CHECK_EQ(b.downs, 0u);
    CHECK(pass());
    CHECK_EQ(b.downs, 1u);
    CHECK_EQ(b.steps_at_down, 0u);
    /* A slice of FW_CU_SLICE_MS, then the control task's own work. */
    CHECK_EQ(b.own_steps, FW_CU_SLICE_MS);
    CHECK(b.v.active);
    CHECK_EQ(b.v.phase, LINK_UPH_BUY);
    CHECK_EQ(b.v.block, FW_CU_SLICE_MS);   /* the screen's progress */
    CHECK_EQ(b.v.blocks, 64u);
    CHECK(pass());
    CHECK_EQ(b.v.block, 2u * FW_CU_SLICE_MS);
    CHECK_EQ(b.downs, 1u);
    CHECK_EQ(b.own_steps, 2u * FW_CU_SLICE_MS);
    /* An identity answer under it changes nothing. */
    CHECK(!fw_cu_answered(&c, 7u, true));
    fw_cu_check(&c, k_v2);
    CHECK_EQ(c.board, 1u);
    CHECK_EQ(c.state, FW_CU_UPDATING);
}

/* Every way an update gives up: the link is the poll's again in that pass,
 * nothing stays busy, and the next link-up offers it anew. */
TEST_CASE(every_end_gives_the_link_back)
{
    for (unsigned r = 0u; r <= LINK_UPH_UPDATED; ++r) {
        offered();
        start();
        ends(5u, (uint8_t)r);
        CHECK(pass());
        CHECK(!pass());
        CHECK_EQ(c.state, FW_CU_IDLE);
        CHECK_EQ(b.backs, 1u);
        CHECK(!b.v.active);
        CHECK(!b.v.offered);
        CHECK_EQ(b.v.check, CU_CHECK_NONE);
        CHECK_EQ(b.last, r == LINK_UPH_UPDATED     ? FW_CU_SAY_UPDATED
                         : r == LINK_UPH_NEEDS_USB ? FW_CU_SAY_NEEDS_USB
                                                   : FW_CU_SAY_FAILED);
        const unsigned steps = b.steps;
        CHECK(!pass());
        CHECK_EQ(b.steps, steps);
        link_up(k_v1, LINK_UPH_DIFFERENT);
        CHECK(b.v.offered);
        /* The next update takes the link down once more. */
        start();
        ends(1u, LINK_UPH_UPDATED);
        CHECK(pass());
        CHECK(!pass());
        CHECK_EQ(b.downs, 2u);
    }
}

TEST_CASE(a_start_refused_is_spent_and_offered_again)
{
    offered();
    const uint32_t gen = b.v.offer_gen;
    b.may = false;                 /* the radio on, or the panel installs */
    start();
    CHECK(!pass());
    CHECK(b.busy_at_may);
    CHECK_EQ(b.last, FW_CU_SAY_START_REFUSED);
    CHECK_EQ(c.state, FW_CU_OFFERED);
    CHECK_EQ(b.v.starts_taken, 1u);
    CHECK(b.v.offered);
    CHECK_EQ(b.v.offer_gen, gen + 1u);
    b.may = true;
    CHECK(!pass());                /* spent: it does not start later */
    CHECK_EQ(b.mays, 1u);
    CHECK_EQ(b.downs, 0u);

    /* Held for the offer before: spent without the question. */
    in.start_gen = gen;
    ++in.starts;
    CHECK(!pass());
    CHECK_EQ(b.last, FW_CU_SAY_START_OLD);
    CHECK_EQ(b.mays, 1u);
    CHECK(b.v.offered);

    /* Given while nothing is offered: spent. */
    fresh();
    in.starts = 3u;
    CHECK(!pass());
    CHECK_EQ(b.v.starts_taken, 3u);
    CHECK(!b.v.offered);
    link_up(k_v1, LINK_UPH_DIFFERENT);
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_OFFERED);
}

TEST_CASE(a_decline_holds_for_its_version_and_still_starts)
{
    offered();
    in.declined_gen = b.v.offer_gen;
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_DECLINED);
    CHECK(!b.v.offered);
    link_up(k_v1, LINK_UPH_DIFFERENT);
    CHECK_EQ(c.state, FW_CU_DECLINED);
    CHECK_EQ(b.last, FW_CU_SAY_WAS_DECLINED);
    CHECK(!b.v.offered);
    /* A refused START leaves it declined. */
    b.may = false;
    start();
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_DECLINED);
    CHECK(!b.v.offered);
    /* Another version is another offer; the old decline is not for it. */
    link_up(k_v2, LINK_UPH_DIFFERENT);
    CHECK_EQ(c.state, FW_CU_OFFERED);
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_OFFERED);
    /* A declined one starts from UPDATES. */
    in.declined_gen = b.v.offer_gen;
    CHECK(!pass());
    b.may = true;
    start();
    ends(1u, LINK_UPH_UPDATED);
    CHECK(pass());
}

TEST_CASE(a_switch_is_refused_with_its_reason_or_sends_the_image)
{
    fresh();
    link_up(k_v1, LINK_UPH_SAME);
    in.switch_la = true;
    in.link_up = false;
    in.armed = true;
    b.have_la = b.may = false;
    static const fw_cu_say_t k_why[] = {
        FW_CU_SAY_NO_LINK, FW_CU_SAY_ARMED, FW_CU_SAY_NO_IMAGE,
        FW_CU_SAY_SWITCH_REFUSED,
    };
    for (unsigned i = 0u; i < 4u; ++i) {
        ++in.switches;
        CHECK(!pass());
        CHECK_EQ(b.last, k_why[i]);
        CHECK_EQ(c.state, FW_CU_IDLE);
        const unsigned said = b.said[k_why[i]];
        CHECK(!pass());                    /* once a hold */
        CHECK_EQ(b.said[k_why[i]], said);
        in.link_up = true;
        in.armed = in.armed && i < 1u;
        b.have_la = b.have_la || i >= 2u;
    }
    b.may = true;
    ++in.switches;
    ends(1u, LINK_UPH_UPDATED);
    /* Started and run in one pass: the switch is taken before the state. */
    CHECK(!pass());
    CHECK_EQ(b.downs, 1u);
    CHECK_EQ(b.last, FW_CU_SAY_LA_ON);
    CHECK_EQ(c.img.len, 48u);
    in.switch_la = false;
    ++in.switches;
    ends(1u, LINK_UPH_UPDATED);
    CHECK(!pass());
    CHECK_EQ(b.last, FW_CU_SAY_LA_OFF);
    CHECK_EQ(c.img.len, 64u);
    /* An update after a switch is an update. */
    link_up(k_v1, LINK_UPH_DIFFERENT);
    start();
    ends(1u, LINK_UPH_UPDATED);
    CHECK(pass());
    CHECK(!pass());
    CHECK_EQ(b.last, FW_CU_SAY_UPDATED);
}

TEST_CASE(a_switch_waits_for_the_check)
{
    fresh();
    CHECK(fw_cu_answered(&c, 1u, false));
    fw_cu_check(&c, k_v1);
    ends(3u, LINK_UPH_SAME);
    in.switch_la = true;
    ++in.switches;
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_CHECKING);
    CHECK_EQ(b.mays, 0u);
    CHECK(!pass());
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_IDLE);
    ends(100u, LINK_UPH_UPDATED);
    CHECK(pass());
    CHECK_EQ(c.switch_to, 1u);
}

TEST_CASE(the_carriers_image_replaces_the_generic_offer)
{
    offered();
    const uint32_t gen = b.v.offer_gen;
    in.start_gen = gen;                    /* held for the generic image */
    ++in.starts;
    b.on_rbmod = true;
    CHECK(!pass());
    CHECK_EQ(b.said[FW_CU_SAY_RBMOD], 1u);
    CHECK_EQ(b.last, FW_CU_SAY_START_OLD);
    CHECK_EQ(b.v.check, CU_CHECK_RBMOD);
    CHECK_EQ(c.img.board, 2u);
    CHECK_EQ(b.downs, 0u);
    /* Declined, and the next link-up keeps it so, with another number. */
    in.declined_gen = b.v.offer_gen;
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_DECLINED);
    const uint32_t held = b.v.offer_gen;
    link_up(k_v1, LINK_UPH_SAME);
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_DECLINED);
    CHECK_EQ(b.v.check, CU_CHECK_RBMOD);
    CHECK(!b.v.offered);
    CHECK(b.v.offer_gen != held);
    /* YES to the question about the carrier offers it again. */
    link_up(k_v1, LINK_UPH_SAME);
    in.said = true;
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_OFFERED);
    CHECK(b.v.offered);
    /* The YES taken back while something else shows the carrier: it stays. */
    in.unsaid = true;
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_OFFERED);
    /* With nothing else: the generic image's check, and a START held for
     * the carrier's is for an offer gone. */
    const uint32_t old = b.v.offer_gen;
    b.on_rbmod = false;
    in.unsaid = true;
    ends(2u, LINK_UPH_DIFFERENT);
    CHECK(!pass());
    CHECK_EQ(c.state, FW_CU_CHECKING);
    CHECK_EQ(c.img.board, 1u);
    CHECK(!b.v.offered);
    CHECK(b.v.offer_gen != old);
}

int main(void)
{
    RUN(a_check_ends_in_what_it_found);
    RUN(an_image_on_trial_is_bought_and_checked_again);
    RUN(a_start_takes_the_link_down_before_its_first_block);
    RUN(every_end_gives_the_link_back);
    RUN(a_start_refused_is_spent_and_offered_again);
    RUN(a_decline_holds_for_its_version_and_still_starts);
    RUN(a_switch_is_refused_with_its_reason_or_sends_the_image);
    RUN(a_switch_waits_for_the_check);
    RUN(the_carriers_image_replaces_the_generic_offer);
    return test_summary("fw_cu");
}
