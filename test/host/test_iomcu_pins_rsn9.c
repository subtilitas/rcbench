/**
 * @file
 * @brief The pins the IOmcu image for the servo node(9x) carrier (board 4) reserves at
 *         boot, and the boot chain that depends on them: main.c reserves
 *         outbind_reserved_mask() | IOMCU_RESERVED_PINS, restores the SENSE
 *         page's frame and map from the stored set-up, and SENSE then reads the
 *         three INA3221s.
 *
 * SENSE's pins are checked against the reserved set, so a reserved sensor bus
 * (GPIO 4 SDA, GPIO 1 SCL) leaves SENSE off and the SENSE_WIN pages empty.
 *
 *
 * Under test: RSN9_RESERVED_MASK is the catalogue's mask and the
 * firmware's; the map restore with that mask is taken (NACK 0, map in
 * force, FLAGS IN_FORCE); after 1,000 1ms ticks of fake INA3221s at 0x40
 * to 0x42 the window has HAVE, S1 to S9 carry current and voltage samples
 * and the three parts are ONLINE; a mask that holds the sensor bus
 * refuses the map with BAD_VALUE.
 *
 * SPDX-License-Identifier: MIT
 */
#define IOMCU_BOARD_RSN9 1
#include "iomcu_pins_check.h"

#include <string.h>

#include "board_fix.h"
#include "fake_ina.h"
#include "link_msg.h"
#include "link_pages_sense.h"
#include "link_pages_sense_map.h"
#include "out_store_rec.h"
#include "outputs.h"
#include "rsn9_pins.h"
#include "sense_map.h"
#include "sense_page.h"
#include "sense_svc.h"

#define RSN9 ((uint16_t)OUTBIND_BOARD_RSN9)

static fake_bus_t   fb;
static sense_svc_t  svc;
static sense_cmd_t  cmd;
static sense_snap_t snap;
static uint64_t     g_us;
static outputs_t    outs;
static sense_page_t pg;

static uint64_t now_us(void *c) { (void)c; return g_us; }
static void rec(void *c) { (void)c; }
static void cls(void *c) { (void)c; }

/* The bus opens on I2C0's pair, GPIO 4 and GPIO 1, and on nothing else. */
static bool opn(void *c, uint8_t sda, uint8_t scl)
{
    (void)c;
    return sda == RSN9_PIN_I2C0_SDA && scl == RSN9_PIN_I2C0_SCL;
}

static sense_err_t ask(void *c, uint8_t addr)
{
    return fake_find((fake_bus_t *)c, addr) != NULL ? SENSE_OK : SENSE_NACK;
}

/* main.c's order: the board's stored SENSE frame, then the stored map, with
 * @p reserved held by the outputs bank.  Returns the map restore's reply. */
static uint8_t boot(uint64_t reserved)
{
    out_store_t saved;
    out_store_cfg_defaults(&saved);
    board_fix_store(outbind_roles(RSN9), &saved);
    outputs_init(&outs, 0u);
    outputs_reserve_pins(&outs, reserved);
    sense_page_init(&pg);
    const uint8_t frame = sense_page_write(&pg, LINK_SN_ENABLE,
                                           (uint8_t)LINK_SN_CONFIG_COUNT,
                                           saved.sense, &outs, 0u);
    CHECK_EQ(frame, 0u);
    return sense_map_restore(&pg, saved.sense_map, saved.sense_map_set,
                             &outs, 0u);
}

/* Three INA3221s as the rail controller leaves them, port k drawing
 * 100mA * (k + 1) at 6.0V, then 1,000 ticks of SENSE's service. */
static void run_sense(void)
{
    sense_bus_t scratch;
    fake_bus_init(&fb, &scratch);
    for (unsigned a = 0; a < 3u; ++a) {
        fake_part_t *p = fake_add(&fb, FAKE_INA3221, (uint8_t)(0x40u + a), 0.02);
        p->reg[INA3221_CONFIG] = 0x7007u;
        for (unsigned ch = 0; ch < 3u; ++ch) {
            p->amps[ch]  = 0.1 * (double)(3u * a + ch + 1u);
            p->volts[ch] = 6.0;
        }
    }
    const sense_svc_io_t io = { .sched = { { fake_read, fake_write, &fb },
                                           now_us, rec, &fb },
                                .open = opn, .close = cls, .ask = ask };
    sense_svc_init(&svc, &io);
    memset(&cmd, 0, sizeof cmd);
    sense_page_cmd(&pg, &cmd);
    board_fix_crit(outbind_roles(RSN9), cmd.limit_ma, cmd.parts.i3221.crit_ma);
    cmd.parts.i3221.ro = board_fix_ina_ro(outbind_roles(RSN9));
    g_us = 20000000u;
    for (unsigned k = 0; k < 1000u; ++k) {
        sense_svc_step(&svc, &cmd, &snap);
        g_us += 1000u;
        if (k % 10u == 0u) {
            sense_page_publish(&pg, &snap, 0);
        }
    }
    sense_page_publish(&pg, &snap, 0);
}

/* The firmware's mask, the catalogue's mask and the header's are one. */
TEST_CASE(the_firmware_and_the_catalogue_reserve_the_same_pins)
{
    CHECK_EQ(outbind_reserved_mask(RSN9), RSN9_RESERVED_MASK);
    CHECK_EQ(IOMCU_RESERVED_PINS, RSN9_RESERVED_MASK);
    CHECK_EQ(~RSN9_RESERVED_MASK, RSN9_OUT_MASK | PINS_BIT(RSN9_PIN_I2C0_SDA)
                                      | PINS_BIT(RSN9_PIN_I2C0_SCL));
    CHECK((IOMCU_RESERVED_PINS & PINS_BIT(RSN9_PIN_I2C0_SDA)) == 0u);
    CHECK((IOMCU_RESERVED_PINS & PINS_BIT(RSN9_PIN_I2C0_SCL)) == 0u);
    CHECK((IOMCU_RESERVED_PINS & PINS_BIT(RSN9_PIN_I2C1_SDA)) != 0u);
    CHECK((IOMCU_RESERVED_PINS & PINS_BIT(RSN9_PIN_I2C1_SCL)) != 0u);
}

/* The mask main.c builds: the stored map is taken, SENSE runs, the window
 * fills. */
TEST_CASE(the_stored_sense_map_is_taken_and_the_ports_read)
{
    const uint64_t reserved = outbind_reserved_mask(RSN9) | IOMCU_RESERVED_PINS;
    CHECK_EQ(boot(reserved), 0u);
    CHECK(pg.map_set);
    uint16_t flags = 0u;
    sense_map_read(&pg, LINK_SM_FLAGS, 1u, &flags);
    CHECK_EQ(flags & LINK_SM_IN_FORCE, LINK_SM_IN_FORCE);
    run_sense();
    CHECK(snap.open);
    for (unsigned a = 0; a < 3u; ++a) {
        CHECK_EQ(snap.i3221[a], SENSE_PART_ONLINE);
    }
    uint16_t w[2][LINK_SX_COUNT];
    sense_xwin_read(&pg, 0u, 0u, LINK_SX_COUNT, w[0]);
    sense_xwin_read(&pg, 1u, 0u, LINK_SX_COUNT, w[1]);
    CHECK_EQ(w[0][LINK_SX_FLAGS] & LINK_SX_HAVE, LINK_SX_HAVE);
    CHECK_EQ(w[0][LINK_SX_FLAGS] & 0x0007u, 0x0007u);
    for (unsigned port = 0; port < RSN9_OUT_COUNT; ++port) {
        const uint16_t *e = w[port / LINK_SX_PER_PAGE];
        const unsigned k = port % LINK_SX_PER_PAGE;
        CHECK_EQ(e[LINK_SX_E(k, LINK_SX_E_FLAGS)],
                 LINK_SX_E_CURRENT | LINK_SX_E_VOLTAGE);
        const int ma = (int16_t)e[LINK_SX_E(k, LINK_SX_E_MEAN_MA)];
        const int want = 100 * (int)(port + 1u);
        CHECK(ma >= want - 5 && ma <= want + 5);
        const unsigned mv = e[LINK_SX_E(k, LINK_SX_E_MEAN_MV)];
        CHECK(mv >= 5900u && mv <= 6100u);
    }
}

/* A set that holds the sensor bus: the map is refused and SENSE stays off.
 * The mask the image carried before RSN9_RESERVED_MASK. */
TEST_CASE(a_reserved_sensor_bus_refuses_the_stored_map)
{
    const uint64_t reserved = outbind_reserved_mask(RSN9) | ~RSN9_OUT_MASK;
    CHECK_EQ(boot(reserved), LINK_NACK_BAD_VALUE);
    CHECK(!pg.map_set);
}

int main(void)
{
    iomcu_pins_check_run();
    RUN(the_firmware_and_the_catalogue_reserve_the_same_pins);
    RUN(the_stored_sense_map_is_taken_and_the_ports_read);
    RUN(a_reserved_sensor_bus_refuses_the_stored_map);
    return test_summary("iomcu_pins_rsn9");
}
