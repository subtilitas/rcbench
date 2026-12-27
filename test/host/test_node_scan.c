/**
 * @file
 * @brief The node SETUP's I2C SCAN (firmware/node/main/common/node_scan.c),
 *         over fake parts.
 *
 * The failures this is about: an address of 0x08 to 0x77 skipped (the
 * edges, the display board's codec at 0x18 and touch at 0x38), a reserved
 * address asked, a byte written other than the 1-byte register pointer of
 * the INA228 check, the INA228 check run outside 0x40 to 0x4F, and a part
 * of another maker or another TI die marked as an INA228.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ina228.h"
#include "node_scan.h"
#include "tmp1075.h"

/** @brief A fake part: its address and its ID registers. */
typedef struct {
    uint8_t  addr;
    uint16_t maker;
    uint16_t device;
    uint16_t dieid;   /**< the TMP1075's DIEID (0Fh) */
} part_t;

/** @brief The fake bus: its parts and what was asked of it. */
typedef struct {
    const part_t *parts;
    size_t        n;
    unsigned      probes[128];   /**< per address */
    unsigned      reads[128];    /**< per address */
    uint8_t       regs_seen[8];  /**< the registers read, in order */
    unsigned      reg_n;
    unsigned      writes[128];   /**< data writes per address */
    unsigned      bytes_written; /**< data bytes written, all addresses */
    unsigned      bad_writes;    /**< writes other than one register pointer
                                      byte, or reads other than 2 bytes */
    bool          fail_reads;
} bus_t;

/** @brief The part at an address. */
static const part_t *at(const bus_t *b, uint8_t a)
{
    for (size_t i = 0; i < b->n; ++i) {
        if (b->parts[i].addr == a) {
            return &b->parts[i];
        }
    }
    return NULL;
}

/** @brief nscan_io_t's probe. */
static bool f_probe(void *ctx, uint8_t addr)
{
    bus_t *b = ctx;
    ++b->probes[addr & 0x7Fu];
    return at(b, addr) != NULL;
}

/** @brief nscan_io_t's write and read: every data byte written counted. */
static bool f_xfer(void *ctx, uint8_t addr, const uint8_t *wr, size_t wn,
                   uint8_t *rd, size_t rn)
{
    bus_t *b = ctx;
    if (wn > 0u) {
        ++b->writes[addr & 0x7Fu];
        b->bytes_written += (unsigned)wn;
    }
    if (wn != 1u || rn != 2u || rd == NULL) {
        ++b->bad_writes;
        return false;
    }
    const uint8_t reg = wr[0];
    ++b->reads[addr & 0x7Fu];
    if (b->reg_n < sizeof b->regs_seen) {
        b->regs_seen[b->reg_n++] = reg;
    }
    const part_t *p = at(b, addr);
    if (p == NULL || b->fail_reads) {
        return false;
    }
    const uint16_t v = reg == INA228_MANUFACTURER ? p->maker
                     : reg == INA228_DEVICE_ID    ? p->device
                     : reg == TMP1075_DIEID       ? p->dieid : 0u;
    rd[0] = (uint8_t)(v >> 8);
    rd[1] = (uint8_t)v;
    return true;
}

/** @brief The display node's bus with an INA228, an ADS1115, an INA238
 *         and parts at both edges. */
static const part_t k_parts[] = {
    { 0x08u, 0u, 0u, 0u },              /* the lowest address asked */
    { 0x18u, 0u, 0u, 0u },              /* ES8311 codec */
    { 0x38u, 0u, 0u, 0u },              /* FT6336G touch */
    { 0x40u, 0x5449u, 0x2281u, 0u },    /* INA228 */
    { 0x45u, 0x5449u, 0x2280u, 0u },    /* INA228, the MATEK's address */
    { 0x48u, 0x0000u, 0x8583u, 0u },    /* ADS1115: not TI's ID registers */
    { 0x4Au, 0x5449u, 0x2381u, 0u },    /* INA238: TI, another die */
    { 0x77u, 0u, 0u, 0u },              /* the highest address asked */
};

TEST_CASE(every_address_of_0x08_to_0x77_is_probed_once_and_no_other)
{
    bus_t b;
    memset(&b, 0, sizeof b);
    b.parts = k_parts;
    b.n = sizeof k_parts / sizeof k_parts[0];
    const nscan_io_t io = { f_probe, f_xfer, &b };
    nscan_t r;
    nscan_run(&io, &r);
    for (unsigned a = 0u; a < 128u; ++a) {
        const unsigned want = (a >= 0x08u && a <= 0x77u) ? 1u : 0u;
        if (b.probes[a] != want) {
            T_FAIL("address 0x%02X probed %u times", a, b.probes[a]);
        }
    }
    CHECK(r.done);
    CHECK_EQ(r.n, 8u);
    CHECK(nscan_answered(&r, 0x08u));
    CHECK(nscan_answered(&r, 0x18u));
    CHECK(nscan_answered(&r, 0x38u));
    CHECK(nscan_answered(&r, 0x77u));
    CHECK(!nscan_answered(&r, 0x41u));
}

TEST_CASE(only_ina228s_are_marked_by_the_maker_and_die_check)
{
    bus_t b;
    memset(&b, 0, sizeof b);
    b.parts = k_parts;
    b.n = sizeof k_parts / sizeof k_parts[0];
    const nscan_io_t io = { f_probe, f_xfer, &b };
    nscan_t r;
    nscan_run(&io, &r);
    CHECK_EQ(r.n_ina228, 2u);
    CHECK(nscan_is_ina228(&r, 0x40u));
    CHECK(nscan_is_ina228(&r, 0x45u));
    CHECK(!nscan_is_ina228(&r, 0x48u));
    CHECK(!nscan_is_ina228(&r, 0x4Au));
    CHECK_EQ(nscan_at(&r, 0u, true), 0x40u);
    CHECK_EQ(nscan_at(&r, 1u, true), 0x45u);
    CHECK_EQ(nscan_at(&r, 2u, true), 0u);
    CHECK_EQ(nscan_at(&r, 0u, false), 0x08u);
    CHECK_EQ(nscan_at(&r, 7u, false), 0x77u);
    CHECK_EQ(nscan_at(&r, 8u, false), 0u);
}

TEST_CASE(nothing_is_written_and_ids_are_read_only_in_0x40_to_0x5f)
{
    bus_t b;
    memset(&b, 0, sizeof b);
    b.parts = k_parts;
    b.n = sizeof k_parts / sizeof k_parts[0];
    /* The bus calls hold no write: the probe carries no data byte, and
     * the reads are MANUFACTURER_ID, DEVICE_ID and DIEID alone. */
    const nscan_io_t io = { f_probe, f_xfer, &b };
    nscan_t r;
    nscan_run(&io, &r);
    for (unsigned a = 0u; a < 128u; ++a) {
        const bool range = a >= TMP1075_ADDR_MIN && a <= TMP1075_ADDR_MAX;
        if (b.reads[a] != 0u && !(range && at(&b, (uint8_t)a) != NULL)) {
            T_FAIL("address 0x%02X read %u times", a, b.reads[a]);
        }
    }
    CHECK_EQ(b.reads[0x18], 0u);
    CHECK_EQ(b.reads[0x38], 0u);
    /* MANUFACTURER_ID answers 0000h: no INA228; then DIEID. */
    CHECK_EQ(b.reads[0x48], 2u);
    for (unsigned i = 0u; i < b.reg_n; ++i) {
        CHECK(b.regs_seen[i] == INA228_MANUFACTURER
              || b.regs_seen[i] == INA228_DEVICE_ID
              || b.regs_seen[i] == TMP1075_DIEID);
    }
}

TEST_CASE(an_empty_bus_and_failed_reads_mark_nothing)
{
    bus_t b;
    memset(&b, 0, sizeof b);
    const nscan_io_t io = { f_probe, f_xfer, &b };
    nscan_t r;
    nscan_run(&io, &r);
    CHECK(r.done);
    CHECK_EQ(r.n, 0u);
    b.parts = k_parts;
    b.n = sizeof k_parts / sizeof k_parts[0];
    b.fail_reads = true;
    nscan_run(&io, &r);
    CHECK_EQ(r.n, 8u);
    CHECK_EQ(r.n_ina228, 0u);
    nscan_run(NULL, &r);
    CHECK(r.done);
    CHECK_EQ(r.n, 0u);
    CHECK(!nscan_answered(NULL, 0x40u));
}

TEST_CASE(the_only_bytes_written_are_one_register_pointer_each_in_0x40_to_0x5f)
{
    bus_t b;
    memset(&b, 0, sizeof b);
    b.parts = k_parts;
    b.n = sizeof k_parts / sizeof k_parts[0];
    const nscan_io_t io = { f_probe, f_xfer, &b };
    nscan_t r;
    nscan_run(&io, &r);
    CHECK_EQ(b.bad_writes, 0u);
    unsigned sum = 0u;
    for (unsigned a = 0u; a < 128u; ++a) {
        const bool range = a >= TMP1075_ADDR_MIN && a <= TMP1075_ADDR_MAX;
        if (b.writes[a] != 0u && !(range && at(&b, (uint8_t)a) != NULL)) {
            T_FAIL("address 0x%02X written %u times", a, b.writes[a]);
        }
        sum += b.writes[a];
    }
    /* 0x40 and 0x45 (INA228): two pointers each; 0x4A (INA238): two and
     * DIEID; 0x48 answers no TI maker ID: one and DIEID. */
    CHECK_EQ(b.writes[0x40], 2u);
    CHECK_EQ(b.writes[0x45], 2u);
    CHECK_EQ(b.writes[0x4A], 3u);
    CHECK_EQ(b.writes[0x48], 2u);
    CHECK_EQ(sum, 9u);
    CHECK_EQ(b.bytes_written, 9u);   /* 1 byte a write, no register data */
}

/** @brief rpn2's bus: the INA228 and 8 TMP1075s at 0x48 to 0x4F, a TMP1075
 *         at 0x5F (A0, A1 on SCL), one beyond the range. */
static const part_t k_rpn[] = {
    { 0x38u, 0u, 0u, 0u },
    { 0x40u, 0x5449u, 0x2281u, 0u },
    { 0x48u, 0u, 0u, 0x7500u }, { 0x49u, 0u, 0u, 0x7500u },
    { 0x4Au, 0u, 0u, 0x7500u }, { 0x4Bu, 0u, 0u, 0x7500u },
    { 0x4Cu, 0u, 0u, 0x7500u }, { 0x4Du, 0u, 0u, 0x7500u },
    { 0x4Eu, 0u, 0u, 0x7500u }, { 0x4Fu, 0u, 0u, 0x7501u },  /* not 7500h */
    { 0x5Fu, 0u, 0u, 0x7500u },
    { 0x60u, 0u, 0u, 0x7500u },                             /* out of range */
};

TEST_CASE(tmp1075s_are_marked_by_dieid_in_0x40_to_0x5f)
{
    bus_t b;
    memset(&b, 0, sizeof b);
    b.parts = k_rpn;
    b.n = sizeof k_rpn / sizeof k_rpn[0];
    const nscan_io_t io = { f_probe, f_xfer, &b };
    nscan_t r;
    nscan_run(&io, &r);
    CHECK_EQ(r.n, 12u);
    CHECK_EQ(r.n_ina228, 1u);
    CHECK_EQ(r.n_tmp1075, 8u);
    for (uint8_t a = 0x48u; a <= 0x4Eu; ++a) {
        CHECK(nscan_is_tmp1075(&r, a));
        CHECK(!nscan_is_ina228(&r, a));
    }
    CHECK(!nscan_is_tmp1075(&r, 0x4Fu));
    CHECK(nscan_is_tmp1075(&r, 0x5Fu));
    CHECK(!nscan_is_tmp1075(&r, 0x60u));
    CHECK(!nscan_is_tmp1075(&r, 0x40u));
    CHECK_EQ(b.reads[0x60], 0u);
    CHECK_EQ(b.reads[0x38], 0u);
    CHECK_EQ(b.reads[0x5F], 1u);     /* above 0x4F: DIEID alone */
    CHECK(!nscan_is_tmp1075(NULL, 0x48u));
}

int main(void)
{
    RUN(every_address_of_0x08_to_0x77_is_probed_once_and_no_other);
    RUN(only_ina228s_are_marked_by_the_maker_and_die_check);
    RUN(nothing_is_written_and_ids_are_read_only_in_0x40_to_0x5f);
    RUN(an_empty_bus_and_failed_reads_mark_nothing);
    RUN(the_only_bytes_written_are_one_register_pointer_each_in_0x40_to_0x5f);
    RUN(tmp1075s_are_marked_by_dieid_in_0x40_to_0x5f);
    return test_summary("node_scan");
}
