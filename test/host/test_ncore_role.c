/**
 * @file
 * @brief The node core's role rules (shared/ncore/ncore_role.c), the node
 *         images' table (firmware/node/main/common/node_roles.c) and rcnode's
 *         ROLE write and CONFIG kind (protocols/rcnode).
 *
 * The failures this is about: a node that takes a new image and starts in
 * another role than it had, a stored role the image does not carry taken
 * anyway, a change of role while a pack holds the power node or while a
 * firmware update over Bluetooth LE transfers or installs, the servo
 * role reachable from another image or another image's role from the
 * servo image, a ROLE write with a role the protocol does not offer
 * decoded, and the image's kind read from the wrong CONFIG bits.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "bleota.h"
#include "ncore_role.h"
#include "node_roles.h"
#include "rcnode.h"

#include <stdint.h>
#include <string.h>

TEST_CASE(each_image_starts_in_the_role_its_kind_implies)
{
    const ncore_role_image_t *pwr =
        node_image(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_POWER);
    const ncore_role_image_t *bal =
        node_image(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_BAL);
    const ncore_role_image_t *disp =
        node_image(RCNODE_BOARD_ES3C28P, BLEOTA_KIND_NODE_POWER_S3);
    const ncore_role_image_t *srv = node_image(RCNODE_BOARD_ES3C28P, 0u);
    CHECK(pwr != NULL && bal != NULL && disp != NULL && srv != NULL);
    CHECK_EQ(ncore_role_pick(pwr, 0u), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(bal, 0u), RCNODE_ROLE_BALANCE);
    CHECK_EQ(ncore_role_pick(disp, 0u), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(srv, 0u), RCNODE_ROLE_SERVO);
    /* No image for a pair that does not exist. */
    CHECK(node_image(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_POWER_S3) == NULL);
    CHECK(node_image(RCNODE_BOARD_C6_ZERO, 0u) == NULL);
    CHECK(node_image(RCNODE_BOARD_ES3C28P, BLEOTA_KIND_NODE_BAL) == NULL);
}

TEST_CASE(a_stored_role_wins_only_where_the_image_carries_it)
{
    const ncore_role_image_t *pwr =
        node_image(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_POWER);
    const ncore_role_image_t *disp =
        node_image(RCNODE_BOARD_ES3C28P, BLEOTA_KIND_NODE_POWER_S3);
    const ncore_role_image_t *srv = node_image(RCNODE_BOARD_ES3C28P, 0u);
    CHECK_EQ(ncore_role_pick(pwr, RCNODE_ROLE_BALANCE), RCNODE_ROLE_BALANCE);
    CHECK_EQ(ncore_role_pick(pwr, RCNODE_ROLE_SERVO), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(pwr, 0xFFu), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(disp, RCNODE_ROLE_BALANCE), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(disp, RCNODE_ROLE_SERVO), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(srv, RCNODE_ROLE_POWER), RCNODE_ROLE_SERVO);
    CHECK_EQ(ncore_role_pick(NULL, RCNODE_ROLE_POWER), 0u);
}

TEST_CASE(a_change_is_taken_once_offered_different_and_not_busy)
{
    const ncore_role_image_t *bal =
        node_image(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_BAL);
    const ncore_role_image_t *srv = node_image(RCNODE_BOARD_ES3C28P, 0u);
    CHECK_EQ(ncore_role_change(bal, RCNODE_ROLE_BALANCE, RCNODE_ROLE_POWER,
                               0u), NCORE_ROLE_TAKE);
    CHECK_EQ(ncore_role_change(bal, RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE,
                               NCORE_HOLD_ROLE), NCORE_ROLE_BUSY);
    CHECK_EQ(ncore_role_change(bal, RCNODE_ROLE_POWER, RCNODE_ROLE_POWER,
                               NCORE_HOLD_ROLE), NCORE_ROLE_SAME);
    CHECK_EQ(ncore_role_change(bal, RCNODE_ROLE_POWER, RCNODE_ROLE_SERVO,
                               0u), NCORE_ROLE_REFUSED);
    CHECK_EQ(ncore_role_change(srv, RCNODE_ROLE_SERVO, RCNODE_ROLE_POWER,
                               0u), NCORE_ROLE_REFUSED);
    CHECK_EQ(ncore_role_change(bal, RCNODE_ROLE_POWER, 0u, 0u),
             NCORE_ROLE_REFUSED);
    CHECK_EQ(ncore_role_change(bal, RCNODE_ROLE_POWER, 8u, 0u),
             NCORE_ROLE_REFUSED);
}

TEST_CASE(a_firmware_update_holds_the_role)
{
    const ncore_role_image_t *pwr =
        node_image(RCNODE_BOARD_C6_ZERO, BLEOTA_KIND_NODE_POWER);
    /* A transfer or install runs: a restart would cut it off. */
    CHECK_EQ(ncore_role_change(pwr, RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE,
                               NCORE_HOLD_UPDATE), NCORE_ROLE_UPDATING);
    /* The update names itself before the role's own hold. */
    CHECK_EQ(ncore_role_change(pwr, RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE,
                               NCORE_HOLD_UPDATE | NCORE_HOLD_ROLE),
             NCORE_ROLE_UPDATING);
    /* Any hold bit the rules do not name still holds. */
    CHECK_EQ(ncore_role_change(pwr, RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE,
                               0x80u), NCORE_ROLE_BUSY);
    /* Nothing changes for the running role or one not offered. */
    CHECK_EQ(ncore_role_change(pwr, RCNODE_ROLE_POWER, RCNODE_ROLE_POWER,
                               NCORE_HOLD_UPDATE), NCORE_ROLE_SAME);
    CHECK_EQ(ncore_role_change(pwr, RCNODE_ROLE_POWER, RCNODE_ROLE_SERVO,
                               NCORE_HOLD_UPDATE), NCORE_ROLE_REFUSED);
    CHECK(ncore_role_taken(NCORE_ROLE_TAKE));
    CHECK(!ncore_role_taken(NCORE_ROLE_UPDATING));
    CHECK(!ncore_role_taken(NCORE_ROLE_BUSY));
    CHECK(!ncore_role_taken(NCORE_ROLE_SAME));
}

TEST_CASE(the_offered_roles_are_counted_per_image)
{
    CHECK_EQ(ncore_role_count(node_image(RCNODE_BOARD_C6_ZERO,
                                         BLEOTA_KIND_NODE_POWER)), 2u);
    CHECK_EQ(ncore_role_count(node_image(RCNODE_BOARD_ES3C28P,
                                         BLEOTA_KIND_NODE_POWER_S3)), 1u);
    CHECK_EQ(ncore_role_count(NULL), 0u);
    const ncore_role_image_t all = { 1u, 1u, 0xFFu };
    CHECK_EQ(ncore_role_count(&all), NCORE_ROLE_MAX);  /* bit 0 is no role */
}

TEST_CASE(the_console_words_name_the_roles)
{
    CHECK(strcmp(node_role_word(RCNODE_ROLE_POWER), "pwr") == 0);
    CHECK(strcmp(node_role_word(RCNODE_ROLE_BALANCE), "bal") == 0);
    CHECK(strcmp(node_role_word(RCNODE_ROLE_SERVO), "srv") == 0);
    CHECK(strcmp(node_role_word(9u), "?") == 0);
    CHECK_EQ(node_role_by_word("bal"), RCNODE_ROLE_BALANCE);
    CHECK_EQ(node_role_by_word("srv"), RCNODE_ROLE_SERVO);
    CHECK_EQ(node_role_by_word("BAL"), 0u);
    CHECK_EQ(node_role_by_word(NULL), 0u);
}

TEST_CASE(the_role_write_takes_power_and_balance_only)
{
    uint8_t b[RCNODE_CTL_MAX];
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_ROLE;
    c.role = RCNODE_ROLE_SERVO;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c.role = RCNODE_ROLE_POWER;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 2u);
    const uint8_t srv[2] = { RCNODE_OP_ROLE, RCNODE_ROLE_SERVO };
    const uint8_t zero[2] = { RCNODE_OP_ROLE, 0u };
    const uint8_t longer[3] = { RCNODE_OP_ROLE, RCNODE_ROLE_POWER, 0u };
    CHECK_EQ(rcnode_dec_ctl(srv, sizeof srv, &c), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(zero, sizeof zero, &c), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_ctl(longer, sizeof longer, &c), RCNODE_ERR_LEN);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_ROLE));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_BALANCE, RCNODE_OP_ROLE));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_ROLE));
}

TEST_CASE(config_carries_the_image_kind_in_bits_4_to_7)
{
    rcnode_config_t c;
    memset(&c, 0, sizeof c);
    CHECK_EQ(rcnode_cfg_kind(&c), 0u);         /* a node built before */
    c.flags = (uint8_t)(RCNODE_CF_SHUNT | RCNODE_CF_RANGE
                        | (RCNODE_RANGE_FINE << RCNODE_CF_RANGE_SHIFT)
                        | (BLEOTA_KIND_NODE_BAL << RCNODE_CF_KIND_SHIFT));
    CHECK_EQ(rcnode_cfg_kind(&c), BLEOTA_KIND_NODE_BAL);
    CHECK_EQ(rcnode_cfg_range(&c), RCNODE_RANGE_FINE);
    c.flags = 0xF0u;
    CHECK_EQ(rcnode_cfg_kind(&c), 15u);
    CHECK_EQ(rcnode_cfg_kind(NULL), 0u);
    /* The kind survives the wire. */
    uint8_t b[RCNODE_CONFIG_LEN];
    rcnode_pkt_t p;
    c.hdr.type = RCNODE_T_CONFIG;
    c.flags = (uint8_t)(BLEOTA_KIND_NODE_POWER_S3 << RCNODE_CF_KIND_SHIFT);
    CHECK_EQ(rcnode_enc_config(&c, b, sizeof b), (size_t)RCNODE_CONFIG_LEN);
    CHECK_EQ(rcnode_decode(b, sizeof b, &p), RCNODE_OK);
    CHECK_EQ(rcnode_cfg_kind(&p.u.config), BLEOTA_KIND_NODE_POWER_S3);
}

TEST_CASE(the_185_image_offers_power_and_angle_and_starts_in_power)
{
    const ncore_role_image_t *ws =
        node_image(RCNODE_BOARD_WS185, BLEOTA_KIND_NODE_WS185);
    CHECK(ws != NULL);
    CHECK_EQ(ws->kind, BLEOTA_KIND_NODE_WS185);
    CHECK_EQ(ncore_role_pick(ws, 0u), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(ws, RCNODE_ROLE_ANGLE), RCNODE_ROLE_ANGLE);
    CHECK_EQ(ncore_role_pick(ws, RCNODE_ROLE_BALANCE), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(ws, RCNODE_ROLE_SERVO), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_count(ws), 2u);
    CHECK_EQ(ncore_role_change(ws, RCNODE_ROLE_POWER, RCNODE_ROLE_ANGLE, 0u),
             NCORE_ROLE_TAKE);
    CHECK_EQ(ncore_role_change(ws, RCNODE_ROLE_ANGLE, RCNODE_ROLE_BALANCE,
                               0u), NCORE_ROLE_REFUSED);
    /* No other image offers the angle role; the 1.85 takes no other kind. */
    CHECK(!ncore_role_offered(node_image(RCNODE_BOARD_C6_ZERO,
                                         BLEOTA_KIND_NODE_POWER),
                              RCNODE_ROLE_ANGLE));
    CHECK(!ncore_role_offered(node_image(RCNODE_BOARD_ES3C28P,
                                         BLEOTA_KIND_NODE_POWER_S3),
                              RCNODE_ROLE_ANGLE));
    CHECK(node_image(RCNODE_BOARD_WS185, BLEOTA_KIND_NODE_POWER_S3) == NULL);
    CHECK(node_image(RCNODE_BOARD_ES3C28P, BLEOTA_KIND_NODE_WS185) == NULL);
    CHECK(strcmp(node_role_word(RCNODE_ROLE_ANGLE), "ang") == 0);
    CHECK_EQ(node_role_by_word("ang"), RCNODE_ROLE_ANGLE);
}

TEST_CASE(the_169_image_offers_angle_and_power_and_starts_in_angle)
{
    const ncore_role_image_t *c =
        node_image(RCNODE_BOARD_WS169, BLEOTA_KIND_NODE_WS169);
    CHECK(c != NULL);
    CHECK_EQ(c->kind, BLEOTA_KIND_NODE_WS169);
    CHECK_EQ(ncore_role_pick(c, 0u), RCNODE_ROLE_ANGLE);
    CHECK_EQ(ncore_role_pick(c, RCNODE_ROLE_POWER), RCNODE_ROLE_POWER);
    CHECK_EQ(ncore_role_pick(c, RCNODE_ROLE_BALANCE), RCNODE_ROLE_ANGLE);
    CHECK_EQ(ncore_role_pick(c, RCNODE_ROLE_SERVO), RCNODE_ROLE_ANGLE);
    CHECK_EQ(ncore_role_count(c), 2u);
    CHECK_EQ(ncore_role_change(c, RCNODE_ROLE_ANGLE, RCNODE_ROLE_POWER, 0u),
             NCORE_ROLE_TAKE);
    CHECK_EQ(ncore_role_change(c, RCNODE_ROLE_ANGLE, RCNODE_ROLE_BALANCE,
                               0u), NCORE_ROLE_REFUSED);
    /* The board takes no other image's kind, and no other board this one. */
    CHECK(node_image(RCNODE_BOARD_WS169, BLEOTA_KIND_NODE_WS185) == NULL);
    CHECK(node_image(RCNODE_BOARD_WS185, BLEOTA_KIND_NODE_WS169) == NULL);
}

TEST_CASE(no_image_is_built_for_the_discontinued_c6147)
{
    for (unsigned k = 0u; k <= 15u; ++k) {
        CHECK(node_image(RCNODE_BOARD_C6147, (uint8_t)k) == NULL);
    }
    for (unsigned b = 0u; b <= 8u; ++b) {
        CHECK(node_image((uint8_t)b, BLEOTA_KIND_NODE_C6147) == NULL);
    }
}

int main(void)
{
    RUN(each_image_starts_in_the_role_its_kind_implies);
    RUN(a_stored_role_wins_only_where_the_image_carries_it);
    RUN(a_change_is_taken_once_offered_different_and_not_busy);
    RUN(a_firmware_update_holds_the_role);
    RUN(the_offered_roles_are_counted_per_image);
    RUN(the_console_words_name_the_roles);
    RUN(the_role_write_takes_power_and_balance_only);
    RUN(config_carries_the_image_kind_in_bits_4_to_7);
    RUN(the_185_image_offers_power_and_angle_and_starts_in_power);
    RUN(the_169_image_offers_angle_and_power_and_starts_in_angle);
    RUN(no_image_is_built_for_the_discontinued_c6147);
    return test_summary("ncore_role");
}
