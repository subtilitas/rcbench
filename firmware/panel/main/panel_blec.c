/**
 * @file
 * @brief The Bluetooth LE clients' task (panel_blec.h).
 *
 * The task owns the hub.  k_clients has a client's functions, made from the
 * one list, PANEL_BLEC_CLIENTS().  Each slot is called from one function of
 * its own, so the stack check follows every chain by name
 * (tools/stack_check.py, CLIENT_CALLS).
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_blec.h"

#include <stdbool.h>
#include <stdint.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "bleuart_hub.h"
#include "panel_ang.h"
#include "panel_ble.h"
#include "panel_bal.h"
#include "panel_devupd.h"
#include "panel_dial.h"
#include "panel_imu.h"
#include "panel_pnode.h"
#include "panel_print.h"
#include "panel_srv.h"
#include "panel_time.h"

/** @brief The console lines' tag. */
static const char *TAG = "blec";

/** @brief The task's poll, ms: every client is stepped at least this
 *         often. */
#define BLEC_POLL_MS  5
/** @brief Host stack events taken in one poll at most: the whole queue. */
#define BLEC_EVTS_MAX PANEL_BLE_QUEUE_LEN
/** @brief Actions taken from one client in one poll at most. */
#define BLEC_ACTS_MAX 16

_Static_assert(pdMS_TO_TICKS(BLEC_POLL_MS) >= 1,
               "the poll blocks for a tick at least: the task never spins");

_Static_assert(PANEL_BLEC_COUNT <= BLEU_HUB_CLIENTS,
               "every owner is a client of the hub");

/** @brief A client's functions.  The slots from boot to publish are every
 *         client's; the others are NULL where a client has none. */
typedef struct {
    void (*boot)(void);            /**< the controller, at the start-up */
    void (*poll)(uint32_t now);    /**< the frame task's values and commands */
    /** @brief An event of its connection. */
    void (*event)(const bleu_evt_t *e, uint32_t now);
    /** @brief The next action; false for none. */
    bool (*step)(uint32_t now, bleu_act_t *out);
    void (*publish)(uint32_t now); /**< the view for the frame task */
    /** @brief The bytes of a long write. */
    const uint8_t *(*ext)(const bleu_act_t *a);
    void (*text_changed)(setting_text_id_t id); /**< a string changed */
    void (*setting_changed)(setting_id_t id);   /**< a value changed */
    void (*set_live)(bool live);        /**< ARMED or an arm waits */
} panel_blec_client_t;

/** @brief The clients, by owner. */
static const panel_blec_client_t k_clients[PANEL_BLEC_COUNT] = {
/// @cond X_MACRO
#define CLIENT(owner, name, ...)                                            \
    [PANEL_BLEC_##owner] = {                                                \
        .boot = panel_##name##_start,                                      \
        .poll = panel_##name##_blec_poll,                                   \
        .event = panel_##name##_blec_event,                                 \
        .step = panel_##name##_blec_step,                                   \
        .publish = panel_##name##_blec_publish,                             \
        __VA_ARGS__                                                         \
    },
    PANEL_BLEC_CLIENTS(CLIENT)
#undef CLIENT
/// @endcond
};

/** @brief The hub, the task's own. */
static bleu_hub_t s_hub;
/** @brief The task was started. */
static bool s_started;

__attribute__((noinline)) void panel_blec_boot(void)
{
    for (unsigned i = 0u; i < PANEL_BLEC_COUNT; ++i) {
        k_clients[i].boot();
    }
}

__attribute__((noinline)) void panel_blec_settings_changed(setting_id_t id)
{
    for (unsigned i = 0u; i < PANEL_BLEC_COUNT; ++i) {
        if (k_clients[i].setting_changed != NULL) {
            k_clients[i].setting_changed(id);
        }
    }
}

__attribute__((noinline)) void panel_blec_text_changed(setting_text_id_t id)
{
    for (unsigned i = 0u; i < PANEL_BLEC_COUNT; ++i) {
        if (k_clients[i].text_changed != NULL) {
            k_clients[i].text_changed(id);
        }
    }
}

__attribute__((noinline)) void panel_blec_set_live(bool live)
{
    for (unsigned i = 0u; i < PANEL_BLEC_COUNT; ++i) {
        if (k_clients[i].set_live != NULL) {
            k_clients[i].set_live(live);
        }
    }
}

/** @brief Each client's values and commands.  @param now The clock, ms. */
static __attribute__((noinline)) void clients_poll(uint32_t now)
{
    for (unsigned i = 0u; i < PANEL_BLEC_COUNT; ++i) {
        k_clients[i].poll(now);
    }
}

/** @brief Each client's view for the frame task.  @param now The clock, ms. */
static __attribute__((noinline)) void clients_publish(uint32_t now)
{
    for (unsigned i = 0u; i < PANEL_BLEC_COUNT; ++i) {
        k_clients[i].publish(now);
    }
}

/**
 * @brief The bytes of a long write of the client @p owner.
 * @param owner The client, the action token's owner.
 * @param a     The BLEU_ACT_WRITE_EXT or BLEU_ACT_WRITE_NR_EXT; a->h2
 *              bytes are asked for.
 * @return The bytes, or NULL when the client holds none.
 */
static __attribute__((noinline)) const uint8_t *client_ext(
    uint8_t owner, const bleu_act_t *a)
{
    return owner < PANEL_BLEC_COUNT && k_clients[owner].ext != NULL
               ? k_clients[owner].ext(a) : NULL;
}

/**
 * @brief An event to the client @p owner.
 * @param owner The client.
 * @param e     The event.
 * @param now   The clock, ms.
 */
static __attribute__((noinline)) void client_event(
    uint8_t owner, const bleu_evt_t *e, uint32_t now)
{
    if (owner < PANEL_BLEC_COUNT) {
        k_clients[owner].event(e, now);
    }
}

/**
 * @brief The next action of the client @p owner.
 * @param owner The client, below PANEL_BLEC_COUNT.
 * @param now   The clock, ms.
 * @param out   Receives the action.
 * @return true when @p out holds one.
 */
static __attribute__((noinline)) bool client_step(uint8_t owner, uint32_t now,
                                                  bleu_act_t *out)
{
    return k_clients[owner].step(now, out);
}

/**
 * @brief The hub's events to their clients and its actions to NimBLE; a
 *        write without response is answered at once (bleu_hub_written()).
 * @param now The clock, ms.
 */
static void hand_out(uint32_t now)
{
    uint8_t owner;
    bleu_evt_t e;
    bleu_act_t a;
    bool more = true;
    while (more) {
        more = false;
        while (bleu_hub_next_event(&s_hub, &owner, &e)) {
            client_event(owner, &e, now);
        }
        while (bleu_hub_next_action(&s_hub, &a)) {
            int written = 0;
            if (a.kind == BLEU_ACT_WRITE_EXT) {
                /* The bytes are the client's; a refusal is answered as an
                 * event with the action's token. */
                (void)panel_ble_write_long(
                    a.conn, a.h1, client_ext(bleu_token_owner(a.token), &a),
                    a.h2, a.token);
            } else if (a.kind == BLEU_ACT_WRITE_NR_EXT) {
                /* The same, without response: answered here, at once. */
                const uint16_t st = panel_ble_write_long_nr(
                    a.conn, a.h1, client_ext(bleu_token_owner(a.token), &a),
                    a.h2);
                bleu_hub_written(&s_hub, &a, st, now);
                more = true;
            } else if (panel_ble_do(&a, &written)) {
                /* A write without response is answered here, at once:
                 * its WRITE_DONE goes to the client before the next. */
                bleu_hub_written(&s_hub, &a, written, now);
                more = true;
            }
        }
    }
}

/**
 * @brief The task: the clients' messages, the events, the hub's timers,
 *        the actions and the views, every BLEC_POLL_MS.
 * @param arg Unused.
 */
static void blec_task(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(BLEC_POLL_MS));
        const uint32_t now = now_ms();
        clients_poll(now);
        bleu_evt_t e;
        for (unsigned i = 0; i < BLEC_EVTS_MAX && panel_ble_get(&e); ++i) {
            bleu_hub_event(&s_hub, &e, now);
            hand_out(now);
        }
        bleu_hub_tick(&s_hub, now);
        hand_out(now);
        for (uint8_t owner = 0; owner < PANEL_BLEC_COUNT; ++owner) {
            bleu_act_t a;
            for (int i = 0; i < BLEC_ACTS_MAX && client_step(owner, now, &a);
                 ++i) {
                bleu_hub_action(&s_hub, owner, &a, now);
                hand_out(now);
            }
        }
        panel_devupd_blec_chunks(now);
        clients_publish(now);
    }
}

void panel_blec_start(void)
{
    if (s_started) {
        return;
    }
    s_started = true;
    bleu_hub_init(&s_hub);
    for (uint8_t owner = 0u; owner < PANEL_BLEC_COUNT; ++owner) {
        (void)bleu_hub_add(&s_hub, owner);
    }
    /*
     * Core 0 beside the renderer, at the knob's priority 2: polls of 5ms,
     * nothing with a deadline.  Stack 4096 bytes: the clients and the hub
     * are static; the deepest chain is a NimBLE call of panel_ble_do(), the
     * IMU's reading line or the label's layout (panel_print.c),
     * tools/stack_check.py holds it.
     */
    if (xTaskCreatePinnedToCore(blec_task, "blec", 4096, NULL, 2, NULL, 0)
        != pdPASS) {
        ESP_LOGE(TAG, "task not created; Bluetooth LE clients off");
    }
}
