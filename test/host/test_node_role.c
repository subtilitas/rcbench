/**
 * @file
 * @brief The role a node starts in and its change
 *         (firmware/node/main/common/node_role.c) in the C6-Zero's power image,
 *         which offers the power and the balance role.
 *
 * Under test: the stored role, the default without one and for one the
 * image does not offer; the timer wake's role; a change is kept before the
 * restart, and refused while the role or an update holds the node, for a
 * role of another image and when the store does not take it; the console's
 * `role`.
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
#include "ncore_role.h"
#include "node.h"

static uint8_t g_stored;     /**< the stored role; 0 none */
static bool    g_takes;      /**< the store takes a write */
static bool    g_busy;       /**< the running role holds the node */
static bool    g_update;     /**< an update runs */
static int     g_restarts;   /**< esp_restart() */
static uint8_t g_at_restart; /**< the stored role at the last one */
static esp_console_cmd_t g_cmd;  /**< the console's command */

/** @brief The running role's hold. */
static bool busy(void)
{
    return g_busy;
}

const node_role_t node_role_pwr = {
    .role = RCNODE_ROLE_POWER, .word = "pwr", .busy = busy,
};
const node_role_t node_role_bal = {
    .role = RCNODE_ROLE_BALANCE, .word = "bal", .busy = busy,
};

/** @brief The stored role.  @return false without one. */
static ncore_read_t get(void *ctx, const ncore_rec_t *r, void *buf, size_t n)
{
    (void)ctx;
    CHECK_STR_EQ(r->ns, "node");
    CHECK_STR_EQ(r->key, "role");
    CHECK_EQ(n, 1u);
    memcpy(buf, &g_stored, 1u);
    return g_stored != 0u ? NCORE_READ_OK : NCORE_READ_NONE;
}

/** @brief Keep the role.  @return g_takes. */
static bool set(void *ctx, const ncore_rec_t *r, const void *buf, size_t n)
{
    (void)ctx;
    (void)r;
    (void)n;
    if (g_takes) {
        memcpy(&g_stored, buf, 1u);
    }
    return g_takes;
}

const ncore_store_t nc_nvs = { .get = get, .set = set };

bool devota_active(void)
{
    return g_update;
}

void esp_restart(void)
{
    ++g_restarts;
    g_at_restart = g_stored;
}

void vTaskDelay(TickType_t ticks)
{
    (void)ticks;
}

void nc_console_add(const esp_console_cmd_t *cmds, size_t n)
{
    CHECK_EQ(n, 1u);
    g_cmd = cmds[0];
}

/** @brief A start with @p stored in the store. */
static void boot(uint8_t stored)
{
    g_stored = stored;
    g_takes = true;
    g_busy = false;
    g_update = false;
    g_restarts = 0;
    g_at_restart = 0u;
    CHECK(node_role_start());
}

TEST_CASE(a_timer_wake_runs_the_role_before_the_sleep)
{
    CHECK(!node_role_wake());               /* after power-on: none kept */
    boot(RCNODE_ROLE_BALANCE);
    node_role = NULL;
    CHECK(node_role_wake());
    CHECK(node_role == &node_role_bal);
}

TEST_CASE(the_stored_role_starts_or_the_images_default)
{
    boot(0u);
    CHECK(node_role == &node_role_pwr);
    boot(RCNODE_ROLE_BALANCE);
    CHECK(node_role == &node_role_bal);
    boot(RCNODE_ROLE_SERVO);                /* another image's */
    CHECK(node_role == &node_role_pwr);
}

TEST_CASE(a_change_is_kept_before_the_restart)
{
    boot(0u);
    (void)node_role_set(RCNODE_ROLE_BALANCE);
    CHECK_EQ(g_restarts, 1);
    CHECK_EQ(g_at_restart, RCNODE_ROLE_BALANCE);
}

TEST_CASE(a_change_that_may_not_be_restarts_nothing)
{
    boot(0u);
    CHECK_EQ(node_role_set(RCNODE_ROLE_POWER), NCORE_ROLE_SAME);
    CHECK_EQ(node_role_set(RCNODE_ROLE_SERVO), NCORE_ROLE_REFUSED);
    g_busy = true;
    CHECK_EQ(node_role_set(RCNODE_ROLE_BALANCE), NCORE_ROLE_BUSY);
    g_busy = false;
    g_update = true;
    CHECK_EQ(node_role_set(RCNODE_ROLE_BALANCE), NCORE_ROLE_UPDATING);
    g_update = false;
    g_takes = false;
    CHECK_EQ(node_role_set(RCNODE_ROLE_BALANCE), NCORE_ROLE_REFUSED);
    CHECK_EQ(g_restarts, 0);
    CHECK_EQ(g_stored, 0u);
}

TEST_CASE(the_console_names_and_changes_the_role)
{
    char role[] = "role", bal[] = "bal", pwr[] = "pwr", none[] = "fly";
    char *show[] = { role };
    char *change[] = { role, bal };
    char *same[] = { role, pwr };
    char *wrong[] = { role, none };

    boot(0u);
    node_role_console_register();
    CHECK_STR_EQ(g_cmd.command, "role");
    CHECK_EQ(g_cmd.func(1, show), 0);
    CHECK_EQ(g_cmd.func(2, same), 0);
    CHECK_EQ(g_cmd.func(2, wrong), 1);
    g_busy = true;
    CHECK_EQ(g_cmd.func(2, change), 1);
    CHECK_EQ(g_restarts, 0);
    g_busy = false;
    (void)g_cmd.func(2, change);
    CHECK_EQ(g_restarts, 1);
    CHECK_EQ(g_at_restart, RCNODE_ROLE_BALANCE);
}

int main(void)
{
    RUN(a_timer_wake_runs_the_role_before_the_sleep);
    RUN(the_stored_role_starts_or_the_images_default);
    RUN(a_change_is_kept_before_the_restart);
    RUN(a_change_that_may_not_be_restarts_nothing);
    RUN(the_console_names_and_changes_the_role);
    return test_summary("node_role");
}
