/**
 * @file
 * @brief The Bluetooth LE clients' task (firmware/panel/main/panel_blec.c, the
 *         panel's own code) on the real hub, with a stand-in for each client
 *         that writes its name and call into a trace.
 *
 * Cases:
 * - the_task_is_made_once_with_its_figures
 * - a_poll_calls_every_client_in_the_owners_order
 * - what_reaches_the_clients_from_the_other_tasks_reaches_each_of_them
 * - an_event_reaches_the_client_of_its_token_alone
 * - a_long_writes_bytes_are_the_clients
 * - a_client_gives_16_actions_in_a_poll_at_most
 *
 * SPDX-License-Identifier: MIT
 */
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "bleuart_hub.h"
#include "esp_timer.h"
#include "freertos/task.h"
#include "panel_ang.h"
#include "panel_bal.h"
#include "panel_ble.h"
#include "panel_blec.h"
#include "panel_devupd.h"
#include "panel_dial.h"
#include "panel_imu.h"
#include "panel_pnode.h"
#include "panel_print.h"
#include "panel_srv.h"

static char       g_trace[2048];
static jmp_buf    g_out;
static unsigned   g_polls;          /* the task's polls left */
static void     (*g_task)(void *);
static unsigned   g_made;
static bleu_evt_t g_evt;            /* the host stack's event, once */
static bool       g_evt_on;
static bleu_act_t g_act;            /* the action g_act_owner gives */
static int        g_act_owner = -1;
static unsigned   g_act_left;
static unsigned   g_acts;           /* actions NimBLE got */
static const uint8_t *g_long;       /* the bytes of the last long write */
static bool       g_long_nr;
static const uint8_t k_print[2] = { 1u, 2u };
static const uint8_t k_srv[2] = { 3u, 4u };

static void note(const char *who, const char *what)
{
    const size_t n = strlen(g_trace);
    (void)snprintf(g_trace + n, sizeof g_trace - n, "%s.%s ", who, what);
}

static bool step(int owner, bleu_act_t *out)
{
    if (owner != g_act_owner || g_act_left == 0u) {
        return false;
    }
    --g_act_left;
    *out = g_act;
    return true;
}

int64_t esp_timer_get_time(void) { return 5000000; }

void vTaskDelay(TickType_t ticks)
{
    CHECK_EQ(ticks, 5u);
    if (g_polls-- == 0u) {
        longjmp(g_out, 1);
    }
}

BaseType_t xTaskCreatePinnedToCore(void (*fn)(void *arg), const char *name,
                                   uint32_t stack, void *arg, UBaseType_t prio,
                                   TaskHandle_t *out, int core)
{
    (void)arg;
    (void)out;
    ++g_made;
    g_task = fn;
    CHECK_STR_EQ(name, "blec");
    CHECK_EQ(stack, 4096u);
    CHECK_EQ(prio, 2u);
    CHECK_EQ(core, 0);
    return pdPASS;
}

bool panel_ble_get(bleu_evt_t *out)
{
    if (!g_evt_on) {
        return false;
    }
    g_evt_on = false;
    *out = g_evt;
    return true;
}

bool panel_ble_do(const bleu_act_t *a, int *written)
{
    (void)a;
    (void)written;
    ++g_acts;
    return false;
}

int panel_ble_write_long(uint16_t conn, uint16_t handle, const uint8_t *data,
                         uint16_t len, uint16_t token)
{
    (void)conn;
    (void)handle;
    (void)len;
    (void)token;
    g_long = data;
    g_long_nr = false;
    return 0;
}

uint16_t panel_ble_write_long_nr(uint16_t conn, uint16_t handle,
                                 const uint8_t *data, uint16_t len)
{
    (void)conn;
    (void)handle;
    (void)len;
    g_long = data;
    g_long_nr = true;
    return 0;
}

#define CLIENT(name, owner)                                              \
    void panel_##name##_blec_poll(uint32_t now)                          \
    {                                                                    \
        CHECK_EQ(now, 5000u);                                            \
        note(#name, "poll");                                             \
    }                                                                    \
    void panel_##name##_blec_event(const bleu_evt_t *e, uint32_t now)    \
    {                                                                    \
        (void)e;                                                         \
        (void)now;                                                       \
        note(#name, "event");                                            \
    }                                                                    \
    bool panel_##name##_blec_step(uint32_t now, bleu_act_t *out)         \
    {                                                                    \
        (void)now;                                                       \
        note(#name, "step");                                             \
        return step(owner, out);                                         \
    }                                                                    \
    void panel_##name##_blec_publish(uint32_t now)                       \
    {                                                                    \
        (void)now;                                                       \
        note(#name, "publish");                                          \
    }                                                                    \
    void panel_##name##_start(void) { note(#name, "start"); }
CLIENT(imu, 0)
CLIENT(dial, 1)
CLIENT(pnode, 2)
CLIENT(bal, 3)
CLIENT(devupd, 4)
CLIENT(print, 5)
CLIENT(ang, 6)
CLIENT(srv, 7)

#define TEXT(name)                                                       \
    void panel_##name##_text_changed(setting_text_id_t id)               \
    {                                                                    \
        CHECK_EQ(id, SET_TEXT_PRN_NAME);                                 \
        note(#name, "text");                                             \
    }
#define SETTING(name)                                                    \
    void panel_##name##_settings_changed(setting_id_t id)                \
    {                                                                    \
        CHECK_EQ(id, SET_ANODE_EN);                                      \
        note(#name, "setting");                                          \
    }
#define LIVE(name)                                                       \
    void panel_##name##_set_live(bool live)                              \
    {                                                                    \
        note(#name, live ? "live" : "safe");                             \
    }
TEXT(imu)
TEXT(dial)
TEXT(pnode)
TEXT(bal)
TEXT(print)
TEXT(ang)
TEXT(srv)
SETTING(imu)
SETTING(dial)
SETTING(pnode)
SETTING(bal)
SETTING(ang)
SETTING(srv)
LIVE(imu)
LIVE(bal)
LIVE(ang)

void panel_devupd_blec_chunks(uint32_t now)
{
    (void)now;
    note("devupd", "chunks");
}
const uint8_t *panel_print_blec_ext(const bleu_act_t *a)
{
    (void)a;
    return k_print;
}
const uint8_t *panel_srv_blec_ext(const bleu_act_t *a)
{
    (void)a;
    return k_srv;
}

/* @p polls of the task; the trace is theirs. */
static void run(unsigned polls)
{
    panel_blec_start();
    g_trace[0] = '\0';
    g_acts = 0u;
    g_polls = polls;
    if (setjmp(g_out) == 0) {
        g_task(NULL);
    }
}

TEST_CASE(the_task_is_made_once_with_its_figures)
{
    panel_blec_start();
    panel_blec_start();
    CHECK_EQ(g_made, 1u);
}

TEST_CASE(a_poll_calls_every_client_in_the_owners_order)
{
    run(1u);
    CHECK_STR_EQ(g_trace,
                 "imu.poll dial.poll pnode.poll bal.poll devupd.poll "
                 "print.poll ang.poll srv.poll "
                 "imu.step dial.step pnode.step bal.step devupd.step "
                 "print.step ang.step srv.step "
                 "devupd.chunks "
                 "imu.publish dial.publish pnode.publish bal.publish "
                 "devupd.publish print.publish ang.publish srv.publish ");
}

TEST_CASE(what_reaches_the_clients_from_the_other_tasks_reaches_each_of_them)
{
    g_trace[0] = '\0';
    panel_blec_boot();
    CHECK_STR_EQ(g_trace, "imu.start dial.start pnode.start bal.start "
                          "devupd.start print.start ang.start srv.start ");
    g_trace[0] = '\0';
    panel_blec_text_changed(SET_TEXT_PRN_NAME);
    CHECK_STR_EQ(g_trace, "imu.text dial.text pnode.text bal.text print.text "
                          "ang.text srv.text ");
    g_trace[0] = '\0';
    panel_blec_settings_changed(SET_ANODE_EN);
    CHECK_STR_EQ(g_trace, "imu.setting dial.setting pnode.setting "
                          "bal.setting ang.setting srv.setting ");
    g_trace[0] = '\0';
    panel_blec_set_live(true);
    panel_blec_set_live(false);
    CHECK_STR_EQ(g_trace, "imu.live bal.live ang.live imu.safe bal.safe "
                          "ang.safe ");
}

TEST_CASE(an_event_reaches_the_client_of_its_token_alone)
{
    static const char *const k_name[] = {
        "imu", "dial", "pnode", "bal", "devupd", "print", "ang", "srv",
    };
    for (unsigned o = 0u; o < 8u; ++o) {
        char want[24];
        memset(&g_evt, 0, sizeof g_evt);
        g_evt.kind = BLEU_EV_WRITE_DONE;
        g_evt.token = (uint16_t)(o << 13 | 1u);
        g_evt_on = true;
        CHECK_EQ(bleu_token_owner(g_evt.token), o);
        run(1u);
        (void)snprintf(want, sizeof want, "%s.event ", k_name[o]);
        const char *at = strstr(g_trace, ".event ");
        CHECK(at != NULL && strstr(at + 1, ".event ") == NULL);
        CHECK(strstr(g_trace, want) != NULL);
    }
}

TEST_CASE(a_long_writes_bytes_are_the_clients)
{
    for (unsigned o = 0u; o < 8u; ++o) {
        for (unsigned nr = 0u; nr < 2u; ++nr) {
            memset(&g_act, 0, sizeof g_act);
            g_act.kind = nr != 0u ? BLEU_ACT_WRITE_NR_EXT : BLEU_ACT_WRITE_EXT;
            g_act.token = (uint16_t)(o << 13 | 1u);
            g_act_owner = (int)o;
            g_act_left = 1u;
            g_long = k_print + 1;           /* neither client's */
            run(1u);
            CHECK(g_long == (o == 5u ? k_print : o == 7u ? k_srv : NULL));
            CHECK_EQ(g_long_nr, nr != 0u);
        }
    }
    g_act_owner = -1;
}

TEST_CASE(a_client_gives_16_actions_in_a_poll_at_most)
{
    memset(&g_act, 0, sizeof g_act);
    g_act.kind = BLEU_ACT_WRITE;
    g_act.token = (uint16_t)(2u << 13 | 1u);
    g_act_owner = 2;
    g_act_left = 40u;
    run(1u);
    CHECK_EQ(g_acts, 16u);
    CHECK_EQ(g_act_left, 24u);
    g_act_owner = -1;
}

int main(void)
{
    RUN(the_task_is_made_once_with_its_figures);
    RUN(a_poll_calls_every_client_in_the_owners_order);
    RUN(what_reaches_the_clients_from_the_other_tasks_reaches_each_of_them);
    RUN(an_event_reaches_the_client_of_its_token_alone);
    RUN(a_long_writes_bytes_are_the_clients);
    RUN(a_client_gives_16_actions_in_a_poll_at_most);
    return test_summary("panel_blec");
}
