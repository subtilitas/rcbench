/**
 * @file
 * @brief The start of an image whose servo role has no write gate
 *         (firmware/node/main/common/node_role.c, with a role table of this
 *         suite).
 *
 * Under test: node_role_start() refuses the role, runs its refused() once
 * and gives false, so app_main() starts nothing; the role is whole only
 * with every hook; the other roles need none.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "devota.h"
#include "esp_system.h"
#include "freertos/task.h"
#include "nc_console.h"
#include "nc_nvs.h"
#include "node.h"

static int g_refused;   /**< refused() ran */

/** @brief The role's safe level and screen. */
static void refused(void)
{
    ++g_refused;
}

/** @brief The table with the line `.ble` gone. */
const node_role_t node_role_srv = {
    .role = RCNODE_ROLE_SERVO,
    .word = "srv",
    .refused = refused,
};

/** @brief Nothing is stored.  @return NCORE_READ_NONE. */
static ncore_read_t get(void *ctx, const ncore_rec_t *r, void *buf, size_t n)
{
    (void)ctx;
    (void)r;
    (void)buf;
    (void)n;
    return NCORE_READ_NONE;
}

const ncore_store_t nc_nvs = { .get = get };

bool devota_active(void)
{
    return false;
}

void esp_restart(void)
{
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

void nc_console_add(const esp_console_cmd_t *cmds, size_t n)
{
    (void)cmds;
    (void)n;
}

/** @brief Hooks that do nothing. @{ */
static node_ctl_ans_t wr(uint16_t conn, const uint8_t *b, size_t n)
{
    (void)conn;
    (void)b;
    (void)n;
    return NODE_CTL_PASS;
}
static node_ctl_ans_t ctl(uint16_t conn, const rcnode_ctl_t *c)
{
    (void)conn;
    (void)c;
    return NODE_CTL_PASS;
}
static void start(void)
{
}
static void connected(uint16_t conn)
{
    (void)conn;
}
static int security(struct ble_gap_event *ev)
{
    (void)ev;
    return 0;
}
/** @} */

TEST_CASE(a_servo_role_without_its_gate_does_not_start)
{
    CHECK(!node_role_start());
    CHECK(node_role == &node_role_srv);
    CHECK_EQ(g_refused, 1);
}

TEST_CASE(the_servo_role_needs_every_hook)
{
    const node_role_ble_t all = { .write = wr, .control = ctl, .start = start,
                                  .connected = connected, .link_end = start,
                                  .security = security };
    node_role_ble_t b = all;
    node_role_t r = node_role_srv;

    CHECK(!node_role_whole(&r));
    r.ble = &b;
    CHECK(node_role_whole(&r));
    b.write = NULL;
    CHECK(!node_role_whole(&r));
    b = all;
    b.control = NULL;
    CHECK(!node_role_whole(&r));
    b = all;
    b.start = NULL;
    CHECK(!node_role_whole(&r));
    b = all;
    b.connected = NULL;
    CHECK(!node_role_whole(&r));
    b = all;
    b.link_end = NULL;
    CHECK(!node_role_whole(&r));
    b = all;
    b.security = NULL;
    CHECK(!node_role_whole(&r));
}

TEST_CASE(the_sensor_roles_need_none)
{
    static const uint8_t roles[] = { RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE,
                                     RCNODE_ROLE_ANGLE };
    for (size_t k = 0; k < sizeof roles; ++k) {
        const node_role_t r = { .role = roles[k] };
        CHECK(node_role_whole(&r));
    }
}

int main(void)
{
    RUN(a_servo_role_without_its_gate_does_not_start);
    RUN(the_servo_role_needs_every_hook);
    RUN(the_sensor_roles_need_none);
    return test_summary("node_role_refused");
}
