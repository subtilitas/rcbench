/**
 * @file
 * @brief The node's start-up and its `node` task: the timer wake's quick
 *        check, then the role, Bluetooth and the console, then once a
 *        second the battery, the status, the console line and the sleep
 *        policy (node_policy.h), and the control writes in between.
 *
 * A timer wake from deep sleep runs the role's check before anything else
 * starts (power: one bus voltage read) and goes back to sleep unless a pack
 * is present.  Any other start (the RESET key, power on, a flash) starts
 * the node in full.
 *
 * The control writes of the node's own settings (CONFIG, NAME, I228,
 * SHUNT) go to node_set.c; LANG and LENGTH go there too, LANG to be kept
 * and LENGTH for CONFIG's 32-byte form, and to the role.
 *
 * The unbind (node_unbind(), the touch-face boards' PWR key held 10s): the
 * next turn of the loop sends STATUS with RCNODE_ST_UNBIND at once and
 * ends the link UNBIND_MS later; advertising goes on.
 *
 * A board that is always on (NODE_BOARD_ALWAYS_ON, the display node) runs
 * no sleep policy: it neither sleeps when idle nor switches itself off on
 * its cell, and it refuses SLEEP from CONTROL and the console.  OFF is
 * taken.  The Waveshare 1.85 and 1.69 are always on as well, and their power
 * (node_latch.c) takes the cell's reading each second for its cutoff
 * and AUTO OFF, and takes OFF.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "esp_attr.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include "devota.h"
#include "nc_power.h"
#include "node_policy.h"
#include "rcbench_version.h"

/** @brief Control writes waiting for the `node` task. */
#define CTL_QUEUE_LEN 8u
/** @brief The step's period, ms. */
#define STEP_MS RCNODE_STATUS_MS
/** @brief Time for the disconnect to reach the central before sleep, ms. */
#define STOP_MS 200u
/** @brief From the unbind's STATUS to the link's end, ms. */
#define UNBIND_MS 300u

/** @brief Timer wakes since the last full start; kept in RTC (real-time
 *  clock) memory through deep sleep. */
RTC_DATA_ATTR static uint32_t s_wakes;
/** @brief Low battery readings in a row (node_policy_t's low_reads), kept
 *  in RTC memory through deep sleep so the count runs on across wakes. */
RTC_DATA_ATTR static uint8_t s_low_reads;

static QueueHandle_t s_ctlq;           /**< rcnode_ctl_t */
static atomic_bool   s_stay;           /**< the console's hold */
static atomic_uint   s_link_gen;       /**< the host's link generation:
                                            one on at each link's end */

/** @brief A queued CONTROL write and the link it came on. */
typedef struct {
    rcnode_ctl_t c;    /**< the write */
    uint32_t     gen;  /**< its link's generation */
} ctl_item_t;
static atomic_int    s_ask = NODE_RUN; /**< the console's sleep or off */
static portMUX_TYPE  s_last_mux = portMUX_INITIALIZER_UNLOCKED;  /**< guards s_last */
static rcnode_status_t s_last;         /**< the status as last published */
static atomic_bool   s_unbind_ask;     /**< node_unbind() waits */
static atomic_bool   s_unbinding;      /**< STATUS carries RCNODE_ST_UNBIND */
static uint16_t      s_bat_last = NODE_BAT_ERR; /**< the last cell reading;
                                                      node task only */

uint64_t node_us(void)
{
    return (uint64_t)esp_timer_get_time();
}

void node_stay(bool on)
{
    atomic_store(&s_stay, on);
}

bool node_staying(void)
{
    return atomic_load(&s_stay);
}

void node_sleep_now(void)
{
    atomic_store(&s_ask, NODE_SLEEP);
}

void node_off_now(void)
{
    atomic_store(&s_ask, NODE_OFF);
}

void node_unbind(void)
{
    atomic_store(&s_unbind_ask, true);
}

void node_last_status(rcnode_status_t *s)
{
    taskENTER_CRITICAL(&s_last_mux);
    *s = s_last;
    taskEXIT_CRITICAL(&s_last_mux);
}

void node_control_post(const rcnode_ctl_t *c)
{
    if (s_ctlq != NULL) {
        const ctl_item_t it = { .c = *c,
                                .gen = (uint32_t)atomic_load(&s_link_gen) };
        (void)xQueueSend(s_ctlq, &it, 0);
    }
}

void node_link_end_post(void)
{
    (void)atomic_fetch_add(&s_link_gen, 1u);
}

/** @brief The link's end in the `node` task: the link's CONFIG requests,
 *         the panel's LENGTH and the role's link state end. */
static void link_end(void)
{
    node_set_link_end();
    if (node_role->link_end != NULL) {
        node_role->link_end();
    }
}

/**
 * @brief Deep sleep, with or without the NODE_WAKE_S timer.  Does not
 *        return.
 *
 * @param timer true for the timer; false for off and for a role without a
 *              timer wake: only the RESET key or a power cycle starts the
 *              node again.
 */
static void deep_sleep(bool timer)
{
    if (timer) {
        (void)esp_sleep_enable_timer_wakeup((uint64_t)NODE_WAKE_S * 1000000u);
    }
    esp_deep_sleep_start();
}

/**
 * @brief Leave: the display node's LED strip and the C6-Zero's LED dark,
 *        the link ends, the sensor to its lowest current, then deep
 *        sleep.  Does not return, except on the touch-face boards, whose
 *        off is node_latch_off().
 *
 * @param act NODE_SLEEP or NODE_OFF.
 * @param low_reads The policy's low battery readings in a row, kept for the
 *        next wake.
 */
static void go_down(node_act_t act, uint8_t low_reads)
{
#if NODE_BOARD_TFACE
    /* The latch board's own off (node_latch.c): it returns, since on
     * USB the board runs on. */
    (void)act;
    (void)low_reads;
    node_latch_off();
#else
    const bool timer = act == NODE_SLEEP && node_role->timer_wake;
    ESP_LOGI(NODE_TAG, "%s", act == NODE_OFF
             ? "off: the RESET key starts the node again"
             : timer ? "sleep: a check every 10s, the RESET key starts the node"
                     : "sleep: the RESET key starts the node");
#if NODE_BOARD_DISPLAY
    node_strip_off();   /* a lit strip keeps its frame while its 5V stays */
#endif
#if NODE_BOARD_LED
    node_led_off();     /* the WS2812 keeps its colour while powered */
#endif
    node_ble_stop();
    vTaskDelay(pdMS_TO_TICKS(STOP_MS));
    node_role->sleep();
    s_wakes = 0u;
    s_low_reads = low_reads;
#if NC_BOARD_LATCH
    nc_power_release();  /* on the cell the board goes dark here */
#endif
    deep_sleep(timer);
#endif
}

/**
 * @brief Build and publish the status.
 *
 * @param bat_mv The cell, mV.
 */
static void publish_status(uint16_t bat_mv)
{
    rcnode_status_t s;
    memset(&s, 0, sizeof s);
    s.flags = node_bat_flags(bat_mv);
    s.vbat  = (s.flags & (RCNODE_ST_BAT_NONE | RCNODE_ST_BAT_ERR)) != 0u
              ? 0u : bat_mv;
    s.fw[0] = RCBENCH_VERSION_MAJOR;
    s.fw[1] = RCBENCH_VERSION_MINOR;
    s.fw[2] = RCBENCH_VERSION_PATCH;
    s.fw_rc = RCBENCH_VERSION_RC;
    if (atomic_load(&s_stay)) {
        s.flags |= RCNODE_ST_STAY;
    }
    if (node_ble_subscribed()) {
        s.flags |= RCNODE_ST_SUBSCRIBED;
    }
    if (atomic_load(&s_unbinding)) {
        s.flags |= RCNODE_ST_UNBIND;
    }
    s.dropped = node_ble_dropped();
    node_role->status(&s);
    node_ble_status(&s);
    taskENTER_CRITICAL(&s_last_mux);
    s_last = s;
    taskEXIT_CRITICAL(&s_last_mux);
}

/**
 * @brief The console's line, once a second.
 *
 * @param bat_mv The cell, mV, or NODE_BAT_ERR.
 */
static void print_line(uint16_t bat_mv)
{
    char role[200];
    node_role->line(role, sizeof role);
    rcnode_status_t s;
    node_last_status(&s);
    char link[24] = "none";
    int8_t rssi = 0;
    if (node_ble_linked()) {
        if (node_ble_rssi(&rssi)) {
            snprintf(link, sizeof link, "up %ddBm", (int)rssi);
        } else {
            snprintf(link, sizeof link, "up");
        }
    }
    char bat[16] = "error";
    if (bat_mv != NODE_BAT_ERR) {
        snprintf(bat, sizeof bat, "%u.%02uV", bat_mv / 1000u,
                 (bat_mv % 1000u) / 10u);
    }
    ESP_LOGI(NODE_TAG, "%s %s; link %s, sub %d, bat %s, errors %u, "
             "resets %u, dropped %u", node_role->word, role, link,
             node_ble_subscribed() ? 1 : 0, bat, (unsigned)s.errors,
             (unsigned)s.resets, (unsigned)s.dropped);
}

/**
 * @brief The unbind: STATUS with RCNODE_ST_UNBIND, then the link's end
 *        UNBIND_MS later; nothing without a link.
 */
static void unbind_now(void)
{
    if (!node_ble_linked()) {
        ESP_LOGI(NODE_TAG, "unbind: no panel linked");
        return;
    }
    atomic_store(&s_unbinding, true);
    publish_status(s_bat_last);
    vTaskDelay(pdMS_TO_TICKS(UNBIND_MS));
    node_ble_drop();
    atomic_store(&s_unbinding, false);
    ESP_LOGI(NODE_TAG, "unbind: the panel was told to forget the node; "
             "link ended");
}

/**
 * @brief The `node` task's loop, in app_main's task.  Does not return.
 */
static void node_loop(void)
{
    node_policy_t pol;
    node_policy_init(&pol, (uint32_t)(node_us() / 1000u), s_low_reads);
    node_linkgen_t lg;
    node_linkgen_init(&lg, (uint32_t)atomic_load(&s_link_gen));
    TickType_t next = xTaskGetTickCount() + pdMS_TO_TICKS(STEP_MS);
    for (;;) {
        const TickType_t now = xTaskGetTickCount();
        const TickType_t wait = (TickType_t)(next - now) > pdMS_TO_TICKS(STEP_MS)
                                ? 0 : (TickType_t)(next - now);
        ctl_item_t it;
        memset(&it, 0, sizeof it);
        const bool have = xQueueReceive(s_ctlq, &it, wait) == pdTRUE;
        if (node_linkgen_end_due(&lg, have, it.gen,
                                 (uint32_t)atomic_load(&s_link_gen))) {
            link_end();   /* before a newer link's write, or idle */
        }
        if (have) {
            const rcnode_ctl_t c = it.c;
            const bool down = c.op == RCNODE_OP_SLEEP || c.op == RCNODE_OP_OFF;
            if (down && devota_active()) {
                /* A firmware update's transfer or install runs. */
                ESP_LOGW(NODE_TAG, "%s refused: a firmware update runs",
                         c.op == RCNODE_OP_OFF ? "OFF" : "SLEEP");
            } else if (c.op == RCNODE_OP_SLEEP && NODE_BOARD_ALWAYS_ON) {
                ESP_LOGW(NODE_TAG, "SLEEP refused: the display node stays on");
            } else if (c.op == RCNODE_OP_SLEEP) {
                go_down(NODE_SLEEP, pol.low_reads);
            } else if (c.op == RCNODE_OP_OFF) {
                go_down(NODE_OFF, pol.low_reads);
            } else if (c.op == RCNODE_OP_ROLE) {
                (void)node_role_set(c.role);
            } else if (c.op == RCNODE_OP_CONFIG || c.op == RCNODE_OP_NAME
                       || c.op == RCNODE_OP_I228 || c.op == RCNODE_OP_SHUNT
                       || c.op == RCNODE_OP_RANGE || c.op == RCNODE_OP_FRONT) {
                node_set_control(&c);
            } else {
                if (c.op == RCNODE_OP_LANG || c.op == RCNODE_OP_LENGTH) {
                    /* LANG kept for the node's SETUP; LENGTH turns
                     * CONFIG to its 32-byte form on this link. */
                    node_set_control(&c);
                }
                node_role->control(&c);
            }
            continue;
        }
        if (atomic_exchange(&s_unbind_ask, false)) {
            unbind_now();
        }
        const int ask = atomic_exchange(&s_ask, NODE_RUN);
        if (ask != NODE_RUN && devota_active()) {
            ESP_LOGW(NODE_TAG, "%s refused: a firmware update runs",
                     ask == NODE_OFF ? "off" : "sleep");
        } else if (ask == NODE_SLEEP && NODE_BOARD_ALWAYS_ON) {
            ESP_LOGW(NODE_TAG, "sleep refused: the display node stays on");
        } else if (ask != NODE_RUN) {
            go_down((node_act_t)ask, pol.low_reads);
        }
        next += pdMS_TO_TICKS(STEP_MS);

        const uint16_t bat = node_bat_read();
        s_bat_last = bat;
        publish_status(bat);
        print_line(bat);
#if NODE_BOARD_TFACE
        node_latch_bat(bat);   /* the cutoff runs in either role */
#endif
#if !NODE_BOARD_ALWAYS_ON
        const node_inputs_t in = {
            .now_ms = (uint32_t)(node_us() / 1000u),
            .link   = node_ble_linked(),
            .pack   = node_role->busy(),
            .stay   = atomic_load(&s_stay),
            .bat_mv = bat,
            .update = devota_active(),
        };
        const node_act_t act = node_policy_step(&pol, &in);
        s_low_reads = pol.low_reads;
        if (act != NODE_RUN) {
            go_down(act, pol.low_reads);
        }
#endif
    }
}

/**
 * @brief The node's entry: the timer wake's quick check, or a full start
 *        that ends in the `node` task's loop.
 */
void app_main(void)
{
#if NODE_BOARD_TFACE
    node_board_hold();   /* before anything: the PWR key may be let go */
#endif
    const uint32_t causes = esp_sleep_get_wakeup_causes();
    if ((causes & BIT(ESP_SLEEP_WAKEUP_TIMER)) != 0u && node_role_wake()
        && node_role->timer_wake) {
        node_bat_init();
        ++s_wakes;
        node_policy_t p;
        node_policy_init(&p, 0u, s_low_reads);
        const uint16_t bat = node_bat_read();
        int32_t uv = 0;
        const bool answered = node_role->wake(&uv);
        const node_act_t act = node_policy_wake(&p, answered, uv, bat);
        s_low_reads = p.low_reads;
        if (act != NODE_RUN) {
            deep_sleep(act == NODE_SLEEP);
        }
    }

    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        (void)nvs_flash_erase();
        e = nvs_flash_init();
    }
    if (e != ESP_OK) {
        ESP_LOGE(NODE_TAG, "nvs: %s", esp_err_to_name(e));
    }
    if (!node_role_start()) {
        return;   /* no radio, no link, no console: the screen says why */
    }
    node_bat_init();   /* once a start: a timer wake that stays up set it up */
    ESP_LOGI(NODE_TAG, "rcbench node %s, role %s, %lu timer wakes before this start",
             RCBENCH_VERSION_STRING, node_role->word, (unsigned long)s_wakes);
    s_wakes = 0u;
    s_ctlq = xQueueCreate(CTL_QUEUE_LEN, sizeof(ctl_item_t));
    node_set_start(node_role->role == RCNODE_ROLE_POWER);
#if NODE_BOARD_TFACE
    node_board_start();  /* the expander's bus is free before the role's */
#endif
    node_role->start();
#if NODE_BOARD_DISPLAY
    node_disp_start();
    node_strip_start();
#endif
    node_ble_start(node_role->role);
#if NODE_BOARD_LED
    node_led_start();
#endif
    node_console_start();
    node_loop();
}
