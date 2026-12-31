/**
 * @file
 * @brief The example's IOmcu as its screens are told of it: it answers and
 *        nothing is connected to its ports.  KST and HITEC idle with their
 *        ports in PWM (render_srvn_bus.c), RECEIVER listens on S.BUS and
 *        hears nothing, its pass-through OFF, IOMCU shows the normal image running
 *        (render_iomcu.c), MOTOR & ESC's throttle is J2-1 DSHOT300, and the
 *        INA3221 at 0x40 reads the servo rail in 50ms windows of the
 *        supply's output (sim_supply.c).  Its PROG page reads its four
 *        programming ports in SERVO PWM and takes the panel's TARGET: SERVO's
 *        tester drives the port SET_SERVO_TARGET names.
 *
 * No link page is written or read: these are the views an answering IOmcu
 * leads to, handed to the screens once a frame as the panel's control task
 * hands over what its link modules read.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_iomcu.h"

#include <string.h>

#include "analyser_screen.h"
#include "card_state.h"
#include "hitec_panel.h"
#include "iomcu_screen.h"
#include "kst_panel.h"
#include "link_pages_kst.h"
#include "link_pages_la.h"
#include "motor_screen.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "port_view.h"
#include "rx_link.h"
#include "rx_pass_map.h"
#include "servo_screen.h"
#include "settings.h"
#include "sim_supply.h"
#include "ui_board.h"

/** @brief The meter's window, ms, as the IOmcu's SENSE page sends them. */
#define SIM_WIN_MS 50u

/** @brief When the last window went, and its number. */
static uint32_t s_win_ms;
static uint16_t s_win_num;  /**< see s_win_ms */

/**
 * @brief The programming ports' GPIOs, as the carrier's roles name them.
 * @param pins  takes LINK_PG_PORTS_MAX of them
 * @return the known mask: bit n for port n
 */
static uint8_t ports(uint8_t *pins)
{
    const uint8_t *prog = ui_board_roles()->prog;
    uint8_t known = 0u;
    for (unsigned n = 0u; n < LINK_PG_PORTS_MAX; ++n) {
        pins[n] = prog[n];
        known = (uint8_t)(known | (1u << n));
    }
    return known;
}

/**
 * @brief The programming port the panel's TARGET names, as the PROG page
 *        takes it.
 * @return 0 for the standard outputs, 1 + n for programming port n
 */
static uint8_t target(void)
{
    const float t = settings_get(SET_SERVO_TARGET);
    return (t >= 1.0f && t <= (float)LINK_PG_PORTS_MAX) ? (uint8_t)t : 0u;
}

/** @brief SERVO's tester on that port, as prog_link_drive() reports it. */
static void drive(void)
{
    const uint8_t t = target();
    if (t == 0u) {
        servo_screen_set_drive(0u, SERVO_SCREEN_NO_PIN, false);
    } else {
        servo_screen_set_drive(t, ui_board_roles()->prog[t - 1u], true);
    }
}

/** @brief KST and HITEC: the page read, the port in PWM, nothing running.
 *  @param now_ms the clock  @param armed the bench is ARMED */
static void programmers(uint32_t now_ms, bool armed)
{
    kst_prog_feed_t kf;
    memset(&kf, 0, sizeof(kf));
    kf.now_ms = now_ms;
    kf.rd.phase = KST_LINK_READY;
    kf.rd.known = true;
    kf.rd.port = LINK_KST_PWM;
    kf.armed = armed;
    kf.card = true;
    kf.card_state = (uint8_t)CARD_STATE_MOUNTED;
    kf.port_pin_known = ports(kf.port_pin);
    kf.target = target();
    kst_panel_feed(&kf);
    hitec_prog_feed_t hf;
    memset(&hf, 0, sizeof(hf));
    hf.now_ms = now_ms;
    hf.rd.phase = HITEC_LINK_READY;
    hf.rd.known = true;
    hf.armed = armed;
    hf.card = true;
    hf.card_state = (uint8_t)CARD_STATE_MOUNTED;
    hf.port_pin_known = ports(hf.port_pin);
    hf.target = target();
    hitec_panel_feed(&hf);
}

/** @brief RECEIVER: S.BUS open on the page, no frame heard.
 *  @param now_ms the clock */
static void receiver(uint32_t now_ms)
{
    rx_link_feed_t f;
    memset(&f, 0, sizeof(f));
    f.status = (uint8_t)RX_LINK_S_RUN;
    f.bus = (uint8_t)RXBUS_SBUS;
    f.open_bus = (uint8_t)RXBUS_SBUS;
    f.silent = true;
    f.ppm = true;
    f.now_ms = now_ms;
    f.read_ms = now_ms;
    analyser_screen_feed(&f);
    /* The pass-through's page read back, OFF. */
    rx_pass_feed_t p;
    memset(&p, 0, sizeof(p));
    p.up = true;
    p.has_page = true;
    p.known = true;
    p.bus = 0xFFu;
    rxp_ui_feed(&p);
}

/** @brief IOMCU: the normal image runs, both images carried. */
static void iomcu(void)
{
    iomcu_view_t v;
    memset(&v, 0, sizeof(v));
    v.link_up = true;
    v.la_carried = true;
    v.normal_carried = true;
    v.trig = LINK_LA_NO_TRIG;
    iomcu_screen_set_view(&v);
}

/** @brief The INA3221's window of the servo rail: the supply's current. */
static void rail_window(uint32_t now_ms)
{
    if ((uint32_t)(now_ms - s_win_ms) < SIM_WIN_MS) {
        return;
    }
    s_win_ms = now_ms;
    const int ma = (int)(sim_supply_amps() * 1000.0f + 0.5f);
    sense_link_win_t w;
    memset(&w, 0, sizeof(w));
    w.number = s_win_num++;
    w.current = true;
    w.voltage = true;
    w.mean_ma = (int16_t)ma;
    w.max_ma = (int16_t)ma;
    w.min_ma = (int16_t)ma;
    /* The rail is the PD mini's output: off, it reads nothing. */
    w.mean_mv = (uint16_t)(sim_supply_volts() * 1000.0f + 0.5f);
    w.min_mv = w.mean_mv;
    servo_screen_source_why(SERVO_SOURCE_WHY_NONE);
    servo_screen_window(&w, SERVO_SOURCE_INA3221, sim_supply_changes());
}

void sim_iomcu_init(void)
{
    uint8_t dshot = OUTBIND_PROTOS;
    for (uint8_t i = 0; i < OUTBIND_PROTOS; ++i) {
        if (strcmp(outbind_protos()[i].name, "DSHOT300") == 0) {
            dshot = i;
        }
    }
    motor_screen_set_throttle_protocol(dshot);
    /* The PROG page: four ports, each in SERVO PWM on its carrier pin. */
    port_view_t pv;
    port_view_unknown(&pv);
    pv.count = (uint8_t)LINK_PG_PORTS_MAX;
    pv.has_func = true;
    (void)ports(pv.pin);
    for (unsigned n = 0u; n < LINK_PG_PORTS_MAX; ++n) {
        pv.func[n] = (uint8_t)LINK_PG_FN_SERVO_PWM;
    }
    port_view_set(&pv);
}

void sim_iomcu_frame(uint32_t now_ms, bool armed)
{
    drive();
    programmers(now_ms, armed);
    receiver(now_ms);
    iomcu();
    /* The throttle on GPIO 1, J2-1, as the binding has it. */
    motor_screen_set_throttle_pins((uint64_t)1u << 1, true);
    rail_window(now_ms);
}
