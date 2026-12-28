/**
 * @file
 * @brief The panel's bond with the servo node (shared/ui/node_link/srv_bond.c).
 *
 * The failures this is about: a link counted as bonded without an
 * authenticated 16-byte key; a stored key never used; a key the node
 * refused left unnoticed; a pairing confirmed without the operator, or a
 * comparison that outlives its 30s; a number answered on a link that asked
 * for none; a pairing that ends and keeps half a key; keys written to the
 * panel's flash on a live bench, or an ARM taken before they are stored.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "srv_bond.h"
#include "srv_node.h"
#include "../../shared/ui/node_link/srv_bond_test.h"

/** @brief Every action owed, in srvb_take()'s order, as a bit set. */
static unsigned drain(srvb_t *b)
{
    unsigned bits = 0u;
    for (srvb_act_t a = srvb_take(b); a != SRVB_ACT_NONE; a = srvb_take(b)) {
        bits |= 1u << (unsigned)a;
    }
    return bits;
}

#define BIT(a) (1u << (unsigned)(a))

TEST_CASE(a_link_with_a_key_encrypts_once_and_is_bonded)
{
    srvb_t b;
    srvb_init(&b);
    CHECK(!srvb_bonded(&b));
    srvb_link(&b, true, true, 100u);
    CHECK_EQ(SRVB_CHECKING, b.st);
    CHECK_EQ(SRVB_ACT_SECURE, srvb_take(&b));
    CHECK_EQ(SRVB_ACT_NONE, srvb_take(&b));
    CHECK(!srvb_bonded(&b));
    srvb_enc(&b, 0, true, 150u);
    CHECK(srvb_bonded(&b));
    CHECK_EQ(0u, drain(&b));
}

TEST_CASE(a_link_without_a_key_starts_nothing)
{
    srvb_t b;
    srvb_init(&b);
    srvb_link(&b, true, false, 0u);
    CHECK_EQ(SRVB_UNBONDED, b.st);
    CHECK_EQ(0u, drain(&b));
    CHECK(!srvb_bonded(&b));
}

TEST_CASE(a_refused_or_weak_key_is_a_lost_bond)
{
    srvb_t b;
    srvb_init(&b);
    srvb_link(&b, true, true, 0u);
    (void)drain(&b);
    srvb_enc(&b, 0x206, false, 10u); /* HCI 0x06: PIN or key missing */
    CHECK_EQ(SRVB_LOST, b.st);
    srvb_link(&b, false, false, 20u);
    srvb_link(&b, true, true, 30u);
    (void)drain(&b);
    srvb_enc(&b, 0, false, 40u); /* encrypted, but no bond */
    CHECK_EQ(SRVB_LOST, b.st);
    CHECK(!srvb_bonded(&b));
    /* A bonded link whose encryption changes to no bond loses it. */
    srvb_link(&b, true, true, 50u);
    srvb_enc(&b, 0, true, 60u);
    srvb_enc(&b, 0, false, 70u);
    CHECK_EQ(SRVB_LOST, b.st);
}

/**
 * @brief A link without a bond and PAIR NODE held at @p t.
 * @param b The bond.  @param t The clock.
 */
static void paired_from(srvb_t *b, uint32_t t)
{
    srvb_init(b);
    srvb_link(b, true, false, t);
    CHECK(srvb_pair(b, t));
}

TEST_CASE(pair_forgets_the_old_key_then_starts_security)
{
    srvb_t b;
    paired_from(&b, 0u);
    CHECK_EQ(SRVB_PAIRING, b.st);
    CHECK_EQ(SRVB_ACT_FORGET, srvb_take(&b));
    CHECK_EQ(SRVB_ACT_SECURE, srvb_take(&b));
    CHECK_EQ(SRVB_ACT_NONE, srvb_take(&b));
    CHECK(!srvb_pair(&b, 1u)); /* one pairing at a time */
    srvb_t none;
    srvb_init(&none);
    CHECK(!srvb_pair(&none, 0u)); /* no link */
}

TEST_CASE(the_operator_confirms_and_the_others_keys_go)
{
    srvb_t b;
    paired_from(&b, 1000u);
    (void)drain(&b);
    srvb_number(&b, 1234567u, 2000u);
    CHECK_EQ(SRVB_COMPARE, b.st);
    CHECK_EQ(234567u, b.num);
    CHECK_EQ(30u, srvb_secs_left(&b, 2000u));
    CHECK_EQ(1u, srvb_secs_left(&b, 2000u + SRVB_CMP_MS - 1u));
    CHECK(!srvb_forget(&b, 2001u));
    CHECK(srvb_confirm(&b, 2000u + SRVB_CMP_MS - 1u));
    CHECK_EQ(SRVB_ACT_YES, srvb_take(&b));
    CHECK_EQ(SRVB_WAIT, b.st);
    CHECK_EQ(0u, srvb_secs_left(&b, 2001u));
    srvb_enc(&b, 0, true, 40000u);
    CHECK(srvb_bonded(&b));
    CHECK_EQ(BIT(SRVB_ACT_FORGET_OTHERS), drain(&b));
}

TEST_CASE(a_comparison_answers_no_at_30s_and_a_late_hold_does_nothing)
{
    srvb_t b;
    paired_from(&b, 0u);
    (void)drain(&b);
    srvb_number(&b, 7u, 0u);
    srvb_step(&b, SRVB_CMP_MS - 1u);
    CHECK_EQ(SRVB_COMPARE, b.st);
    CHECK_EQ(0u, drain(&b));
    srvb_step(&b, SRVB_CMP_MS);
    CHECK_EQ(SRVB_FAILED, b.st);
    CHECK_EQ(BIT(SRVB_ACT_NO), drain(&b));
    CHECK(!srvb_confirm(&b, SRVB_CMP_MS));
    srvb_step(&b, SRVB_CMP_MS + SRVB_NOTE_MS - 1u);
    CHECK_EQ(SRVB_FAILED, b.st);
    srvb_step(&b, SRVB_CMP_MS + SRVB_NOTE_MS);
    CHECK_EQ(SRVB_UNBONDED, b.st);
}

TEST_CASE(a_confirm_at_30s_is_too_late)
{
    srvb_t b;
    paired_from(&b, 0xFFFFF000u); /* across the clock's wrap */
    (void)drain(&b);
    srvb_number(&b, 1u, 0xFFFFF000u);
    CHECK(!srvb_confirm(&b, 0xFFFFF000u + SRVB_CMP_MS));
    CHECK_EQ(SRVB_COMPARE, b.st);
}

TEST_CASE(not_same_refuses_and_a_stray_number_is_answered_no)
{
    srvb_t b;
    paired_from(&b, 0u);
    (void)drain(&b);
    srvb_number(&b, 5u, 10u);
    CHECK(srvb_refuse(&b, 20u));
    CHECK_EQ(SRVB_FAILED, b.st);
    CHECK_EQ(BIT(SRVB_ACT_NO), drain(&b));
    CHECK(!srvb_refuse(&b, 21u));
    srvb_t s;
    srvb_init(&s);
    srvb_link(&s, true, true, 0u);
    (void)drain(&s);
    srvb_number(&s, 99u, 5u); /* nobody asked for a pairing */
    CHECK_EQ(SRVB_CHECKING, s.st);
    CHECK_EQ(BIT(SRVB_ACT_NO), drain(&s));
}

TEST_CASE(a_pairing_without_a_number_or_its_end_fails_at_30s)
{
    srvb_t b;
    paired_from(&b, 0u);
    (void)drain(&b);
    srvb_step(&b, SRVB_CMP_MS - 1u);
    CHECK_EQ(SRVB_PAIRING, b.st);
    srvb_step(&b, SRVB_CMP_MS);
    CHECK_EQ(SRVB_FAILED, b.st);
    CHECK_EQ(BIT(SRVB_ACT_FORGET), drain(&b));
    paired_from(&b, 0u);
    (void)drain(&b);
    srvb_number(&b, 1u, 1u);
    (void)srvb_confirm(&b, 2u);
    (void)drain(&b);
    srvb_step(&b, 2u + SRVB_CMP_MS);
    CHECK_EQ(SRVB_FAILED, b.st);
    CHECK_EQ(BIT(SRVB_ACT_FORGET), drain(&b));
}

TEST_CASE(a_failed_or_early_encryption_keeps_no_key)
{
    srvb_t b;
    paired_from(&b, 0u);
    (void)drain(&b);
    srvb_number(&b, 1u, 1u);
    (void)srvb_confirm(&b, 2u);
    (void)drain(&b);
    srvb_enc(&b, 0x50D, false, 3u);
    CHECK_EQ(SRVB_FAILED, b.st);
    CHECK(!srvb_bonded(&b));
    paired_from(&b, 0u);
    (void)drain(&b);
    srvb_enc(&b, 0, true, 3u); /* before the number: no bond of the panel's */
    CHECK_EQ(SRVB_FAILED, b.st);
    CHECK_EQ(BIT(SRVB_ACT_FORGET), drain(&b));
}

TEST_CASE(the_links_end_ends_the_pairing_and_drops_its_answers)
{
    srvb_t b;
    paired_from(&b, 0u);
    srvb_link(&b, false, false, 5u);
    CHECK_EQ(SRVB_FAILED, b.st);
    /* FORGET stays owed: the key of a pairing that ended goes. */
    CHECK_EQ(BIT(SRVB_ACT_FORGET), drain(&b));
    srvb_step(&b, 5u + SRVB_NOTE_MS);
    CHECK_EQ(SRVB_NONE, b.st);
    srvb_link(&b, true, true, 10u);
    srvb_link(&b, false, false, 11u);
    CHECK_EQ(SRVB_NONE, b.st);
    CHECK_EQ(0u, drain(&b)); /* the SECURE of a link that ended */
}

TEST_CASE(forget_drops_the_bond_and_the_key)
{
    srvb_t b;
    srvb_init(&b);
    srvb_link(&b, true, true, 0u);
    srvb_enc(&b, 0, true, 1u);
    (void)drain(&b);
    CHECK(srvb_forget(&b, 2u));
    CHECK_EQ(SRVB_UNBONDED, b.st);
    CHECK(!srvb_bonded(&b));
    CHECK_EQ(BIT(SRVB_ACT_FORGET), drain(&b));
    srvb_t n;
    srvb_init(&n);
    CHECK(srvb_forget(&n, 0u)); /* UNBIND without a link */
    CHECK_EQ(SRVB_NONE, n.st);
    CHECK_EQ(BIT(SRVB_ACT_FORGET), drain(&n));
}

TEST_CASE(a_lost_bond_pairs_again)
{
    srvb_t b;
    srvb_init(&b);
    srvb_link(&b, true, true, 0u);
    srvb_enc(&b, 0x206, false, 1u);
    (void)drain(&b);
    CHECK(srvb_pair(&b, 2u));
    CHECK_EQ(BIT(SRVB_ACT_FORGET) | BIT(SRVB_ACT_SECURE), drain(&b));
}

TEST_CASE(a_live_bench_or_an_armed_node_keeps_the_keys)
{
    static const uint8_t k_writes[] = { SRV_CMD_PAIR, SRV_CMD_FORGET };
    for (unsigned i = 0; i < 2u; ++i) {
        srvb_t b;
        srvb_init(&b);
        srvb_link(&b, true, true, 0u);
        srvb_enc(&b, 0, true, 1u);
        (void)drain(&b);
        CHECK_EQ(SRVB_ASK_LIVE, srvb_ask(&b, k_writes[i], false, false, 2u));
        CHECK_EQ(SRVB_ASK_HELD, srvb_ask(&b, k_writes[i], true, true, 2u));
        CHECK(srvb_bonded(&b));
        CHECK(!srvb_holds_keys(&b));
        CHECK_EQ(0u, drain(&b));
        CHECK_EQ(SRVB_ASK_TAKEN, srvb_ask(&b, k_writes[i], false, true, 2u));
        CHECK(srvb_holds_keys(&b));
    }
    srvb_t u;
    srvb_init(&u);
    CHECK_EQ(SRVB_ASK_LIVE, srvb_ask(&u, SRV_CMD_UNBIND, false, false, 0u));
    CHECK_EQ(SRVB_ASK_HELD, srvb_ask(&u, SRV_CMD_UNBIND, true, true, 0u));
    CHECK_EQ(SRVB_ASK_TAKEN, srvb_ask(&u, SRV_CMD_UNBIND, false, true, 0u));
    CHECK(srvb_writes_keys(SRV_CMD_PAIR));
    CHECK(srvb_writes_keys(SRV_CMD_FORGET));
    CHECK(srvb_writes_keys(SRV_CMD_UNBIND));
    CHECK(!srvb_writes_keys(SRV_CMD_SAFE));
    CHECK(!srvb_writes_keys(SRV_CMD_SAME));
    CHECK(!srvb_writes_keys(SRV_CMD_NOT_SAME));
    CHECK(!srvb_writes_keys(SRV_CMD_SCAN));
}

TEST_CASE(a_pairing_holds_the_keys_from_its_start_to_its_last_write)
{
    srvb_t b;
    srvb_init(&b);
    srvb_link(&b, true, false, 0u);
    CHECK(!srvb_holds_keys(&b));
    CHECK_EQ(SRVB_ASK_TAKEN, srvb_ask(&b, SRV_CMD_PAIR, false, true, 1u));
    (void)drain(&b);
    CHECK(srvb_holds_keys(&b));             /* PAIRING */
    srvb_number(&b, 123456u, 2u);
    CHECK(srvb_holds_keys(&b));             /* COMPARE */
    /* The pairing's own answers pass whatever was asked of the bench. */
    CHECK_EQ(SRVB_ASK_TAKEN, srvb_ask(&b, SRV_CMD_SAME, false, false, 3u));
    CHECK_EQ(BIT(SRVB_ACT_YES), drain(&b));
    CHECK(srvb_holds_keys(&b));             /* WAIT: the node's answer */
    srvb_enc(&b, 0, true, 4u);
    CHECK(srvb_bonded(&b));
    CHECK(srvb_holds_keys(&b));             /* the others' keys go */
    CHECK_EQ(BIT(SRVB_ACT_FORGET_OTHERS), drain(&b));
    CHECK(!srvb_holds_keys(&b));

    /* And one the link's end cuts: until its keys are deleted. */
    CHECK_EQ(SRVB_ASK_TAKEN, srvb_ask(&b, SRV_CMD_PAIR, false, true, 5u));
    (void)drain(&b);
    srvb_link(&b, false, false, 6u);
    CHECK(srvb_holds_keys(&b));
    CHECK_EQ(BIT(SRVB_ACT_FORGET), drain(&b));
    CHECK(!srvb_holds_keys(&b));
}

TEST_CASE(not_same_ends_the_hold_and_a_wrong_state_is_refused)
{
    srvb_t b;
    srvb_init(&b);
    CHECK_EQ(SRVB_ASK_REFUSED, srvb_ask(&b, SRV_CMD_PAIR, false, true, 0u));
    srvb_link(&b, true, false, 0u);
    CHECK_EQ(SRVB_ASK_REFUSED, srvb_ask(&b, SRV_CMD_SAME, false, true, 0u));
    CHECK_EQ(SRVB_ASK_REFUSED, srvb_ask(&b, SRV_CMD_SAFE, false, true, 0u));
    CHECK_EQ(SRVB_ASK_TAKEN, srvb_ask(&b, SRV_CMD_PAIR, false, true, 1u));
    (void)drain(&b);
    srvb_number(&b, 1u, 2u);
    CHECK_EQ(SRVB_ASK_TAKEN, srvb_ask(&b, SRV_CMD_NOT_SAME, true, false, 3u));
    CHECK_EQ(BIT(SRVB_ACT_NO), drain(&b));
    CHECK(!srvb_holds_keys(&b));
}

int main(void)
{
    RUN(a_link_with_a_key_encrypts_once_and_is_bonded);
    RUN(a_link_without_a_key_starts_nothing);
    RUN(a_refused_or_weak_key_is_a_lost_bond);
    RUN(pair_forgets_the_old_key_then_starts_security);
    RUN(the_operator_confirms_and_the_others_keys_go);
    RUN(a_comparison_answers_no_at_30s_and_a_late_hold_does_nothing);
    RUN(a_confirm_at_30s_is_too_late);
    RUN(not_same_refuses_and_a_stray_number_is_answered_no);
    RUN(a_pairing_without_a_number_or_its_end_fails_at_30s);
    RUN(a_failed_or_early_encryption_keeps_no_key);
    RUN(the_links_end_ends_the_pairing_and_drops_its_answers);
    RUN(forget_drops_the_bond_and_the_key);
    RUN(a_lost_bond_pairs_again);
    RUN(a_live_bench_or_an_armed_node_keeps_the_keys);
    RUN(a_pairing_holds_the_keys_from_its_start_to_its_last_write);
    RUN(not_same_ends_the_hold_and_a_wrong_state_is_refused);
    return test_summary("srv_bond");
}
