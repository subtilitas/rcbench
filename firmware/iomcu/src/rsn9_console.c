/**
 * @file
 * @brief The servo node(9x)'s bring-up words; see rsn9_console.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rsn9_console.h"

#include "link_msg.h"

#if IOMCU_CONSOLE && defined(IOMCU_BOARD_RSN9) && IOMCU_BOARD_RSN9

#include <string.h>

#include "console_hw.h"
#include "iomcu_rsn9.h"
#include "iomcu_rsn9_hw.h"
#include "link_page_ids.h"
#include "link_pages_power.h"
#include "page_console.h"
#include "rsn9_kv.h"
#include "rsn9_pins.h"
#include "rsn9_rail.h"

/** @brief The link device the POWER writes go through. */
static const link_dev_t *s_dev_c;
/** @brief The tests of the run under way; 0 for none. */
static uint8_t s_watch;
/** @brief The request and answer of a page write, off the stack. */
static link_msg_t s_req;
/** @brief The answer. */
static link_msg_t s_reply;

/** @brief The tests by name. */
static const struct {
    const char *name; /**< as typed */
    uint8_t     bits; /**< RSN9_TEST_* */
} k_tests[] = {
    { "f7", RSN9_TEST_F7 },   { "f8", RSN9_TEST_F8 },
    { "f9a", RSN9_TEST_F9A }, { "f9b", RSN9_TEST_F9B },
    { "ports", RSN9_TEST_PORTS }, { "all", RSN9_TEST_ALL },
};

/** @brief The names of the link's refusals, by LINK_NACK_*. */
static const char *const k_nacks[] = {
    "OK", "BAD_PAGE", "BAD_RANGE", "READ_ONLY", "BAD_VALUE", "NOT_ARMED",
    "BUSY",
};

/**
 * @brief A state's name.
 * @param s the state
 * @return a constant string
 */
static const char *state_name(rsn9_state_t s)
{
    return rsn9_kv_state_name((unsigned)s);
}

/**
 * @brief A refusal's name.
 * @param nack LINK_NACK_*
 * @return a constant string
 */
static const char *nack_name(unsigned nack)
{
    return nack < sizeof k_nacks / sizeof k_nacks[0] ? k_nacks[nack] : "?";
}

/**
 * @brief Write POWER registers through the link device, as a panel does.
 * @param off first register
 * @param n   count
 * @param in  values
 * @return true when acknowledged; a refusal is said
 */
static bool power_write_regs(uint8_t off, uint8_t n, const uint16_t *in)
{
    memset(&s_req, 0, sizeof s_req);
    s_req.op = LINK_OP_WRITE;
    s_req.page = LINK_PAGE_POWER;
    s_req.offset = off;
    s_req.count = n;
    memcpy(s_req.regs, in, (size_t)n * sizeof(uint16_t));
    if (s_dev_c == NULL || !link_dev_apply(s_dev_c, &s_req, &s_reply)) {
        console_hw_say("err rsn9: no link device");
        return false;
    }
    if (s_reply.op != LINK_OP_ACK) {
        console_hw_say("nack POWER off=%u: %s (%u)", (unsigned)off,
                       nack_name(s_reply.regs[0]), (unsigned)s_reply.regs[0]);
        return false;
    }
    return true;
}

/**
 * @brief Read one POWER register through the link device.
 * @param off the register
 * @param out receives it
 * @return true on data
 */
static bool power_read_reg(uint8_t off, uint16_t *out)
{
    memset(&s_req, 0, sizeof s_req);
    s_req.op = LINK_OP_READ;
    s_req.page = LINK_PAGE_POWER;
    s_req.offset = off;
    s_req.count = 1u;
    if (s_dev_c == NULL || !link_dev_apply(s_dev_c, &s_req, &s_reply)
        || s_reply.op != LINK_OP_DATA) {
        return false;
    }
    *out = s_reply.regs[0];
    return true;
}

/**
 * @brief What is expected at an address.
 * @param bus 0 or 1
 * @param a   7-bit address
 * @return a name, or NULL for an address nothing is expected at
 */
static const char *expected(uint8_t bus, uint8_t a)
{
    if (bus == 1u) {
        return a == 0x75u ? "TPS55285" : NULL;
    }
    switch (a) {
    case 0x08u: return "HUSB238";
    case 0x40u: return "INA3221 ports 1-3";
    case 0x41u: return "INA3221 ports 4-6";
    case 0x42u: return "INA3221 ports 7-9";
    case 0x44u: return "J826 module (solder bridge)";
    case 0x45u: return "J826 module (as shipped)";
    default: return NULL;
    }
}

/**
 * @brief Scan one bus, 0x08 to 0x77, and name what answers and what is
 *        expected and silent.
 * @param bus 0 or 1
 */
static void scan_bus(uint8_t bus)
{
    unsigned found = 0u;
    bool seen[0x78];
    memset(seen, 0, sizeof seen);
    for (uint8_t a = 0x08u; a < 0x78u; ++a) {
        const int rc = rsn9_i2c_probe(bus, a);
        if (rc == RSN9_PROBE_TIMEOUT) {
            console_hw_say("I2C%u: the lines do not move at 0x%02X: held low "
                           "(I2C1 has no pull-ups while RAIL_EN is low)",
                           (unsigned)bus, (unsigned)a);
            break;
        }
        if (rc == RSN9_PROBE_ACK) {
            seen[a] = true;
            ++found;
            const char *e = expected(bus, a);
            console_hw_say("I2C%u 0x%02X answers: %s", (unsigned)bus,
                           (unsigned)a, e != NULL ? e : "NOT EXPECTED");
        }
    }
    for (uint8_t a = 0x08u; a < 0x78u; ++a) {
        const char *e = expected(bus, a);
        /* The J826 module is optional; one of its two addresses suffices. */
        if (e != NULL && !seen[a] && a != 0x44u && a != 0x45u) {
            console_hw_say("I2C%u 0x%02X silent: %s%s", (unsigned)bus,
                           (unsigned)a, e,
                           (bus == 1u && !rsn9_rail_en_level())
                               ? " (expected: RAIL_EN is low)" : " MISSING");
        }
    }
    console_hw_say("I2C%u: %u addresses answer", (unsigned)bus, found);
}

/** @brief `rsn9 scan`. */
static void cmd_scan(void)
{
    rsn9_status_t st;
    rsn9_ctl_status(&st);
    console_hw_say("rsn9 scan: RAIL_EN %s, controller %s",
                   rsn9_rail_en_level() ? "high" : "low", state_name(st.state));
    scan_bus(0u);
    scan_bus(1u);
}

/**
 * @brief `rsn9 adc [avdd <mV>]`.
 * @param tok tokens
 * @param n   count
 */
static void cmd_adc(char **tok, unsigned n)
{
    if (n == 4u && strcmp(tok[2], "avdd") == 0) {
        uint32_t mv = 0u;
        if (!page_console_number(tok[3], &mv) || mv > 0xFFFFu
            || !rsn9_avdd_set((uint16_t)mv)) {
            console_hw_say("err usage: rsn9 adc avdd <%u-%u mV>",
                           (unsigned)RSN9_ADC_AVDD_MIN_MV,
                           (unsigned)RSN9_ADC_AVDD_MAX_MV);
            return;
        }
    } else if (n != 2u) {
        console_hw_say("err usage: rsn9 adc [avdd <mV>]");
        return;
    }
    uint16_t vin = 0u;
    uint16_t rail = 0u;
    rsn9_adc_raw(&vin, &rail);
    const uint16_t a = rsn9_avdd();
    console_hw_say("rsn9 adc: AVDD %umV; VIN raw %u = %umV; RAIL raw %u = %umV",
                   (unsigned)a, (unsigned)vin,
                   (unsigned)rsn9_vin_mv_at(vin, a), (unsigned)rail,
                   (unsigned)rsn9_rail_mv_at(rail, a));
    console_hw_say("rsn9 adc: cut under VIN raw %u (8000mV), over RAIL raw %u "
                   "(9000mV); %lu sampler restarts",
                   (unsigned)rsn9_vin_ok_raw_at(a),
                   (unsigned)rsn9_rail_max_raw_at(a),
                   (unsigned long)rsn9_resyncs());
}

/**
 * @brief A voltage as typed, "5.0" or "5", to mV.
 * @param s  the text
 * @param mv receives the value
 * @return true for one digit group, a point and at most 3 decimals
 */
static bool parse_volts(const char *s, uint32_t *mv)
{
    uint32_t v = 0u;
    uint32_t scale = 1000u;
    bool point = false;
    bool digit = false;
    for (; *s != '\0'; ++s) {
        if (*s == '.' && !point) {
            point = true;
        } else if (*s >= '0' && *s <= '9') {
            digit = true;
            if (!point) {
                v = v * 10u + (uint32_t)(*s - '0');
                if (v > 99u) {
                    return false;
                }
            } else {
                if (scale == 1u) {
                    return false;
                }
                scale /= 10u;
                v = v * 10u + (uint32_t)(*s - '0');
            }
        } else {
            return false;
        }
    }
    *mv = v * scale;
    return digit;
}

/**
 * @brief `rsn9 rail <V>|off`.
 * @param tok tokens
 * @param n   count
 */
static void cmd_rail(char **tok, unsigned n)
{
    if (n != 3u) {
        console_hw_say("err usage: rsn9 rail <0.8-8.4>|off");
        return;
    }
    if (strcmp(tok[2], "off") == 0) {
        const uint16_t off = 0u;
        if (power_write_regs(LINK_PW_RAIL, 1u, &off)) {
            console_hw_say("rsn9 rail off");
        }
        return;
    }
    uint32_t mv = 0u;
    if (!parse_volts(tok[2], &mv) || mv < LINK_PW_MV_MIN || mv > LINK_PW_MV_MAX) {
        console_hw_say("err usage: rsn9 rail <0.8-8.4>|off");
        return;
    }
    const uint16_t set = (uint16_t)mv;
    const uint16_t none = 0u;
    const uint16_t on = 1u;
    if (power_write_regs(LINK_PW_PORT_WANT, 1u, &none)
        && power_write_regs(LINK_PW_RAIL_MV, 1u, &set)
        && power_write_regs(LINK_PW_RAIL, 1u, &on)) {
        console_hw_say("rsn9 rail asked on at %umV, every port off; the first "
                       "start after a restart runs F7, F8, F9 and the port check",
                       (unsigned)set);
    }
}

/**
 * @brief `rsn9 port <1-9> on|off`: on switches that port alone.
 * @param tok tokens
 * @param n   count
 */
static void cmd_port(char **tok, unsigned n)
{
    uint32_t k = 0u;
    const bool on = n == 4u && strcmp(tok[3], "on") == 0;
    if (n != 4u || !page_console_number(tok[2], &k) || k < 1u || k > 9u
        || (!on && strcmp(tok[3], "off") != 0)) {
        console_hw_say("err usage: rsn9 port <1-9> on|off");
        return;
    }
    uint16_t want = 0u;
    if (!power_read_reg(LINK_PW_PORT_WANT, &want)) {
        console_hw_say("err rsn9: POWER does not read");
        return;
    }
    const uint16_t bit = (uint16_t)(1u << (k - 1u));
    want = on ? bit : (uint16_t)(want & ~bit);
    if (power_write_regs(LINK_PW_PORT_WANT, 1u, &want)) {
        console_hw_say("rsn9 port %lu %s", (unsigned long)k,
                       on ? "on, every other port off" : "off");
    }
}

/**
 * @brief `rsn9 test <name>`.
 * @param tok tokens
 * @param n   count
 */
static void cmd_test(char **tok, unsigned n)
{
    uint8_t bits = 0u;
    for (unsigned i = 0; n == 3u && i < sizeof k_tests / sizeof k_tests[0]; ++i) {
        if (strcmp(tok[2], k_tests[i].name) == 0) {
            bits = k_tests[i].bits;
        }
    }
    if (bits == 0u) {
        console_hw_say("err usage: rsn9 test f7|f8|f9a|f9b|ports|all");
        return;
    }
    const uint8_t nack = rsn9_ctl_test(bits);
    if (nack != 0u) {
        console_hw_say("rsn9 test refused: %s (%u): needs a live heartbeat, "
                       "an A4 chip, the bank SAFE, RAIL 0 and the port switches",
                       nack_name(nack), (unsigned)nack);
        return;
    }
    s_watch = bits;
    console_hw_say("rsn9 test %s: started at 5000mV", tok[2]);
}

/** @brief `rsn9 status`. */
static void cmd_status(void)
{
    rsn9_status_t st;
    rsn9_ctl_status(&st);
    const rsn9_reason_t kept = rsn9_ctl_kept();
    console_hw_say("rsn9 state %s, reason %s, kept %s%s; asked %s at %umV",
                   state_name(st.state), rsn9_reason_name(st.reason),
                   rsn9_reason_name(kept), st.latched ? ", held until restart" : "",
                   rsn9_ctl_requested() ? "on" : "off", (unsigned)st.set_mv);
    const rsn9_hw_t *hw = rsn9_hw();
    console_hw_say("rsn9 VIN %umV RAIL %umV; RAIL_EN %s, cut 0x%02X; ports on 0x%03X; "
                   "heartbeat %s; CRIT_N %s; TPS_INT_N %s",
                   (unsigned)st.vin_mv, (unsigned)st.rail_mv,
                   rsn9_rail_en_level() ? "high" : "low", (unsigned)rsn9_cut(),
                   (unsigned)st.ports, hw->hb_running(hw->ctx) ? "running" : "none",
                   hw->crit_n(hw->ctx) ? "high" : "LOW",
                   hw->tps_int_n(hw->ctx) ? "high" : "LOW");
    console_hw_say("rsn9 contract read %u attached %u %umV %umA; IOUT_LIMIT %umA; %s",
                   (unsigned)st.contract.read_ok, (unsigned)st.contract.attached,
                   (unsigned)st.contract.mv, (unsigned)st.contract.ma,
                   (unsigned)st.ilim_ma, st.fpwm ? "FPWM" : "PFM");
    console_hw_say("rsn9 SW_FITTED %s; port check %s, found 0x%03X%s; tested %u, "
                   "F9b skipped %u; restarts %u; STATUS 0x%02X; CRIT port %u",
                   st.sw_fitted ? "fitted" : "not fitted",
                   st.ports_checked ? "done" : "not run", (unsigned)st.ports_found,
                   st.sw_mismatch ? ", DIFFERS FROM SW_FITTED" : "",
                   (unsigned)st.tested, (unsigned)st.f9b_skipped,
                   (unsigned)st.restarts, (unsigned)st.conv_status,
                   (unsigned)st.crit_port);
    console_hw_say("rsn9 last times: ack %ums, F7 fall %ums, F8 fall %ums, F9b fall "
                   "%ums, F9a %umV; HB_PAUSE 0x%04X",
                   (unsigned)st.ack_ms, (unsigned)st.f7_fall_ms,
                   (unsigned)st.f8_fall_ms, (unsigned)st.f9b_fall_ms,
                   (unsigned)st.f9a_mv, (unsigned)rsn9_pause_reg());
}

/** @brief `rsn9 status kv`: the status line (rsn9_kv.h), as the release
 *         image prints it every 500ms. */
static void cmd_status_kv(void)
{
    static char line[RSN9_KV_BUF];
    if (rsn9_ctl_kv(line, sizeof line) > 0u) {
        console_hw_say("%s", line);
    }
}

/**
 * @brief The result of one test of a finished run.
 * @param st   the report
 * @param bit  RSN9_TEST_*
 * @param name its name
 */
static void say_test(const rsn9_status_t *st, uint8_t bit, const char *name)
{
    if ((s_watch & bit) == 0u) {
        return;
    }
    const bool pass = (st->tests_run & bit) != 0u;
    if (bit == RSN9_TEST_F9B && !pass && st->f9b_skipped && st->state == RSN9_ST_OFF) {
        console_hw_say("rsn9 test f9b skipped: no port reads over 2mA; needs a load");
        return;
    }
    switch (bit) {
    case RSN9_TEST_F7:
        console_hw_say("rsn9 test %s %s: ack %ums, fall to 1.0V %ums (limit %ums)",
                       name, pass ? "pass" : "FAIL", (unsigned)st->ack_ms,
                       (unsigned)st->f7_fall_ms, (unsigned)RSN9_GATE_TEST_MS);
        break;
    case RSN9_TEST_F8:
        console_hw_say("rsn9 test %s %s: fall to 1.0V %ums after the pause "
                       "request (limit %ums)", name, pass ? "pass" : "FAIL",
                       (unsigned)st->f8_fall_ms, (unsigned)RSN9_F8_FALL_MS);
        break;
    case RSN9_TEST_F9A:
        console_hw_say("rsn9 test %s %s: RAIL %umV after %ums with OE 0, DISCHG 0 "
                       "(at least 4500mV)", name, pass ? "pass" : "FAIL",
                       (unsigned)st->f9a_mv, (unsigned)RSN9_F9A_MS);
        break;
    case RSN9_TEST_F9B:
        console_hw_say("rsn9 test %s %s: fall to 1.0V %ums after CRIT_N (limit %ums)",
                       name, pass ? "pass" : "FAIL", (unsigned)st->f9b_fall_ms,
                       (unsigned)RSN9_GATE_TEST_MS);
        break;
    default:
        console_hw_say("rsn9 test %s %s: found 0x%03X%s", name,
                       pass ? "pass" : "FAIL", (unsigned)st->ports_found,
                       st->sw_mismatch ? ", DIFFERS FROM SW_FITTED" : "");
        for (unsigned k = 0; pass && k < RSN9_PORTS; ++k) {
            console_hw_say("rsn9 port %u: on %umV, off %umV after %ums: %s",
                           k + 1u, (unsigned)st->port_on_mv[k],
                           (unsigned)st->port_off_mv[k],
                           (unsigned)RSN9_PORT_SETTLE_MS,
                           ((st->ports_found >> k) & 1u) != 0u ? "switch" : "MISSING");
        }
        break;
    }
}

void rsn9_console_pass(void)
{
    if (s_watch == 0u) {
        return;
    }
    rsn9_status_t st;
    rsn9_ctl_status(&st);
    if (st.test_only || (st.state != RSN9_ST_OFF && st.state != RSN9_ST_FAULT)) {
        return;
    }
    say_test(&st, RSN9_TEST_F7, "f7");
    say_test(&st, RSN9_TEST_F8, "f8");
    say_test(&st, RSN9_TEST_F9A, "f9a");
    say_test(&st, RSN9_TEST_F9B, "f9b");
    say_test(&st, RSN9_TEST_PORTS, "ports");
    if (st.state == RSN9_ST_FAULT) {
        console_hw_say("rsn9 test stopped: %s%s", rsn9_reason_name(st.reason),
                       st.latched ? ", held until restart" : "");
        if (st.reason == RSN9_R_PORT_SHORT) {
            console_hw_say("rsn9 port %u powered with its EN low",
                           (unsigned)st.port_fault + 1u);
        }
    }
    s_watch = 0u;
}

void rsn9_console_init(const link_dev_t *dev)
{
    s_dev_c = dev;
}

bool rsn9_console_line(void *ctx, char **tok, unsigned n)
{
    (void)ctx;
    if (n < 1u || strcmp(tok[0], "rsn9") != 0) {
        return false;
    }
    const char *sub = n >= 2u ? tok[1] : "";
    if (strcmp(sub, "status") == 0 && n == 2u) {
        cmd_status();
    } else if (strcmp(sub, "status") == 0 && n == 3u && strcmp(tok[2], "kv") == 0) {
        cmd_status_kv();
    } else if (strcmp(sub, "scan") == 0 && n == 2u) {
        cmd_scan();
    } else if (strcmp(sub, "adc") == 0) {
        cmd_adc(tok, n);
    } else if (strcmp(sub, "rail") == 0) {
        cmd_rail(tok, n);
    } else if (strcmp(sub, "port") == 0) {
        cmd_port(tok, n);
    } else if (strcmp(sub, "test") == 0) {
        cmd_test(tok, n);
    } else {
        console_hw_say("rsn9 status [kv] | scan | adc [avdd <mV>] | rail <V>|off | "
                       "port <1-9> on|off | test f7|f8|f9a|f9b|ports|all");
    }
    return true;
}

#else /* not the rsn9 console build */

void rsn9_console_init(const link_dev_t *dev) { (void)dev; }

bool rsn9_console_line(void *ctx, char **tok, unsigned n)
{
    (void)ctx;
    (void)tok;
    (void)n;
    return false;
}

void rsn9_console_pass(void) {}

#endif
