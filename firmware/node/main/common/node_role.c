/**
 * @file node_role.c
 * @brief The role the node runs, chosen at its start (node.h): the stored
 *        role (NVS namespace "node", key "role") when the image offers it,
 *        else the image's default (node_roles.c, the node core's
 *        ncore_role.h); kept in RTC memory for the timer wakes, changed by
 *        RCNODE_OP_ROLE and the console's `role`, each followed by a
 *        restart.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#include <stdio.h>

#include "devota.h"
#include "esp_attr.h"
#include "esp_console.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nc_console.h"
#include "nc_nvs.h"
#include "ncore_role.h"
#include "node_roles.h"

/** @brief The wait between a change's write and the restart, ms: the
 *         CONTROL write's response and the console's line go first. */
#define ROLE_RESTART_MS 200u

const node_role_t *node_role;

/** @brief The role before a sleep, for the timer wakes; 0 after power-on. */
RTC_DATA_ATTR static uint8_t s_rtc_role;

/** @brief The stored role's record. */
static const ncore_rec_t k_role_rec = { "node", "role", NCORE_REC_U8, 0u };

/**
 * @brief The role's table entry, where the image carries its code.
 * @param r RCNODE_ROLE_*
 * @return the entry, NULL for a role this image does not carry
 */
static const node_role_t *role_of(uint8_t r)
{
#if NODE_HAS_PWR
    if (r == RCNODE_ROLE_POWER) {
        return &node_role_pwr;
    }
#endif
#if NODE_HAS_BAL
    if (r == RCNODE_ROLE_BALANCE) {
        return &node_role_bal;
    }
#endif
#if CONFIG_RCNODE_ROLE_SERVO
    if (r == RCNODE_ROLE_SERVO) {
        return &node_role_srv;
    }
#endif
#if NODE_HAS_ANG
    if (r == RCNODE_ROLE_ANGLE) {
        return &node_role_ang;
    }
#endif
    return NULL;
}

/** @brief This build's image.  @return its row (node_roles.c) */
static const ncore_role_image_t *image(void)
{
    return node_image(NODE_BOARD_ID, NODE_IMAGE_KIND);
}

bool node_role_wake(void)
{
    const node_role_t *r =
        ncore_role_offered(image(), s_rtc_role) ? role_of(s_rtc_role) : NULL;
    if (r == NULL) {
        return false;
    }
    node_role = r;
    return true;
}

bool node_role_whole(const node_role_t *r)
{
    if (r->role != RCNODE_ROLE_SERVO) {
        return true;
    }
    const node_role_ble_t *b = r->ble;
    return b != NULL && b->write != NULL && b->control != NULL
           && b->start != NULL && b->connected != NULL
           && b->link_end != NULL && b->security != NULL;
}

bool node_role_start(void)
{
    const ncore_role_image_t *img = image();
    uint8_t stored = 0u;
    if (!ncore_load(&nc_nvs, &k_role_rec, &stored, sizeof stored)) {
        stored = 0u;
    }
    node_role = role_of(ncore_role_pick(img, stored));
    configASSERT(node_role != NULL);   /* every image carries its default */
    s_rtc_role = node_role->role;
    if (node_role_whole(node_role)) {
        return true;
    }
    ESP_LOGE(NODE_TAG, "role %s refused: this image has no gate for its "
             "Bluetooth LE writes; nothing starts, flash the node over USB",
             node_role->word);
    if (node_role->refused != NULL) {
        node_role->refused();
    }
    return false;
}

int node_role_set(uint8_t role)
{
    /* A restart cuts off whatever runs: the role's own work and an update's
     * transfer or install. */
    const uint8_t holds =
        (uint8_t)((node_role->busy() ? NCORE_HOLD_ROLE : 0u)
                  | (devota_active() ? NCORE_HOLD_UPDATE : 0u));
    const ncore_role_change_t c =
        ncore_role_change(image(), node_role->role, role, holds);
    switch (c) {
    case NCORE_ROLE_TAKE:
        if (!ncore_save(&nc_nvs, &k_role_rec, &role, sizeof role)) {
            ESP_LOGE(NODE_TAG, "role: NVS did not take %s",
                     node_role_word(role));
            return NCORE_ROLE_REFUSED;
        }
        ESP_LOGI(NODE_TAG, "role: %s kept, restarting", node_role_word(role));
        vTaskDelay(pdMS_TO_TICKS(ROLE_RESTART_MS));
        esp_restart();
        break;
    case NCORE_ROLE_SAME:
        ESP_LOGI(NODE_TAG, "role: runs %s already", node_role_word(role));
        break;
    case NCORE_ROLE_BUSY:
        ESP_LOGW(NODE_TAG, "role %s refused: %s is busy", node_role_word(role),
                 node_role->word);
        break;
    case NCORE_ROLE_UPDATING:
        ESP_LOGW(NODE_TAG, "role %s refused: a firmware update runs",
                 node_role_word(role));
        break;
    default:
        ESP_LOGW(NODE_TAG, "role %s refused: not in this image",
                 node_role_word(role));
        break;
    }
    return (int)c;
}

/**
 * @brief `role`: the role the node runs and the ones its image offers;
 *        `role <word>` changes it.
 * @param argc 1 or 2
 * @param argv the words
 * @return 0, 1 for a word that names no role or a change refused
 */
static int cmd_role(int argc, char **argv)
{
    if (argc < 2) {
        printf("role %s, offers", node_role->word);
        for (uint8_t r = RCNODE_ROLE_POWER; r <= RCNODE_ROLE_ANGLE; ++r) {
            if (ncore_role_offered(image(), r)) {
                printf(" %s", node_role_word(r));
            }
        }
        printf("\n");
        return 0;
    }
    const uint8_t r = node_role_by_word(argv[1]);
    if (r == 0u) {
        printf("role: pwr, bal, srv or ang\n");
        return 1;
    }
    const int c = node_role_set(r);
    if (c == NCORE_ROLE_SAME) {
        printf("role %s already\n", node_role_word(r));
        return 0;
    }
    printf(c == NCORE_ROLE_BUSY       ? "refused: busy\n"
           : c == NCORE_ROLE_UPDATING ? "refused: a firmware update runs\n"
                                      : "refused: not in this image\n");
    return 1;
}

void node_role_console_register(void)
{
    static const esp_console_cmd_t cmd = {
        .command = "role",
        .help = "The node's role: role | role pwr | role bal | role ang (restarts)",
        .func = cmd_role,
    };
    nc_console_add(&cmd, 1u);
}
