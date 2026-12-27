/**
 * @file
 * @brief The data side of protocols/bleuart (bleuart_adv.c): the advertising
 *         data parser, the scan list and the address text.
 *
 * Under test: the owner's report of the BWT901CL (0x18F0, HC-06); a 128-bit
 * UUID list; a length 0; a length past the end; 31 bytes exactly; a name of
 * 24 bytes and more; non-printable bytes; the complete name over the
 * shortened one; 9 matching devices (8 kept, strongest first); the hidden
 * count, once per address, past the remembered addresses too; the address
 * text both ways; the UUID constants against their text forms; the
 * advertised UUIDs a report keeps (4 of 16 bits, 2 of 128, the rest
 * counted over) and those before a cut; a match function's choice kept
 * at its best score, a device listed once a report matches, no function
 * and an empty choice listing nothing; a machine's scan by its function.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ble_capture.h"
#include "bleuart.h"

/* Parse a UUID's text form, 8-4-4-4-12 hex digits, into its 16 bytes least
 * significant first. */
static void uuid_bytes(const char *text, uint8_t out[16])
{
    unsigned n = 0;
    uint8_t be[16] = { 0 };
    for (const char *p = text; *p != '\0' && n < 32u; ++p) {
        int v = -1;
        if (*p >= '0' && *p <= '9') {
            v = *p - '0';
        } else if (*p >= 'a' && *p <= 'f') {
            v = *p - 'a' + 10;
        }
        if (v >= 0) {
            be[n / 2u] = (uint8_t)(be[n / 2u] << 4 | (unsigned)v);
            ++n;
        }
    }
    for (unsigned i = 0; i < 16u; ++i) {
        out[i] = be[15u - i];
    }
}

/* An address whose bytes are all @p v, public. */
static bleu_addr_t addr_of(uint8_t v)
{
    bleu_addr_t a = { { v, v, v, v, v, v }, BLEU_ADDR_PUBLIC };
    return a;
}

/* The 0x18F0 list alone. */
static const uint8_t k_18f0[] = { 0x03, 0x03, 0xF0, 0x18 };

TEST_CASE(the_uuids_are_the_isscs_text_forms_least_significant_byte_first)
{
    static const struct {
        const char *text;
        const uint8_t *bytes;
    } k[] = {
        { "49535343-fe7d-4ae5-8fa9-9fafd205e455", bleu_uuid_svc },
        { "49535343-1e4d-4bd9-ba61-23c647249616", bleu_uuid_tx },
        { "49535343-8841-43f4-a8d4-ecbe34729bb3", bleu_uuid_rx },
        { "49535343-aca3-481c-91ec-d85e28a60318", bleu_uuid_air },
        { "49535343-6daa-4d02-abf6-19569aca69fe", bleu_uuid_param },
    };
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i) {
        uint8_t want[16];
        uuid_bytes(k[i].text, want);
        CHECK(memcmp(k[i].bytes, want, 16) == 0);
    }
}

TEST_CASE(the_owners_report_is_listed_with_its_name)
{
    bleu_adv_t adv;
    CHECK(bleu_adv_parse(k_cap_adv, sizeof k_cap_adv, &adv));
    CHECK(adv.has_18f0);
    CHECK(!adv.has_issc);
    CHECK(!adv.cut);
    CHECK_EQ(adv.flags, 0x1A);
    CHECK_EQ(adv.name_kind, 0x09);
    CHECK_STR_EQ(adv.name, "HC-06");

    bleu_list_t l;
    bleu_list_clear(&l);
    bleu_list_report(&l, &k_cap_addr, -50, k_cap_adv, sizeof k_cap_adv);
    CHECK_EQ(l.found_n, 1);
    CHECK_EQ(l.hidden, 0);
    CHECK_EQ(l.reports, 1);
    CHECK(bleu_addr_eq(&l.found[0].addr, &k_cap_addr));
    CHECK_EQ(l.found[0].rssi, -50);
    CHECK_STR_EQ(l.found[0].name, "HC-06");
    CHECK_EQ(l.found[0].flags, BLEU_DEV_18F0 | BLEU_DEV_NAME_FULL);
}

TEST_CASE(a_128_bit_list_with_the_issc_service_matches)
{
    uint8_t ad[2 + 32];
    ad[0] = 33;
    ad[1] = 0x07;
    memset(&ad[2], 0xA5, 16);
    memcpy(&ad[18], bleu_uuid_svc, 16);
    bleu_adv_t adv;
    CHECK(bleu_adv_parse(ad, sizeof ad, &adv));
    CHECK(adv.has_issc);
    CHECK(!adv.has_18f0);

    /* The incomplete list's type matches as well. */
    ad[1] = 0x06;
    CHECK(bleu_adv_parse(ad, sizeof ad, &adv));

    /* Another UUID, or ours cut to 15 bytes, does not. */
    ad[33] ^= 0x01u;
    CHECK(!bleu_adv_parse(ad, sizeof ad, &adv));
    uint8_t cut[2 + 15];
    cut[0] = 16;
    cut[1] = 0x07;
    memcpy(&cut[2], bleu_uuid_svc, 15);
    CHECK(!bleu_adv_parse(cut, sizeof cut, &adv));

    /* The service UUID in a structure of another type is no list. */
    uint8_t other[2 + 16];
    other[0] = 17;
    other[1] = 0x21;
    memcpy(&other[2], bleu_uuid_svc, 16);
    CHECK(!bleu_adv_parse(other, sizeof other, &adv));

    /* A device listed by it carries the ISSC flag. */
    bleu_list_t l;
    bleu_list_clear(&l);
    const bleu_addr_t a = addr_of(1);
    ad[1] = 0x07;
    ad[33] ^= 0x01u;
    bleu_list_report(&l, &a, -60, ad, sizeof ad);
    CHECK_EQ(l.found_n, 1);
    CHECK_EQ(l.found[0].flags, BLEU_DEV_ISSC);
    CHECK_STR_EQ(l.found[0].name, "");
}

TEST_CASE(a_16_bit_list_is_read_in_pairs)
{
    bleu_adv_t adv;
    /* 0x18F0 second in a complete list, an odd byte after it. */
    const uint8_t two[] = { 0x06, 0x03, 0x0D, 0x18, 0xF0, 0x18, 0xAA };
    CHECK(bleu_adv_parse(two, sizeof two, &adv));
    /* The incomplete list's type. */
    const uint8_t inc[] = { 0x03, 0x02, 0xF0, 0x18 };
    CHECK(bleu_adv_parse(inc, sizeof inc, &adv));
    /* Half a UUID is none, and the bytes the other way round are 0xF018. */
    const uint8_t half[] = { 0x02, 0x03, 0xF0 };
    CHECK(!bleu_adv_parse(half, sizeof half, &adv));
    const uint8_t swapped[] = { 0x03, 0x03, 0x18, 0xF0 };
    CHECK(!bleu_adv_parse(swapped, sizeof swapped, &adv));
    /* 0x18F0 in a structure of another type is no list. */
    const uint8_t data16[] = { 0x03, 0x16, 0xF0, 0x18 };
    CHECK(!bleu_adv_parse(data16, sizeof data16, &adv));
}

TEST_CASE(a_length_0_ends_the_data)
{
    const uint8_t ad[] = { 0x02, 0x01, 0x06, 0x00, 0x03, 0x03, 0xF0, 0x18 };
    bleu_adv_t adv;
    CHECK(!bleu_adv_parse(ad, sizeof ad, &adv));
    CHECK_EQ(adv.flags, 0x06);
    CHECK(!adv.cut);
    /* Padding of zeros after the structures changes nothing. */
    uint8_t pad[31] = { 0 };
    memcpy(pad, k_cap_adv, sizeof k_cap_adv);
    CHECK(bleu_adv_parse(pad, sizeof pad, &adv));
    CHECK_STR_EQ(adv.name, "HC-06");
    CHECK(!adv.cut);
}

TEST_CASE(a_length_past_the_end_drops_the_rest)
{
    const uint8_t ad[] = { 0x03, 0x03, 0xF0, 0x18, 0x04, 0x09, 'A', 'B' };
    bleu_adv_t adv;
    CHECK(bleu_adv_parse(ad, sizeof ad, &adv));
    CHECK(adv.cut);
    CHECK_STR_EQ(adv.name, "");
    CHECK_EQ(adv.name_kind, 0);
    /* One byte short of the claimed length is cut as well; the exact
     * length is not. */
    const uint8_t one[] = { 0x03, 0x09, 'A', 'B' };
    CHECK(!bleu_adv_parse(one, 3, &adv));
    CHECK(adv.cut);
    CHECK(!bleu_adv_parse(one, sizeof one, &adv));
    CHECK(!adv.cut);
    CHECK_STR_EQ(adv.name, "AB");
    /* A length byte as the last byte has no type byte. */
    const uint8_t lone[] = { 0x03, 0x03, 0xF0, 0x18, 0x01 };
    CHECK(bleu_adv_parse(lone, sizeof lone, &adv));
    CHECK(adv.cut);
    /* A flags structure without its byte gives no flags. */
    const uint8_t noflag[] = { 0x01, 0x01 };
    CHECK(!bleu_adv_parse(noflag, sizeof noflag, &adv));
    CHECK_EQ(adv.flags, 0);
    CHECK(!adv.cut);
}

TEST_CASE(thirty_one_bytes_exactly_are_read_to_the_last)
{
    /* Flags 3, 0x18F0 4, a name of 22 bytes 24: 31 bytes. */
    uint8_t ad[31];
    memcpy(ad, (const uint8_t[]){ 0x02, 0x01, 0x06 }, 3);
    memcpy(&ad[3], k_18f0, 4);
    ad[7] = 23;
    ad[8] = 0x09;
    memcpy(&ad[9], "ABCDEFGHIJKLMNOPQRSTUV", 22);
    bleu_adv_t adv;
    CHECK(bleu_adv_parse(ad, sizeof ad, &adv));
    CHECK(!adv.cut);
    CHECK_STR_EQ(adv.name, "ABCDEFGHIJKLMNOPQRSTUV");
    /* One byte more claimed runs past the 31. */
    ad[7] = 24;
    CHECK(bleu_adv_parse(ad, sizeof ad, &adv));
    CHECK(adv.cut);
    CHECK_STR_EQ(adv.name, "");
}

TEST_CASE(a_name_of_24_bytes_or_more_is_cut_to_23)
{
    static const char name[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    for (size_t n = 22; n <= 26; ++n) {
        uint8_t ad[2 + 26];
        ad[0] = (uint8_t)(n + 1u);
        ad[1] = 0x09;
        memcpy(&ad[2], name, n);
        bleu_adv_t adv;
        (void)bleu_adv_parse(ad, n + 2u, &adv);
        const size_t want = n < 23u ? n : 23u;
        CHECK_EQ(strlen(adv.name), want);
        CHECK(memcmp(adv.name, name, want) == 0);
    }
}

TEST_CASE(non_printable_bytes_show_as_question_marks)
{
    const uint8_t ad[] = { 0x08, 0x09, 0x1F, 0x7F, 0x80, 'A', ' ', '~', 0x01 };
    bleu_adv_t adv;
    (void)bleu_adv_parse(ad, sizeof ad, &adv);
    CHECK_STR_EQ(adv.name, "???A ~?");
    /* The shortened name's type is read the same way. */
    const uint8_t sh[] = { 0x03, 0x08, 0xFF, 'x' };
    (void)bleu_adv_parse(sh, sizeof sh, &adv);
    CHECK_STR_EQ(adv.name, "?x");
    CHECK_EQ(adv.name_kind, 0x08);
}

TEST_CASE(the_stations_report_lists_hc06_with_its_nul_padding_dropped)
{
    bleu_adv_t adv;
    CHECK(bleu_adv_parse(k_station_adv, sizeof k_station_adv, &adv));
    CHECK(adv.has_18f0);
    CHECK(!adv.has_issc);
    CHECK(!adv.cut);
    CHECK_EQ(adv.flags, 0x0A);
    CHECK_EQ(adv.name_kind, 0x09);
    CHECK_STR_EQ(adv.name, "HC-06");

    bleu_list_t l;
    bleu_list_clear(&l);
    bleu_list_report(&l, &k_cap_addr, STATION_RSSI, k_station_adv,
                     sizeof k_station_adv);
    CHECK_EQ(l.found_n, 1);
    CHECK_EQ(l.hidden, 0);
    CHECK_EQ(l.found[0].rssi, -82);
    CHECK_STR_EQ(l.found[0].name, "HC-06");
    CHECK_EQ(l.found[0].flags, BLEU_DEV_18F0 | BLEU_DEV_NAME_FULL);
}

TEST_CASE(a_name_ends_at_its_first_nul)
{
    const uint8_t mid[] = { 0x05, 0x09, 'A', 0x00, 'B', 'C' };
    bleu_adv_t adv;
    (void)bleu_adv_parse(mid, sizeof mid, &adv);
    CHECK_STR_EQ(adv.name, "A");
    CHECK_EQ(adv.name_kind, 0x09);
    /* A name of NULs only is empty and still the complete name. */
    const uint8_t nul[] = { 0x03, 0x09, 0x00, 0x00 };
    (void)bleu_adv_parse(nul, sizeof nul, &adv);
    CHECK_STR_EQ(adv.name, "");
    CHECK_EQ(adv.name_kind, 0x09);
    /* The NUL past the 23rd byte is not reached: the cut comes first. */
    uint8_t longer[2 + 25];
    longer[0] = 26;
    longer[1] = 0x09;
    memset(&longer[2], 'N', 24);
    longer[26] = 0x00;
    (void)bleu_adv_parse(longer, sizeof longer, &adv);
    CHECK_EQ(strlen(adv.name), 23);
    /* A complete name shorter than the shortened one before it ends where
     * it ends. */
    const uint8_t two[] = { 0x06, 0x08, 'L', 'O', 'N', 'G', '!', 0x04, 0x09,
                            'A', 'B', 0x00 };
    (void)bleu_adv_parse(two, sizeof two, &adv);
    CHECK_STR_EQ(adv.name, "AB");
}

TEST_CASE(the_complete_name_wins_over_the_shortened_one_in_either_order)
{
    const uint8_t first[] = { 0x03, 0x08, 'H', 'C', 0x06, 0x09, 'H', 'C', '-',
                              '0', '6' };
    const uint8_t last[] = { 0x06, 0x09, 'H', 'C', '-', '0', '6', 0x03, 0x08,
                             'H', 'C' };
    bleu_adv_t adv;
    (void)bleu_adv_parse(first, sizeof first, &adv);
    CHECK_STR_EQ(adv.name, "HC-06");
    CHECK_EQ(adv.name_kind, 0x09);
    (void)bleu_adv_parse(last, sizeof last, &adv);
    CHECK_STR_EQ(adv.name, "HC-06");
    CHECK_EQ(adv.name_kind, 0x09);

    /* In the list: a scan response's shortened name does not replace a
     * complete one; a complete one replaces a shortened one. */
    bleu_list_t l;
    bleu_list_clear(&l);
    const uint8_t adv_short[] = { 0x03, 0x03, 0xF0, 0x18, 0x03, 0x08, 'H',
                                  'C' };
    const uint8_t rsp_full[] = { 0x06, 0x09, 'H', 'C', '-', '0', '6' };
    const uint8_t rsp_short[] = { 0x02, 0x08, 'Z' };
    const bleu_addr_t a = addr_of(3);
    bleu_list_report(&l, &a, -60, adv_short, sizeof adv_short);
    CHECK_STR_EQ(l.found[0].name, "HC");
    CHECK_EQ(l.found[0].flags, BLEU_DEV_18F0);
    bleu_list_report(&l, &a, -61, rsp_full, sizeof rsp_full);
    CHECK_STR_EQ(l.found[0].name, "HC-06");
    CHECK_EQ(l.found[0].flags, BLEU_DEV_18F0 | BLEU_DEV_NAME_FULL);
    bleu_list_report(&l, &a, -62, rsp_short, sizeof rsp_short);
    CHECK_STR_EQ(l.found[0].name, "HC-06");
    /* A report without a name keeps it. */
    bleu_list_report(&l, &a, -63, k_18f0, sizeof k_18f0);
    CHECK_STR_EQ(l.found[0].name, "HC-06");
    CHECK_EQ(l.found[0].rssi, -63);
    CHECK_EQ(l.found_n, 1);
    CHECK_EQ(l.hidden, 0);
    CHECK_EQ(l.reports, 4);
}

TEST_CASE(nine_matching_devices_keep_the_eight_strongest_first)
{
    static const int8_t rssi[9] = { -90, -50, -70, -60, -80, -40, -85, -55,
                                    -65 };
    static const int8_t want[8] = { -40, -50, -55, -60, -65, -70, -80, -85 };
    /* In this order the ninth is stronger than the weakest row, which is
     * given up for it; reversed, the ninth is the weakest and not taken. */
    for (int rev = 0; rev < 2; ++rev) {
        bleu_list_t l;
        bleu_list_clear(&l);
        for (unsigned i = 0; i < 9u; ++i) {
            const unsigned k = rev ? 8u - i : i;
            const bleu_addr_t a = addr_of((uint8_t)(k + 1u));
            bleu_list_report(&l, &a, rssi[k], k_18f0, sizeof k_18f0);
        }
        CHECK_EQ(l.found_n, BLEU_FOUND_MAX);
        CHECK_EQ(l.hidden, 0);
        for (unsigned i = 0; i < 8u; ++i) {
            CHECK_EQ(l.found[i].rssi, want[i]);
        }
        /* The given-up device's next report, a scan response without the
         * UUID, neither lists it nor counts it hidden. */
        const bleu_addr_t weak = addr_of(1);
        const uint8_t rsp[] = { 0x02, 0x09, 'W' };
        bleu_list_report(&l, &weak, -30, rsp, sizeof rsp);
        bleu_list_report(&l, &weak, -30, k_18f0, sizeof k_18f0);
        CHECK_EQ(l.hidden, 0);
        CHECK_EQ(l.found[0].rssi, -40);
    }
}

TEST_CASE(an_equal_rssi_keeps_the_older_row_first_and_a_full_list_its_rows)
{
    bleu_list_t l;
    bleu_list_clear(&l);
    for (unsigned i = 0; i < BLEU_FOUND_MAX; ++i) {
        const bleu_addr_t a = addr_of((uint8_t)(i + 1u));
        bleu_list_report(&l, &a, -60, k_18f0, sizeof k_18f0);
    }
    /* A ninth at the same RSSI as the weakest is not taken. */
    const bleu_addr_t ninth = addr_of(9);
    bleu_list_report(&l, &ninth, -60, k_18f0, sizeof k_18f0);
    for (unsigned i = 0; i < BLEU_FOUND_MAX; ++i) {
        CHECK_EQ(l.found[i].addr.val[0], i + 1u);
    }
    /* A row that grows stronger moves up past the equal ones; one that
     * grows weaker moves down. */
    const bleu_addr_t five = addr_of(5);
    bleu_list_report(&l, &five, -59, k_18f0, sizeof k_18f0);
    CHECK_EQ(l.found[0].addr.val[0], 5);
    CHECK_EQ(l.found[1].addr.val[0], 1);
    bleu_list_report(&l, &five, -61, k_18f0, sizeof k_18f0);
    CHECK_EQ(l.found[7].addr.val[0], 5);
    CHECK_EQ(l.found[6].addr.val[0], 8);
}

TEST_CASE(an_unknown_rssi_sorts_last_and_keeps_a_known_one)
{
    bleu_list_t l;
    bleu_list_clear(&l);
    const bleu_addr_t a = addr_of(1), c = addr_of(2);
    bleu_list_report(&l, &a, 127, k_18f0, sizeof k_18f0);
    bleu_list_report(&l, &c, -100, k_18f0, sizeof k_18f0);
    CHECK_EQ(l.found[0].addr.val[0], 2);
    CHECK_EQ(l.found[1].rssi, 127);
    bleu_list_report(&l, &c, 127, k_18f0, sizeof k_18f0);
    CHECK_EQ(l.found[0].rssi, -100);
}

TEST_CASE(other_devices_are_counted_hidden_once)
{
    bleu_list_t l;
    bleu_list_clear(&l);
    const uint8_t plain[] = { 0x02, 0x01, 0x06 };
    const uint8_t name[] = { 0x04, 0x09, 'T', 'V', '!' };
    const bleu_addr_t o1 = addr_of(0x11), o2 = addr_of(0x12);
    /* An advertisement and its scan response: one device. */
    bleu_list_report(&l, &o1, -70, plain, sizeof plain);
    bleu_list_report(&l, &o1, -70, name, sizeof name);
    bleu_list_report(&l, &o2, -70, plain, sizeof plain);
    CHECK_EQ(l.hidden, 2);
    CHECK_EQ(l.found_n, 0);
    /* The same bytes from a random address are another device. */
    bleu_addr_t r = o1;
    r.type = BLEU_ADDR_RANDOM;
    bleu_list_report(&l, &r, -70, plain, sizeof plain);
    CHECK_EQ(l.hidden, 3);
    /* A hidden device that shows the UUID later is listed, not hidden. */
    bleu_list_report(&l, &o2, -65, k_18f0, sizeof k_18f0);
    CHECK_EQ(l.hidden, 2);
    CHECK_EQ(l.found_n, 1);
    CHECK(bleu_addr_eq(&l.found[0].addr, &o2));
    /* A listed device's scan response without the UUID adds its name. */
    bleu_list_report(&l, &o2, -66, name, sizeof name);
    CHECK_EQ(l.hidden, 2);
    CHECK_STR_EQ(l.found[0].name, "TV!");
    CHECK_EQ(l.reports, 6);
}

TEST_CASE(past_the_remembered_addresses_every_other_report_counts)
{
    bleu_list_t l;
    bleu_list_clear(&l);
    const uint8_t plain[] = { 0x02, 0x01, 0x06 };
    for (unsigned i = 0; i < BLEU_SEEN_MAX + 2u; ++i) {
        bleu_addr_t a = addr_of(0);
        a.val[0] = (uint8_t)i;
        a.val[1] = 0x40;
        bleu_list_report(&l, &a, -70, plain, sizeof plain);
    }
    CHECK_EQ(l.hidden, BLEU_SEEN_MAX + 2u);
    /* A remembered one counts once, one past the table every time. */
    bleu_addr_t kept = addr_of(0), lost = addr_of(0);
    kept.val[1] = 0x40;
    lost.val[0] = (uint8_t)(BLEU_SEEN_MAX + 1u);
    lost.val[1] = 0x40;
    bleu_list_report(&l, &kept, -70, plain, sizeof plain);
    CHECK_EQ(l.hidden, BLEU_SEEN_MAX + 2u);
    bleu_list_report(&l, &lost, -70, plain, sizeof plain);
    CHECK_EQ(l.hidden, BLEU_SEEN_MAX + 3u);
    /* A matching device still lists. */
    const bleu_addr_t m = addr_of(0x77);
    bleu_list_report(&l, &m, -50, k_18f0, sizeof k_18f0);
    CHECK_EQ(l.found_n, 1);
}

TEST_CASE(the_address_text_goes_both_ways)
{
    char out[BLEU_ADDR_TEXT_MAX];
    CHECK_EQ(bleu_addr_format(&k_cap_addr, false, out, sizeof out), 17);
    CHECK_STR_EQ(out, CAP_ADDR_TEXT);
    CHECK_EQ(bleu_addr_format(&k_cap_addr, true, out, sizeof out), 19);
    CHECK_STR_EQ(out, CAP_ADDR_TEXT " P");
    bleu_addr_t r = k_cap_addr;
    r.type = BLEU_ADDR_RANDOM;
    CHECK_EQ(bleu_addr_format(&r, true, out, sizeof out), 19);
    CHECK_STR_EQ(out, CAP_ADDR_TEXT " R");

    bleu_addr_t a;
    CHECK(bleu_addr_parse("00:0C:BF:08:19:29 P", &a));
    CHECK(bleu_addr_eq(&a, &k_cap_addr));
    CHECK(bleu_addr_parse("00:0c:bf:08:19:29 R", &a));
    CHECK(bleu_addr_eq(&a, &r));
    CHECK(bleu_addr_parse("FF:EE:DD:CC:BB:AA P", &a));
    CHECK_EQ(a.val[0], 0xAA);
    CHECK_EQ(a.val[5], 0xFF);

    /* The exact size fits, one byte less does not. */
    CHECK_EQ(bleu_addr_format(&k_cap_addr, true, out, 20), 19);
    CHECK_EQ(bleu_addr_format(&k_cap_addr, true, out, 19), 0);
    CHECK_EQ(bleu_addr_format(&k_cap_addr, false, out, 18), 17);
    CHECK_EQ(bleu_addr_format(&k_cap_addr, false, out, 17), 0);
    /* A type other than public and random has no letter. */
    bleu_addr_t id = k_cap_addr;
    id.type = 2;
    CHECK_EQ(bleu_addr_format(&id, true, out, sizeof out), 0);
    CHECK_EQ(bleu_addr_format(&id, false, out, sizeof out), 17);
    CHECK_EQ(bleu_addr_format(NULL, false, out, sizeof out), 0);
    CHECK_EQ(bleu_addr_format(&k_cap_addr, false, NULL, 20), 0);

    static const char *const bad[] = {
        "", "00:0C:BF:08:19:29", "00:0C:BF:08:19:29 ", "00:0C:BF:08:19:29 X",
        "00:0C:BF:08:19:29 PP", "00-0C-BF-08-19-29 P", "0:0C:BF:08:19:29 P",
        "00:0C:BF:08:19:2G P", "G0:0C:BF:08:19:29 P", "00:0C:BF:08:19:29P",
        "00:0C:BF:08:19:29 p", "00:0C:BF:08:1929 P", "00:0C:BF:08:19:@9 P",
        "00:0C:BF:08:19:/9 P", "00:0C:BF:08:19:g9 P", "00:0C:BF:08:19:`9 P",
        "00:0C:BF:08:19::9 P",
    };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        bleu_addr_t keep = addr_of(0x5A);
        CHECK(!bleu_addr_parse(bad[i], &keep));
        CHECK_EQ(keep.val[0], 0x5A);
    }
    CHECK(!bleu_addr_parse(NULL, &a));
    CHECK(!bleu_addr_parse("00:0C:BF:08:19:29 P", NULL));
    CHECK(!bleu_addr_eq(&a, NULL));
    CHECK(!bleu_addr_eq(NULL, &a));
}

TEST_CASE(null_and_empty_input_change_nothing)
{
    bleu_adv_t adv;
    memset(&adv, 0x5A, sizeof adv);
    CHECK(!bleu_adv_parse(NULL, 0, &adv));
    CHECK_STR_EQ(adv.name, "");
    CHECK(!adv.cut);
    CHECK(!bleu_adv_parse(k_cap_adv, sizeof k_cap_adv, NULL));
    CHECK(!bleu_adv_parse(k_cap_adv, 0, &adv));
    bleu_list_clear(NULL);
    bleu_list_t l;
    bleu_list_clear(&l);
    bleu_list_report(NULL, &k_cap_addr, -50, k_cap_adv, sizeof k_cap_adv);
    bleu_list_report(&l, NULL, -50, k_cap_adv, sizeof k_cap_adv);
    CHECK_EQ(l.reports, 0);
    /* A report without data is another device. */
    bleu_list_report(&l, &k_cap_addr, -50, NULL, 0);
    CHECK_EQ(l.hidden, 1);
}

TEST_CASE(a_report_keeps_its_first_4_16_bit_and_2_128_bit_uuids)
{
    /* an incomplete list of 3 and a complete list of 2: 4 kept, over */
    static const uint8_t ad[] = { 0x07, 0x02, 0x01, 0xFF, 0x02, 0xFF, 0x03,
                                  0xFF, 0x05, 0x03, 0x04, 0xFF, 0x05, 0xFF };
    bleu_adv_t adv;
    (void)bleu_adv_parse(ad, sizeof ad, &adv);
    CHECK_EQ(adv.n16, 4u);
    CHECK_EQ(adv.uuid16[0], 0xFF01u);
    CHECK_EQ(adv.uuid16[1], 0xFF02u);
    CHECK_EQ(adv.uuid16[2], 0xFF03u);
    CHECK_EQ(adv.uuid16[3], 0xFF04u);
    CHECK(adv.uuid_over);
    CHECK_EQ(adv.n128, 0u);
    /* the second list cut off: 3 kept, nothing over */
    (void)bleu_adv_parse(ad, 8u + 4u, &adv);
    CHECK_EQ(adv.n16, 3u);
    CHECK(!adv.uuid_over);
    /* three 128-bit UUIDs in two lists: the first 2 kept */
    uint8_t big[2 + 32 + 2 + 16];
    big[0] = 33u;
    big[1] = 0x06u;
    for (unsigned i = 0; i < 48u; ++i) {
        big[2u + (i < 32u ? i : i + 2u)] = (uint8_t)(i + 1u);
    }
    big[34] = 17u;
    big[35] = 0x07u;
    (void)bleu_adv_parse(big, sizeof big, &adv);
    CHECK_EQ(adv.n128, 2u);
    CHECK_EQ(adv.uuid128[0][0], 1u);
    CHECK_EQ(adv.uuid128[0][15], 16u);
    CHECK_EQ(adv.uuid128[1][0], 17u);
    CHECK_EQ(adv.uuid128[1][15], 32u);
    CHECK(adv.uuid_over);
    /* an odd byte at a 16-bit list's end is no UUID */
    static const uint8_t odd[] = { 0x04, 0x03, 0x00, 0xFF, 0x07 };
    (void)bleu_adv_parse(odd, sizeof odd, &adv);
    CHECK_EQ(adv.n16, 1u);
    CHECK_EQ(adv.uuid16[0], 0xFF00u);
}

TEST_CASE(a_cut_report_keeps_the_uuids_before_the_cut)
{
    /* FF00, then a 128-bit list whose length runs past the end */
    static const uint8_t ad[] = { 0x03, 0x03, 0x00, 0xFF, 0x11, 0x07, 0x01,
                                  0x02, 0x03 };
    bleu_adv_t adv;
    (void)bleu_adv_parse(ad, sizeof ad, &adv);
    CHECK(adv.cut);
    CHECK_EQ(adv.n16, 1u);
    CHECK_EQ(adv.uuid16[0], 0xFF00u);
    CHECK_EQ(adv.n128, 0u);
}

/** @brief What the test's match function saw and says. */
typedef struct {
    unsigned calls;       /**< reports put to it */
    uint16_t want16;      /**< a 16-bit UUID that matches with score 1 */
    char     want_name[8]; /**< a name prefix that matches with score 2 */
    uint8_t  idx_name;    /**< its choice for a name */
    uint8_t  idx_uuid;    /**< its choice for the UUID */
    bool     bad;         /**< answer true with BLEU_MATCH_NONE */
} fake_match_t;

/**
 * @brief The test's bleu_match_fn.
 * @param ctx  The fake_match_t.
 * @param addr The advertiser.
 * @param adv  The report.
 * @param out  The choice.
 * @return true on a match.
 */
static bool fake_match(void *ctx, const bleu_addr_t *addr,
                       const bleu_adv_t *adv, bleu_match_t *out)
{
    fake_match_t *f = (fake_match_t *)ctx;
    (void)addr;
    ++f->calls;
    if (f->bad) {
        out->idx = BLEU_MATCH_NONE;
        out->score = 3u;
        return true;
    }
    const size_t nl = strlen(f->want_name);
    if (nl > 0u && strncmp(adv->name, f->want_name, nl) == 0) {
        out->idx = f->idx_name;
        out->score = 2u;
        return true;
    }
    for (unsigned i = 0; i < adv->n16; ++i) {
        if (adv->uuid16[i] == f->want16) {
            out->idx = f->idx_uuid;
            out->score = 1u;
            return true;
        }
    }
    return false;
}

TEST_CASE(a_match_function_lists_a_device_with_its_choice)
{
    fake_match_t f = { 0u, 0xFF00u, "M110", 1u, 4u, false };
    bleu_list_t l;
    bleu_list_clear(&l);
    static const uint8_t ff00[] = { 0x03, 0x03, 0x00, 0xFF };
    static const uint8_t name[] = { 0x05, 0x09, 'M', '1', '1', '0' };
    static const uint8_t other[] = { 0x03, 0x03, 0x01, 0xFF };
    const bleu_addr_t a = addr_of(0x11u);
    /* FF00 alone: listed as choice 4, score 1 */
    bleu_list_report_match(&l, fake_match, &f, &a, -60, ff00, sizeof ff00);
    CHECK_EQ(l.found_n, 1u);
    CHECK_EQ(l.found[0].match, 4u);
    CHECK_EQ(l.found[0].score, 1u);
    /* its scan response names it: the better score's choice */
    bleu_list_report_match(&l, fake_match, &f, &a, -55, name, sizeof name);
    CHECK_EQ(l.found_n, 1u);
    CHECK_EQ(l.found[0].match, 1u);
    CHECK_EQ(l.found[0].score, 2u);
    CHECK_STR_EQ(l.found[0].name, "M110");
    CHECK_EQ(l.found[0].rssi, -55);
    /* a weaker match later keeps the better one */
    bleu_list_report_match(&l, fake_match, &f, &a, -50, ff00, sizeof ff00);
    CHECK_EQ(l.found[0].match, 1u);
    CHECK_EQ(l.found[0].score, 2u);
    /* another device: hidden once, then listed when a report matches */
    const bleu_addr_t b = addr_of(0x22u);
    bleu_list_report_match(&l, fake_match, &f, &b, -70, other, sizeof other);
    bleu_list_report_match(&l, fake_match, &f, &b, -70, other, sizeof other);
    CHECK_EQ(l.found_n, 1u);
    CHECK_EQ(l.hidden, 1u);
    bleu_list_report_match(&l, fake_match, &f, &b, -70, ff00, sizeof ff00);
    CHECK_EQ(l.found_n, 2u);
    CHECK_EQ(l.hidden, 0u);
    CHECK_EQ(l.found[1].match, 4u);
    CHECK_EQ(l.reports, 6u);
    CHECK_EQ(f.calls, 6u);
}

TEST_CASE(no_function_or_an_empty_choice_lists_nothing)
{
    bleu_list_t l;
    bleu_list_clear(&l);
    const bleu_addr_t a = addr_of(0x33u);
    static const uint8_t ff00[] = { 0x03, 0x03, 0x00, 0xFF };
    bleu_list_report_match(&l, NULL, NULL, &a, -60, ff00, sizeof ff00);
    CHECK_EQ(l.found_n, 0u);
    CHECK_EQ(l.hidden, 1u);
    fake_match_t f = { 0u, 0xFF00u, "", 0u, 0u, true };
    bleu_list_clear(&l);
    bleu_list_report_match(&l, fake_match, &f, &a, -60, ff00, sizeof ff00);
    CHECK_EQ(l.found_n, 0u);
    /* a NULL list or address: nothing, and no call */
    f.bad = false;
    f.want16 = 0xFF00u;
    bleu_list_clear(&l);
    bleu_list_report_match(NULL, fake_match, &f, &a, -60, ff00, sizeof ff00);
    bleu_list_report_match(&l, fake_match, &f, NULL, -60, ff00, sizeof ff00);
    CHECK_EQ(l.reports, 0u);
    CHECK_EQ(f.calls, 1u);
    /* the ISSC sensor listed by a function: no profile's flags */
    f.want16 = 0x18F0u;
    bleu_list_clear(&l);
    bleu_list_report_match(&l, fake_match, &f, &k_cap_addr, -50, k_cap_adv,
                           sizeof k_cap_adv);
    CHECK_EQ(l.found_n, 1u);
    CHECK_EQ(l.found[0].flags & (BLEU_DEV_18F0 | BLEU_DEV_ISSC), 0u);
    bleu_list_clear(&l);
    /* a profile-listed device carries no choice */
    bleu_list_report(&l, &k_cap_addr, -50, k_cap_adv, sizeof k_cap_adv);
    CHECK_EQ(l.found_n, 1u);
    CHECK_EQ(l.found[0].match, BLEU_MATCH_NONE);
    CHECK_EQ(l.found[0].score, 0u);
}

TEST_CASE(a_machine_with_a_match_function_scans_by_it)
{
    fake_match_t f = { 0u, 0xFF00u, "", 0u, 6u, false };
    bleu_t b;
    bleu_init(&b);
    bleu_set_match(&b, fake_match, &f);
    bleu_enable(&b, true, 0);
    CHECK(bleu_scan(&b, 0));
    bleu_act_t act;
    while (bleu_step(&b, 0, &act)) { }
    bleu_evt_t e;
    memset(&e, 0, sizeof e);
    e.kind = BLEU_EV_ADV;
    e.addr = addr_of(0x44u);
    e.rssi = -40;
    e.data[0] = 0x03u;
    e.data[1] = 0x03u;
    e.data[2] = 0x00u;
    e.data[3] = 0xFFu;
    e.len = 4u;
    (void)bleu_event(&b, &e, 5);
    CHECK_EQ(b.list.found_n, 1u);
    CHECK_EQ(b.list.found[0].match, 6u);
    /* the ISSC sensor is not what the function lists */
    e.addr = k_cap_addr;
    memcpy(e.data, k_cap_adv, sizeof k_cap_adv);
    e.len = (uint8_t)sizeof k_cap_adv;
    (void)bleu_event(&b, &e, 6);
    CHECK_EQ(b.list.found_n, 1u);
    /* without the function, the profile's advertising again */
    bleu_set_match(&b, NULL, &f);
    CHECK(b.match_ctx == NULL);
    e.addr = addr_of(0x55u);
    (void)bleu_event(&b, &e, 7);
    CHECK_EQ(b.list.found_n, 2u);
    CHECK_EQ(f.calls, 2u);
    bleu_set_match(NULL, fake_match, &f);
    bleu_init(&b);
    CHECK(b.match_fn == NULL);
}

int main(void)
{
    RUN(the_uuids_are_the_isscs_text_forms_least_significant_byte_first);
    RUN(the_owners_report_is_listed_with_its_name);
    RUN(a_128_bit_list_with_the_issc_service_matches);
    RUN(a_16_bit_list_is_read_in_pairs);
    RUN(a_length_0_ends_the_data);
    RUN(a_length_past_the_end_drops_the_rest);
    RUN(thirty_one_bytes_exactly_are_read_to_the_last);
    RUN(a_name_of_24_bytes_or_more_is_cut_to_23);
    RUN(non_printable_bytes_show_as_question_marks);
    RUN(the_stations_report_lists_hc06_with_its_nul_padding_dropped);
    RUN(a_name_ends_at_its_first_nul);
    RUN(the_complete_name_wins_over_the_shortened_one_in_either_order);
    RUN(nine_matching_devices_keep_the_eight_strongest_first);
    RUN(an_equal_rssi_keeps_the_older_row_first_and_a_full_list_its_rows);
    RUN(an_unknown_rssi_sorts_last_and_keeps_a_known_one);
    RUN(other_devices_are_counted_hidden_once);
    RUN(past_the_remembered_addresses_every_other_report_counts);
    RUN(the_address_text_goes_both_ways);
    RUN(null_and_empty_input_change_nothing);
    RUN(a_report_keeps_its_first_4_16_bit_and_2_128_bit_uuids);
    RUN(a_cut_report_keeps_the_uuids_before_the_cut);
    RUN(a_match_function_lists_a_device_with_its_choice);
    RUN(no_function_or_an_empty_choice_lists_nothing);
    RUN(a_machine_with_a_match_function_scans_by_it);
    return test_summary("bleuart_adv");
}
