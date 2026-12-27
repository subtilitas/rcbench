/**
 * @file
 * @brief SENSE on INA3221s another master sets up (shared/sense,
 *         sense_i3221_cfg_t .ro; board 4's rail controller owns the three at
 *         0x40 to 0x42): through the service and the schedule over the fake bus
 *         of fake_ina.h, and the bus's guard on its own.
 *
 * Under test: a set-up with three read-only parts and the J826 module's
 * INA228, run for 3s with a part dropping off and coming back, a part
 * reset and a bus held low -- not one write to 0x40 to 0x42, every read of
 * them at a shunt or bus register (01h to 06h), none of their addresses
 * scanned, every channel read, the parts online with no critical limit
 * held, Mask/Enable never read, the INA228 set up as on any board; the
 * same set-up without .ro writes them (so the first case fails without
 * the rule); the guard refusing a write and a read outside the window
 * without reaching the wire, leaving other addresses alone, and lifted by
 * a mask of 0; the board's roles giving the read-only mask.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "board_fix.h"
#include "fake_ina.h"
#include "out_bind.h"
#include "sense_svc.h"

#define I228_ADDR 0x45u

static fake_bus_t   fb;
static fake_part_t *ina[3];
static fake_part_t *i228;
static sense_svc_t  svc;
static sense_cmd_t  cmd;
static sense_snap_t snap;
static uint64_t     g_us;
static uint32_t     g_asked;    /* bit n: 0x40 + n was asked */

static uint64_t now_us(void *ctx)
{
    (void)ctx;
    return g_us;
}

static void recover(void *ctx)
{
    fake_bus_t *b = (fake_bus_t *)ctx;
    b->low = false;             /* the clear frees the held line */
}

static bool open_bus(void *ctx, uint8_t sda, uint8_t scl)
{
    (void)ctx;
    return sda == 4u && scl == 1u;
}

static void close_bus(void *ctx)
{
    (void)ctx;
}

static sense_err_t ask(void *ctx, uint8_t addr)
{
    fake_bus_t *b = (fake_bus_t *)ctx;
    if (addr >= 0x40u && addr < 0x60u) {
        g_asked |= 1u << (addr - 0x40u);
    }
    if (b->low) {
        return SENSE_BUS_LOW;
    }
    return (fake_find(b, addr) != NULL) ? SENSE_OK : SENSE_NACK;
}

/* Board 4's bus: the three ports' parts as the rail controller left them
 * (Configuration 7007h, limits written) and the module's INA228. */
static void rig(bool ro)
{
    sense_bus_t scratch;
    fake_bus_init(&fb, &scratch);
    for (unsigned a = 0; a < 3u; ++a) {
        ina[a] = fake_add(&fb, FAKE_INA3221, (uint8_t)(0x40u + a), 0.02);
        ina[a]->reg[INA3221_CONFIG] = INA3221_CONFIG_BENCH_ALL;
        ina[a]->reg[INA3221_CRIT1] = 0x1F40u;
        ina[a]->reg[INA3221_MASK_ENABLE] = INA3221_ME_CEN | INA3221_ME_CF2;
        for (unsigned ch = 0; ch < 3u; ++ch) {
            ina[a]->amps[ch]  = 0.1 * (double)(3u * a + ch + 1u);
            ina[a]->volts[ch] = 6.0;
        }
    }
    i228 = fake_add(&fb, FAKE_INA228, I228_ADDR, 200e-6);
    i228->volts[0] = 12.0;
    i228->amps[0]  = 3.0;
    g_us = 20000000u;
    g_asked = 0u;
    const sense_svc_io_t io = {
        .sched = { { fake_read, fake_write, &fb }, now_us, recover, &fb },
        .open = open_bus, .close = close_bus, .ask = ask,
    };
    sense_svc_init(&svc, &io);
    memset(&cmd, 0, sizeof(cmd));
    cmd.cfg_gen = 1u;
    cmd.sda = 4u;
    cmd.scl = 1u;
    cmd.parts.ina228_en = true;
    cmd.parts.ina228_addr = I228_ADDR;
    cmd.parts.ina228_shunt_uohm = 200u;
    cmd.parts.ina228_max_ma = 204800u;
    cmd.parts.i3221.fitted = 0x07u;
    for (unsigned c = 0; c < 9u; ++c) {
        cmd.parts.i3221.shunt_uohm[c] = 20000u;
        cmd.parts.i3221.crit_ma[c] = 4000u;     /* dropped while read only */
    }
    cmd.parts.i3221.fast = 0u;
    cmd.parts.i3221.ro = ro ? 0x07u : 0u;
    cmd.cap.rise_ua = SENSE_CAP_RISE_AUTO;
}

static void steps(unsigned n)
{
    for (unsigned k = 0; k < n; ++k) {
        sense_svc_step(&svc, &cmd, &snap);
        g_us += 1000u;
    }
}

TEST_CASE(read_only_parts_are_never_written_and_read_at_shunt_and_bus_only)
{
    rig(true);
    steps(500u);
    ina[1]->present = false;            /* off the bus, then back */
    steps(1200u);
    ina[1]->present = true;
    fake_reset3221(ina[2]);             /* reset under SENSE: not its to fix */
    steps(300u);
    fb.low = true;                      /* a line held: stuck, cleared */
    steps(5u);
    steps(1000u);
    for (unsigned a = 0; a < 3u; ++a) {
        unsigned writes = 0u, others = 0u, data = 0u;
        for (unsigned r = 0; r < 256u; ++r) {
            writes += ina[a]->writes[r];
            if (r >= INA3221_SHUNT1 && r <= 0x06u) {
                data += ina[a]->reads[r];
            } else {
                others += ina[a]->reads[r];
            }
        }
        CHECK_EQ(writes, 0u);
        CHECK_EQ(others, 0u);
        CHECK(data > 100u);
        CHECK_EQ(ina[a]->reads[INA3221_MASK_ENABLE], 0u);
        CHECK_EQ(snap.i3221[a], SENSE_PART_ONLINE);
    }
    /* Every channel read, shunt and bus. */
    for (unsigned a = 0; a < 3u; ++a) {
        for (unsigned ch = 0; ch < 3u; ++ch) {
            CHECK(ina[a]->reads[INA3221_SHUNT1 + 2u * ch] > 0u);
            CHECK(ina[a]->reads[INA3221_BUS1 + 2u * ch] > 0u);
        }
    }
    CHECK_EQ(g_asked & 0x07u, 0u);      /* never scanned */
    CHECK((g_asked & (1u << (I228_ADDR - 0x40u))) == 0u
          || snap.i228 == SENSE_PART_ONLINE);
    CHECK_EQ(snap.present & 0x07u, 0x07u);
    CHECK_EQ(snap.i3221_crit, 0u);
    CHECK_EQ(snap.i3221_have_flags, 0u);
    CHECK_EQ(svc.sched.bus.ro_refused, 0u);
    /* The rail controller's set-up stands; the INA228 is SENSE's. */
    CHECK_EQ(ina[0]->reg[INA3221_CRIT1], 0x1F40u);
    CHECK_EQ(snap.i228, SENSE_PART_ONLINE);
    CHECK(i228->writes[INA228_CONFIG] + i228->writes[INA228_ADC_CONFIG] > 0u);
}

TEST_CASE(the_same_set_up_without_the_rule_writes_the_parts)
{
    rig(false);
    steps(50u);
    unsigned writes = 0u;
    for (unsigned r = 0; r < 256u; ++r) {
        writes += ina[0]->writes[r];
    }
    CHECK(writes > 0u);
    CHECK(ina[0]->reads[INA3221_MANUFACTURER] > 0u);
}

TEST_CASE(the_guard_refuses_without_reaching_the_wire)
{
    sense_bus_t scratch;
    fake_bus_init(&fb, &scratch);
    fake_part_t *p = fake_add(&fb, FAKE_INA3221, 0x41u, 0.02);
    fake_part_t *q = fake_add(&fb, FAKE_INA3221, 0x43u, 0.02);
    const sense_i2c_t io = { fake_read, fake_write, &fb };
    sense_bus_t bus;
    sense_bus_init(&bus, &io);
    sense_bus_read_only(&bus, 0x02u, INA3221_RO_FIRST, INA3221_RO_LAST);
    uint8_t b[2];
    CHECK_EQ(sense_bus_write16(&bus, 0x41u, INA3221_CONFIG, 0x7007u),
             SENSE_BAD_ARG);
    CHECK_EQ(sense_bus_read(&bus, 0x41u, INA3221_MASK_ENABLE, b, 2u),
             SENSE_BAD_ARG);
    CHECK_EQ(sense_bus_read(&bus, 0x41u, INA3221_CONFIG, b, 2u), SENSE_BAD_ARG);
    CHECK_EQ(sense_bus_read(&bus, 0x41u, 0x07u, b, 2u), SENSE_BAD_ARG);
    CHECK_EQ(fb.transactions, 0u);
    CHECK_EQ(bus.ro_refused, 4u);
    CHECK_EQ(bus.errors, 0u);
    CHECK_EQ(sense_bus_read(&bus, 0x41u, INA3221_SHUNT1, b, 2u), SENSE_OK);
    CHECK_EQ(sense_bus_read(&bus, 0x41u, 0x06u, b, 2u), SENSE_OK);
    CHECK_EQ(p->reads[1] + p->reads[6], 2u);
    CHECK(!sense_bus_may_ask(&bus, 0x41u));
    /* Another address is not guarded. */
    CHECK(sense_bus_may_ask(&bus, 0x43u));
    CHECK_EQ(sense_bus_write16(&bus, 0x43u, INA3221_CONFIG, 0x7007u), SENSE_OK);
    CHECK_EQ(q->writes[INA3221_CONFIG], 1u);
    /* Lifted. */
    sense_bus_read_only(&bus, 0u, 0u, 0u);
    CHECK(sense_bus_may_ask(&bus, 0x41u));
    CHECK_EQ(sense_bus_write16(&bus, 0x41u, INA3221_CONFIG, 0x7007u), SENSE_OK);
}

TEST_CASE(the_boards_say_which_parts_are_read_only)
{
    CHECK_EQ(board_fix_ina_ro(outbind_roles(OUTBIND_BOARD_RSN9)), 0x07u);
    CHECK_EQ(board_fix_ina_ro(outbind_roles(OUTBIND_BOARD_RSN)), 0u);
    CHECK_EQ(board_fix_ina_ro(outbind_roles(OUTBIND_BOARD_RBMOD)), 0u);
    CHECK_EQ(board_fix_ina_ro(NULL), 0u);
}

int main(void)
{
    RUN(read_only_parts_are_never_written_and_read_at_shunt_and_bus_only);
    RUN(the_same_set_up_without_the_rule_writes_the_parts);
    RUN(the_guard_refuses_without_reaching_the_wire);
    RUN(the_boards_say_which_parts_are_read_only);
    return test_summary("sense_ro");
}
