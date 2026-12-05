/**
 * @file test_rpbb_pins.c
 * @brief The rpbb GPIO map (firmware/rpbb/include/rpbb_pins.h).
 *
 * Under test: all 48 GPIO listed, none twice; every function name one
 * the RP2350 has on that GPIO (RP2350 data sheet Table 3, GPIO bank 0
 * functions F1 to F9, and ADC0 to ADC7 on GPIO40 to GPIO47 of the
 * RP2350B); the role of each entry matches its function; both legs of a
 * converter on one PWM slice, buck leg on channel A, boost leg on
 * channel B; converter 1 on slice 0, converter 2 on slice 1 channel A
 * and slice 5 channel B, apart from the tick and ADC slices, and no other
 * pin with a PWM function (GPIO10, slice 5 channel A, is the SIO input
 * TRIP_I2); the host I2C bus on I2C0 and I2C1 with each block's SDA and
 * SCL; SPI1 with all four signals for the ADS131M08; UART0 TX
 * on GPIO32 and RX on GPIO3 (F11, UART aux); CLKIN on CLOCK GPOUT2; the
 * ADC channel of each analog input, ADC2 (GPIO42) unused for TRIP_V2;
 * each PIO I2C bus with one SDA and one SCL inside one 32-pin PIO window;
 * the safe level of every output: every OE high (leg off), DCON, DISCH,
 * VBUS_EN and HB low; the three masks the safe start writes.
 *
 * The firmware build checks each function name against the pico-sdk's
 * io_bank0.h as well (rpbb_safe.c), so this table of rules and the SDK
 * cannot drift apart for a pin the board uses.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_hwseq.h"
#include "rpbb_pins.h"

/** @brief One table entry as the test reads it. */
typedef struct {
    const char     *name;  /**< board net */
    unsigned        gpio;  /**< GPIO number */
    const char     *fsel;  /**< function name as io_bank0.h spells it */
    rpbb_pin_role_t role;  /**< role on the board */
    unsigned        arg;   /**< role argument */
} pin_t;

/// @cond RPBB_INTERNAL
#define PIN_ROW_(name, gpio, fsel, role, arg) {#name, gpio, #fsel, role, arg},
/// @endcond

/** @brief The table under test. */
static const pin_t k_pins[] = { RPBB_PIN_TABLE(PIN_ROW_) };

/** @brief Entries in the table. */
#define N_PINS (sizeof k_pins / sizeof k_pins[0])

/** @brief The entry of board net @p name, or NULL. */
static const pin_t *pin(const char *name)
{
    for (size_t i = 0; i < N_PINS; ++i) {
        if (strcmp(k_pins[i].name, name) == 0) {
            return &k_pins[i];
        }
    }
    return NULL;
}

/** @brief PWM slice of @p gpio: 0 to 7 on GPIO0 to 31, 8 to 11 above. */
static unsigned pwm_slice(unsigned gpio)
{
    return gpio < 32u ? (gpio >> 1) & 7u : 8u + ((gpio >> 1) & 3u);
}

/** @brief CLOCK GPOUT number on @p gpio, or -1 where there is none. */
static int gpout(unsigned gpio)
{
    switch (gpio) {
    case 13: return 0;
    case 15: return 1;
    case 21: return 0;
    case 23: return 1;
    case 24: return 2;
    case 25: return 3;
    default: return -1;
    }
}

/**
 * @brief Whether the RP2350 has function @p fsel on @p gpio, by the rules
 *        of data sheet Table 3 for F1 to F9 and the RP2350B's ADC pins.
 * @param gpio GPIO 0 to 47
 * @param fsel the function as io_bank0.h spells it; NULL = ADC input
 * @return true when that GPIO carries it
 */
static bool rp2350_has(unsigned gpio, const char *fsel)
{
    static const char *const spi_sig[4] = {"RX", "SS_N", "SCLK", "TX"};
    static const char *const uart_sig[4] = {"TX", "RX", "CTS", "RTS"};
    char want[32];

    if (gpio >= RPBB_GPIO_COUNT) {
        return false;
    }
    if (strcmp(fsel, "NULL") == 0) {
        return gpio >= 40u;  /* ADC0 to ADC7 */
    }
    /* F1: SPI(gpio / 8 mod 2), signal gpio mod 4 */
    (void)snprintf(want, sizeof want, "SPI%u_%s", (gpio >> 3) & 1u,
                   spi_sig[gpio & 3u]);
    if (strcmp(fsel, want) == 0) {
        return true;
    }
    /* F2: UART((gpio + 4) / 8 mod 2), signal gpio mod 4 */
    (void)snprintf(want, sizeof want, "UART%u_%s", ((gpio + 4u) >> 3) & 1u,
                   uart_sig[gpio & 3u]);
    if (strcmp(fsel, want) == 0) {
        return true;
    }
    /* F3: I2C(gpio / 2 mod 2), SDA on even GPIO */
    (void)snprintf(want, sizeof want, "I2C%u_%s", (gpio >> 1) & 1u,
                   (gpio & 1u) ? "SCL" : "SDA");
    if (strcmp(fsel, want) == 0) {
        return true;
    }
    /* F4: PWM_A_<slice> on even GPIO, PWM_B_<slice> on odd */
    (void)snprintf(want, sizeof want, "PWM_%c_%u", (gpio & 1u) ? 'B' : 'A',
                   pwm_slice(gpio));
    if (strcmp(fsel, want) == 0) {
        return true;
    }
    /* F5: SIO; F6 to F8: PIO0 to PIO2 */
    static const char *const fmt[4] = {"SIO_%u", "PIO0_%u", "PIO1_%u",
                                       "PIO2_%u"};
    for (unsigned f = 0; f < 4u; ++f) {
        (void)snprintf(want, sizeof want, fmt[f], gpio);
        if (strcmp(fsel, want) == 0) {
            return true;
        }
    }
    /* F11: UART aux, TX on GPIO 4n + 2, RX on 4n + 3, same UART as F2 */
    if ((gpio & 2u) != 0u) {
        (void)snprintf(want, sizeof want, "UART%u_%s",
                       ((gpio + 4u) >> 3) & 1u, (gpio & 1u) ? "RX" : "TX");
        if (strcmp(fsel, want) == 0) {
            return true;
        }
    }
    /* F9: CLOCK GPOUT0 to GPOUT3 on six GPIO */
    if (gpout(gpio) >= 0) {
        (void)snprintf(want, sizeof want, "CLOCKS_GPOUT_%d", gpout(gpio));
        if (strcmp(fsel, want) == 0) {
            return true;
        }
    }
    return false;
}

/** @brief Whether @p s begins with @p prefix. */
static bool starts(const char *s, const char *prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

TEST_CASE(rules_match_known_rows_of_table_3)
{
    /* rows read from the data sheet, as the rules must give them */
    CHECK(rp2350_has(0, "SPI0_RX"));
    CHECK(rp2350_has(0, "UART0_TX"));
    CHECK(rp2350_has(0, "I2C0_SDA"));
    CHECK(rp2350_has(0, "PWM_A_0"));
    CHECK(rp2350_has(13, "SPI1_SS_N"));
    CHECK(rp2350_has(13, "UART0_RX"));
    CHECK(rp2350_has(13, "PWM_B_6"));
    CHECK(rp2350_has(13, "CLOCKS_GPOUT_0"));
    CHECK(rp2350_has(24, "UART1_TX"));
    CHECK(rp2350_has(24, "PWM_A_4"));
    CHECK(rp2350_has(24, "CLOCKS_GPOUT_2"));
    CHECK(rp2350_has(32, "UART0_TX"));
    CHECK(rp2350_has(32, "PWM_A_8"));
    CHECK(rp2350_has(40, "UART1_TX"));
    CHECK(rp2350_has(40, "PWM_A_8"));
    CHECK(rp2350_has(47, "SPI1_TX"));
    CHECK(rp2350_has(47, "UART0_RTS"));
    CHECK(rp2350_has(47, "I2C1_SCL"));
    CHECK(rp2350_has(47, "PWM_B_11"));
    CHECK(rp2350_has(47, "NULL"));
    CHECK(rp2350_has(47, "PIO2_47"));
    /* and refuse what is not there */
    CHECK(!rp2350_has(0, "SPI1_RX"));
    CHECK(!rp2350_has(12, "CLOCKS_GPOUT_0"));
    CHECK(!rp2350_has(16, "I2C1_SDA"));
    CHECK(!rp2350_has(17, "I2C0_SDA"));
    CHECK(!rp2350_has(39, "NULL"));
    CHECK(!rp2350_has(48, "SIO_48"));
    CHECK(!rp2350_has(33, "UART1_RX"));
    /* F11, UART aux (io_bank0.h FUNCSEL value 0x0b) */
    CHECK(rp2350_has(3, "UART0_RX"));
    CHECK(rp2350_has(2, "UART0_TX"));
    CHECK(rp2350_has(11, "UART1_RX"));
    CHECK(rp2350_has(42, "UART1_TX"));
    CHECK(rp2350_has(11, "PWM_B_5"));
    CHECK(!rp2350_has(3, "UART1_RX"));
    CHECK(!rp2350_has(4, "UART1_RX"));
}

TEST_CASE(every_gpio_listed_once)
{
    unsigned seen[RPBB_GPIO_COUNT] = {0};
    CHECK_EQ(N_PINS, RPBB_GPIO_COUNT);
    for (size_t i = 0; i < N_PINS; ++i) {
        CHECK(k_pins[i].gpio < RPBB_GPIO_COUNT);
        if (k_pins[i].gpio < RPBB_GPIO_COUNT) {
            seen[k_pins[i].gpio]++;
        }
    }
    for (unsigned g = 0; g < RPBB_GPIO_COUNT; ++g) {
        if (seen[g] != 1u) {
            T_FAIL("GPIO%u listed %u times", g, seen[g]);
        }
    }
}

TEST_CASE(every_function_exists_on_its_gpio)
{
    for (size_t i = 0; i < N_PINS; ++i) {
        if (!rp2350_has(k_pins[i].gpio, k_pins[i].fsel)) {
            T_FAIL("%s: GPIO%u has no %s", k_pins[i].name, k_pins[i].gpio,
                   k_pins[i].fsel);
        }
    }
}

TEST_CASE(every_role_matches_its_function)
{
    for (size_t i = 0; i < N_PINS; ++i) {
        const pin_t *p = &k_pins[i];
        bool ok = false;
        switch (p->role) {
        case RPBB_PIN_PWM:
            ok = starts(p->fsel, "PWM_");
            break;
        case RPBB_PIN_OUT:
            ok = starts(p->fsel, "SIO_") && p->arg <= 1u;
            break;
        case RPBB_PIN_IN:
        case RPBB_PIN_OD:
            ok = starts(p->fsel, "SIO_") && p->arg == 0u;
            break;
        case RPBB_PIN_PERIPH:
            ok = starts(p->fsel, "SPI") || starts(p->fsel, "I2C") ||
                 starts(p->fsel, "UART") || starts(p->fsel, "CLOCKS_GPOUT");
            break;
        case RPBB_PIN_PIO:
            ok = starts(p->fsel, "PIO");
            break;
        case RPBB_PIN_ADC:
            ok = strcmp(p->fsel, "NULL") == 0 && p->arg == p->gpio - 40u;
            break;
        }
        if (!ok) {
            T_FAIL("%s: role %d does not fit %s (arg %u)", p->name,
                   (int)p->role, p->fsel, p->arg);
        }
    }
}

TEST_CASE(pwm_legs_on_the_slices_the_modulator_expects)
{
    static const struct {
        const char *buck;
        const char *boost;
        unsigned    conv;
        unsigned    slice;
        unsigned    slice_b;
    } conv[2] = {
        {"PWM1A", "PWM1B", 1, RPBB_PWM_SLICE_CONV1, RPBB_PWM_SLICE_CONV1},
        {"PWM2A", "PWM2B", 2, RPBB_PWM_SLICE_CONV2, RPBB_PWM_SLICE_CONV2B},
    };
    unsigned pwm_pins = 0;
    for (size_t i = 0; i < N_PINS; ++i) {
        pwm_pins += k_pins[i].role == RPBB_PIN_PWM;
    }
    CHECK_EQ(pwm_pins, 4);
    /* converter 2 spans slice 1 (A) and slice 5 (B) */
    CHECK_EQ(RPBB_PWM_SLICE_CONV1, 0);
    CHECK_EQ(RPBB_PWM_SLICE_CONV2, 1);
    CHECK_EQ(RPBB_PWM_SLICE_CONV2B, 5);
    /* the leg slices, the tick slice and the ADC slice all differ */
    static const unsigned slices[5] = {
        RPBB_PWM_SLICE_CONV1, RPBB_PWM_SLICE_CONV2, RPBB_PWM_SLICE_CONV2B,
        RPBB_PWM_SLICE_TICK, RPBB_PWM_SLICE_ADC};
    for (unsigned i = 0; i < 5u; ++i) {
        for (unsigned j = i + 1u; j < 5u; ++j) {
            CHECK(slices[i] != slices[j]);
        }
    }
    /* no pin outside the four legs carries a PWM function, so the
     * unused channels (slice 1 channel B on GPIO3 and GPIO19, slice 5
     * channel A on GPIO10 and GPIO26,
     * the tick and ADC slices) drive nothing */
    for (size_t i = 0; i < N_PINS; ++i) {
        if (starts(k_pins[i].fsel, "PWM_")) {
            CHECK_EQ(k_pins[i].role, RPBB_PIN_PWM);
        }
    }
    const pin_t *g10 = pin("TRIP_I2");
    CHECK(g10 != NULL && g10->gpio == 10u && g10->role == RPBB_PIN_IN);
    for (unsigned k = 0; k < 2u; ++k) {
        const pin_t *a = pin(conv[k].buck);
        const pin_t *b = pin(conv[k].boost);
        CHECK(a != NULL && b != NULL);
        if (a == NULL || b == NULL) {
            continue;
        }
        CHECK_EQ(a->role, RPBB_PIN_PWM);
        CHECK_EQ(b->role, RPBB_PIN_PWM);
        CHECK_EQ(a->arg, conv[k].conv);
        CHECK_EQ(b->arg, conv[k].conv);
        /* buck leg = channel A (even GPIO), boost leg = channel B */
        CHECK_EQ(a->gpio & 1u, 0);
        CHECK_EQ(b->gpio & 1u, 1);
        CHECK_EQ(pwm_slice(a->gpio), conv[k].slice);
        CHECK_EQ(pwm_slice(b->gpio), conv[k].slice_b);
        char want[16];
        (void)snprintf(want, sizeof want, "PWM_A_%u", conv[k].slice);
        CHECK_STR_EQ(a->fsel, want);
        (void)snprintf(want, sizeof want, "PWM_B_%u", conv[k].slice_b);
        CHECK_STR_EQ(b->fsel, want);
    }
}

TEST_CASE(host_bus_on_both_i2c_blocks)
{
    static const struct {
        const char *name;
        const char *fsel;
    } want[] = {
        {"SDA0", "I2C0_SDA"}, {"SCL0", "I2C0_SCL"},
        {"SDA1", "I2C1_SDA"}, {"SCL1", "I2C1_SCL"},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; ++i) {
        const pin_t *p = pin(want[i].name);
        CHECK(p != NULL);
        if (p != NULL) {
            CHECK_STR_EQ(p->fsel, want[i].fsel);
            CHECK_EQ(p->role, RPBB_PIN_PERIPH);
        }
    }
}

TEST_CASE(spi1_uart0_and_gpout2)
{
    static const struct {
        const char *name;
        const char *fsel;
    } want[] = {
        {"ADC_DOUT", "SPI1_RX"},  {"ADC_CS_N", "SPI1_SS_N"},
        {"ADC_SCLK", "SPI1_SCLK"}, {"ADC_DIN", "SPI1_TX"},
        {"UART_TX", "UART0_TX"},  {"UART_RX", "UART0_RX"},
        {"ADC_CLK", "CLOCKS_GPOUT_2"},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; ++i) {
        const pin_t *p = pin(want[i].name);
        CHECK(p != NULL);
        if (p != NULL) {
            CHECK_STR_EQ(p->fsel, want[i].fsel);
        }
    }
}

TEST_CASE(adc_channels_of_the_analog_inputs)
{
    /* ADC2 (GPIO42) is the digital input TRIP_V2 */
    static const char *const order[8] = {"VIN_SENSE", "VOUT1_SENSE", NULL,
                                         "ISNS1", "ISNS2", "VOUT2_SENSE",
                                         "NTC1", "NTC2"};
    unsigned adc = 0;
    for (size_t i = 0; i < N_PINS; ++i) {
        adc += k_pins[i].role == RPBB_PIN_ADC;
    }
    CHECK_EQ(adc, 7);
    /* the slot table's channels are these pins' ADC channels */
    static const struct {
        const char *name;
        unsigned    ain;
    } ain[] = {
        {"VIN_SENSE", RPBB_AIN_VIN}, {"VOUT1_SENSE", RPBB_AIN_VOUT1},
        {"VOUT2_SENSE", RPBB_AIN_VOUT2}, {"ISNS1", RPBB_AIN_ISNS1},
        {"ISNS2", RPBB_AIN_ISNS2}, {"NTC1", RPBB_AIN_NTC1},
        {"NTC2", RPBB_AIN_NTC2},
    };
    for (size_t i = 0; i < sizeof ain / sizeof ain[0]; ++i) {
        const pin_t *p = pin(ain[i].name);
        CHECK(p != NULL && p->arg == ain[i].ain);
    }
    const pin_t *tv2 = pin("TRIP_V2");
    CHECK(tv2 != NULL && tv2->gpio == 42u && tv2->role == RPBB_PIN_IN);
    for (unsigned ch = 0; ch < 8u; ++ch) {
        if (order[ch] == NULL) {
            continue;
        }
        const pin_t *p = pin(order[ch]);
        CHECK(p != NULL);
        if (p != NULL) {
            CHECK_EQ(p->role, RPBB_PIN_ADC);
            CHECK_EQ(p->arg, ch);
            CHECK_EQ(p->gpio, 40u + ch);
        }
    }
}

TEST_CASE(pio_buses_have_sda_and_scl_in_one_window)
{
    for (unsigned bus = 0; bus < 2u; ++bus) {
        unsigned n = 0;
        unsigned lo = RPBB_GPIO_COUNT;
        unsigned hi = 0;
        char block = 0;
        for (size_t i = 0; i < N_PINS; ++i) {
            const pin_t *p = &k_pins[i];
            if (p->role != RPBB_PIN_PIO || p->arg != bus) {
                continue;
            }
            ++n;
            lo = p->gpio < lo ? p->gpio : lo;
            hi = p->gpio > hi ? p->gpio : hi;
            if (block == 0) {
                block = p->fsel[3];
            }
            CHECK_EQ(p->fsel[3], block);  /* one PIO block a bus */
        }
        CHECK_EQ(n, 2);
        /* a PIO block sees GPIO0 to 31 or GPIO16 to 47 */
        CHECK(hi <= 31u || lo >= 16u);
    }
    static const struct {
        const char *name;
        unsigned    bus;
    } want[] = {
        {"DSDA", RPBB_PIO_BUS_DAC}, {"DSCL", RPBB_PIO_BUS_DAC},
        {"PD_SDA", RPBB_PIO_BUS_PD}, {"PD_SCL", RPBB_PIO_BUS_PD},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; ++i) {
        const pin_t *p = pin(want[i].name);
        CHECK(p != NULL);
        if (p != NULL) {
            CHECK_EQ(p->role, RPBB_PIN_PIO);
            CHECK_EQ(p->arg, want[i].bus);
        }
    }
}

TEST_CASE(safe_level_of_every_output)
{
    static const struct {
        const char *name;
        unsigned    level;
    } want[] = {
        {"OE1A", 1},  {"OE1B", 1},   {"OE2A", 1},   {"OE2B", 1},
        {"DCON1", 0}, {"DCON2", 0},  {"DISCH1", 0}, {"DISCH2", 0},
        {"VBUS_EN", 0}, {"HB", 0},   {"LED", 0},
    };
    unsigned outs = 0;
    for (size_t i = 0; i < N_PINS; ++i) {
        outs += k_pins[i].role == RPBB_PIN_OUT;
    }
    /* every output is in the list above: a new one needs its level here */
    CHECK_EQ(outs, sizeof want / sizeof want[0]);
    for (size_t i = 0; i < sizeof want / sizeof want[0]; ++i) {
        const pin_t *p = pin(want[i].name);
        CHECK(p != NULL);
        if (p != NULL) {
            CHECK_EQ(p->role, RPBB_PIN_OUT);
            CHECK_EQ(p->arg, want[i].level);
        }
    }
    /* the interrupt lines start released */
    const pin_t *n1 = pin("NINT1");
    const pin_t *n2 = pin("NINT2");
    CHECK(n1 != NULL && n1->role == RPBB_PIN_OD);
    CHECK(n2 != NULL && n2->role == RPBB_PIN_OD);
}

TEST_CASE(host_addresses_on_their_blocks)
{
    /* converter 1 at 75h on I2C0, converter 2 at 74h on I2C1: the block
     * of an SDA pin is (SDA / 2) mod 2, which rpbb_host.c relies on */
    CHECK_EQ(RPBB_ADDR_CONV1, 0x75);
    CHECK_EQ(RPBB_ADDR_CONV2, 0x74);
    CHECK_EQ((RPBB_GPIO_SDA0 >> 1) & 1, 0);
    CHECK_EQ((RPBB_GPIO_SDA1 >> 1) & 1, 1);
    CHECK_EQ(RPBB_GPIO_SCL0, RPBB_GPIO_SDA0 + 1);
    CHECK_EQ(RPBB_GPIO_SCL1, RPBB_GPIO_SDA1 + 1);
}

TEST_CASE(enum_matches_the_board_nets)
{
    CHECK_EQ(RPBB_GPIO_OE1A, 4);
    CHECK_EQ(RPBB_GPIO_HB, 27);
    CHECK_EQ(RPBB_GPIO_DCON1, 28);
    CHECK_EQ(RPBB_GPIO_DCON2, 33);
    CHECK_EQ(RPBB_GPIO_VBUS_EN, 31);
    CHECK_EQ(RPBB_GPIO_UART_TX, 32);
    CHECK_EQ(RPBB_GPIO_UART_RX, 3);
    CHECK_EQ(RPBB_GPIO_PWM2A, 2);
    CHECK_EQ(RPBB_GPIO_PWM2B, 11);
    CHECK_EQ(RPBB_GPIO_TRIP_V2, 42);
    CHECK_EQ(RPBB_GPIO_VOUT2_SENSE, 45);
    CHECK_EQ(RPBB_GPIO_NTC1, 46);
    CHECK_EQ(RPBB_GPIO_NTC2, 47);
    CHECK_EQ(RPBB_GPIO_SDA0, 16);
    CHECK_EQ(RPBB_GPIO_SDA1, 18);
}

TEST_CASE(safe_start_masks)
{
    const uint64_t hi = RPBB_SAFE_OUT_HIGH;
    const uint64_t lo = RPBB_SAFE_OUT_LOW;
    const uint64_t in = RPBB_SAFE_INPUTS;
    const uint64_t oe = (UINT64_C(1) << RPBB_GPIO_OE1A) |
                        (UINT64_C(1) << RPBB_GPIO_OE1B) |
                        (UINT64_C(1) << RPBB_GPIO_OE2A) |
                        (UINT64_C(1) << RPBB_GPIO_OE2B);
    /* high: the four OE lines and nothing else */
    CHECK(hi == oe);
    /* low: the PWM lines, both disconnects, both discharges, VBUS_EN,
     * HB and the LED */
    static const unsigned low[] = {
        RPBB_GPIO_PWM1A, RPBB_GPIO_PWM1B, RPBB_GPIO_PWM2A, RPBB_GPIO_PWM2B,
        RPBB_GPIO_DCON1, RPBB_GPIO_DCON2, RPBB_GPIO_DISCH1, RPBB_GPIO_DISCH2,
        RPBB_GPIO_VBUS_EN, RPBB_GPIO_HB, RPBB_GPIO_LED,
    };
    uint64_t want_lo = 0;
    for (size_t i = 0; i < sizeof low / sizeof low[0]; ++i) {
        want_lo |= UINT64_C(1) << low[i];
    }
    CHECK(lo == want_lo);
    static const unsigned ins[] = {
        RPBB_GPIO_TRIP_I1, RPBB_GPIO_TRIP_V1, RPBB_GPIO_TRIP_I2,
        RPBB_GPIO_TRIP_V2, RPBB_GPIO_NINT1, RPBB_GPIO_NINT2, RPBB_GPIO_EN1,
        RPBB_GPIO_EN2, RPBB_GPIO_ADC_DRDY_N, RPBB_GPIO_CLAMP1,
        RPBB_GPIO_CLAMP2,
    };
    uint64_t want_in = 0;
    for (size_t i = 0; i < sizeof ins / sizeof ins[0]; ++i) {
        want_in |= UINT64_C(1) << ins[i];
    }
    CHECK(in == want_in);
    /* no GPIO in two sets, none above GPIO47 */
    CHECK((hi & lo) == 0u);
    CHECK((hi & in) == 0u);
    CHECK((lo & in) == 0u);
    CHECK(((hi | lo | in) >> RPBB_GPIO_COUNT) == 0u);
}

int main(void)
{
    RUN(rules_match_known_rows_of_table_3);
    RUN(every_gpio_listed_once);
    RUN(every_function_exists_on_its_gpio);
    RUN(every_role_matches_its_function);
    RUN(pwm_legs_on_the_slices_the_modulator_expects);
    RUN(host_bus_on_both_i2c_blocks);
    RUN(spi1_uart0_and_gpout2);
    RUN(adc_channels_of_the_analog_inputs);
    RUN(pio_buses_have_sda_and_scl_in_one_window);
    RUN(safe_level_of_every_output);
    RUN(host_addresses_on_their_blocks);
    RUN(enum_matches_the_board_nets);
    RUN(safe_start_masks);
    return test_summary("rpbb_pins");
}
