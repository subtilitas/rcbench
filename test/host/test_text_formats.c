/**
 * @file
 * @brief The format strings of ui_text.def against their declared fields,
 *        as the panel shows them: formatted with the widest arguments
 *        their callers pass.
 *
 * test_text.c holds a string to its declared width as it stands in the
 * table.  A format string stands there as its template, where "%s" is 2
 * cells whatever it becomes.  This suite formats every UI_TEXT entry that
 * has a declared width and a conversion, each conversion with the widest
 * argument of its kind (widest_of()) or with the arguments k_args names
 * for the entry, and holds the result to the declared width in every
 * language.
 *
 * Cases:
 * - the_formatter_writes_each_conversion_at_its_widest
 * - every_format_fits_its_declared_field_as_formatted
 * - every_listed_argument_belongs_to_a_format_with_a_declared_field
 * - a_logs_message_with_an_8_3_name_fits_the_footers_two_rows
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "gfx.h"
#include "log_viewer_int.h"
#include "port_name.h"
#include "ui_text.h"
#include "ui_widgets.h"
#include "../../shared/ui/frame/ui_text_test.h"

/** @brief The most conversions one entry's arguments are listed for. */
#define ARGS_MAX 6

/** @brief The widest arguments an entry's caller passes, in the order of
 *         its conversions, where they differ from widest_of(). */
typedef struct {
    ui_text_id_t id;              /**< the entry */
    const char  *arg[ARGS_MAX];   /**< each conversion as it shows; NULL
                                       from the first one left to
                                       widest_of() */
} format_args_t;

/** @brief A reason at its field's width, 81 cells. */
#define W81 "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW" \
            "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW"

/* A pin is GPIO 0 to 47, a PROG PORT 1 to 9, a file an 8.3 name of 12
 * cells, an output's place 4 cells (port_name_place()'s buffer). */
static const format_args_t k_args[] = {
    { TX_BH_SUPPLY_MAIN,       { "20.0V", "AUSGANG AUS auf SUPPLY" } },
    { TX_BH_SUPPLY_PROG5V,     { "5V", "PROG 5V AUS auf SUPPLY" } },
    { TX_BH_SUPPLY_NODE,       { "20.0V", "SCHIENE AUS auf SERVO MODUL" } },
    /* The angle node's warm-up rate (wireless_ang.c): -12.7 to +12.7,
     * 0.1°C/min steps. */
    { TX_ANODE_WARM_RATE,     { "-12.7" } },
    /* NODE ROLE (wireless_node.c): an entry's name, LEISTUNGSMODUL of 15
     * cells the widest, PNODE_ENTRY's field of 16. */
    { TX_NODE_ROLE_TAKEN,     { "WWWWWWWWWWWWWWWW" } },
    { TX_NODE_ROLE_SENT,      { "WWWWWWWWWWWWWWWW" } },
    { TX_NODE_ROLE_MOVED,     { "WWWWWWWWWWWWWWWW" } },
    /* SERVO NODE (wireless_srv.c): board 3 or 4, CORE2350B or
     * SERVO MODUL(9x), a protocol minor of 2 digits; the node's panel word, PANEL LOST the
     * widest, and HB ON or HB OFF; a rail voltage of 5 cells, 8.40V;
     * TRIPPED's register in 4 hex digits. */
    { TX_SNODE_IOMCU_FMT,     { "4", "SERVO MODUL(9x)", "99" } },
    { TX_SNODE_LINK_FMT,      { "PANEL LOST", "HB OFF" } },
    { TX_SNODE_RAIL_ON,       { "88.40V" } },
    { TX_SNODE_RAIL_TRIPPED,  { "FFFF" } },
    /* Port references (port_ref.c, servo_node_target.c): node port 1 to
     * 9, board 3 or 4's GPIO up to 32, the compact name MODUL S9 of 8
     * cells, a board number of 1 digit. */
    { TX_PREF_NODE,           { "9" } },
    { TX_PREF_NODE_FULL,      { "9", "32" } },
    { TX_PREF_NODE_FULL_NOPIN, { "9" } },
    { TX_PREF_NO_NODE,        { "WWWWWWWW" } },
    { TX_PREF_NOT_BOARD,      { "WWWWWWWW", "9" } },
    /* OUTPUTS with two boards (outputs_node.c): a board's pins bound of
     * its pins, 27 at most; the IOmcu's board; the output and the longest
     * protocol name, twice. */
    { TX_OUT_SW_COUNT,        { "27", "27" } },
    { TX_OUT_NODE_BOARD,      { "99" } },
    { TX_OUT_NODE_HELD,       { "9", "DSHOT600 BIDIR", "DSHOT600 BIDIR" } },
    { TX_PREF_NOT_HERE,       { "WWWWWWWW" } },
    /* A node port's lines (servo_node_drive.c, servo_node_ready.c): the
     * compact name of 8 cells, port 1 to 9, OUT up to 2500us. */
    { TX_SND_NO_STREAM,       { "WWWWWWWW" } },
    { TX_SND_NOT_READ,        { "WWWWWWWW" } },
    { TX_SND_NO_SLOT,         { "WWWWWWWW" } },
    { TX_SND_THROTTLE,        { "WWWWWWWW" } },
    { TX_SND_SOURCE,          { "WWWWWWWW" } },
    { TX_SND_RAIL_OFF,        { "WWWWWWWW" } },
    { TX_SND_PORT_OFF,        { "WWWWWWWW" } },
    { TX_SND_ROW_OFF,         { "9" } },
    { TX_SND_ROW_OUT,         { "WWWWWWWW", "2500" } },
    { TX_SND_ROW_OUT_NONE,    { "WWWWWWWW" } },
    /* A batch on a servo node (plane_batch_node.c, servo_run_node.c): up to
     * 8.40V, S1 to S9. */
    { TX_PB_T_GOES_ON,        { "8", "40", ", ", "S9" } },
    { TX_SNP_S_MV_LEFT,       { "9", "8", "40", "8", "40" } },
    { TX_SNP_S_MV_DOWN,       { "9", "8", "40", "8", "40" } },
    { TX_SNP_S_OFF,           { "9" } },
    { TX_SNP_W_BUSY,          { "9" } },
    /* The balance step line (mbal_guide.c): step 1 to 5, a key's label
     * of 10 cells (STREIFEN B, TRIAL 240°), a trial mass up to 20.00g, a
     * trial at 240°, a blade count of 12; the correction up to 99.99g,
     * between blades 12 and 11 or at 359° on the hub, blade A or B, 99.9 strips. */
    { TX_MB_BLADES,           { "12" } },
    { TX_MBG_TAKE_BASE,       { "5", "WWWWWWWWWW" } },
    { TX_MBG_TAKE_TRIAL0,     { "5", "20", "00", "WWWWWWWWWW" } },
    { TX_MBG_TAKE_TRIAL0_EDF, { "5", "20", "00", "WWWWWWWWWW" } },
    { TX_MBG_TAKE_TRIALN,     { "5", "240", "WWWWWWWWWW" } },
    { TX_MBG_TAKE_TRIALN_EDF, { "5", "240", "WWWWWWWWWW" } },
    { TX_MBG_TAKE_STRIP_A,    { "5", "WWWWWWWWWW" } },
    { TX_MBG_TAKE_STRIP_B,    { "5", "WWWWWWWWWW" } },
    { TX_MBG_TAKING,          { "WWWWWWWWWW", "8", "8" } },
    { TX_MBG_RE_STALE,        { "WWWWWWWWWW" } },
    { TX_MBG_RE_NO_REV,       { "WWWWWWWWWW" } },
    { TX_MBG_RE_RPM,          { "WWWWWWWWWW" } },
    { TX_MBG_RE_RPM_BASE,     { "WWWWWWWWWW", "WWWWWWWWWW" } },
    { TX_MBG_RE_SENSOR,       { "WWWWWWWWWW" } },
    { TX_MBG_RE_CLIPPED,      { "WWWWWWWWWW" } },
    { TX_MBG_RE_RPM_RANGE,    { "WWWWWWWWWW" } },
    { TX_MBG_RE_INDEX,        { "WWWWWWWWWW" } },
    { TX_MBG_RE_RPM_NEEDED,   { "WWWWWWWWWW" } },
    { TX_MBG_RE_RESTART,      { "WWWWWWWWWW" } },
    { TX_MBG_DONE,            { "99", "99", "12", "11" } },
    { TX_MBG_DONE_HUB,        { "99", "99", "359" } },
    { TX_MBG_DONE3,           { "99", "99", "B", "99", "9" } },
    /* The printer files' driver list (wireless_printer_drv.c): a name of
     * 23 characters, a version up to 65535, a code up to E32, a line up
     * to 256, an id cut to 10 characters, a name to 10, in
     * a row of an outranked file to 6. */
    { TX_PRN_DRV_ERROR_LINE,  { "32", "256" } },
    { TX_PRN_DRV_ERROR,       { "32" } },
    { TX_PRN_DRV_REFUSED,     { "WWWWWWWWWW", "32" } },
    { TX_PRN_DRV_SHADOW,      { "WWWWWW", "65535" } },
    /* UPDATES' image fetched on demand (upd_fetch.c): the widest file
     * name and card path of a release 0.23.16, the widest reason (81
     * cells, its own field), the code, and versions of 3 x 5 digits. */
    { TX_UPD_FETCH_FROM_NET,  { "rcbench-node-pwr-0.23.16.bin" } },
    { TX_UPD_FETCH_IN_RAM,    { "rcbench-node-pwr-0.23.16.bin" } },
    /* An image without a valid release signature: the longer reason of
     * UPS_NONE and UPS_BAD in either language. */
    { TX_UPD_FETCH_IN_RAM_NOSIG,
      { "rcbench-node-pwr-0.23.16.bin", "Not your own build? Take the release." } },
    { TX_UPD_FETCH_NOSIG_NOTE, { "rcbench-node-pwr-0.23.16.bin" } },
    { TX_UPD_FETCH_FROM_CARD,
      { "BENCH/UPDATES/rcbench-node-pwr-0.23.16.bin" } },
    { TX_UPD_FETCH_NO_FILE,
      { "BENCH/UPDATES/rcbench-node-pwr-0.23.16.bin" } },
    { TX_UPD_FETCH_FAIL_NET,   { "D99", W81 } },
    { TX_UPD_FETCH_FAIL_CARD,  { "S99", W81 } },
    { TX_UPD_FETCH_FAIL_CHECK, { "V99", W81 } },
    { TX_UPD_FETCH_VERSION,   { "65535.65535.65535", "65535.65535.65535" } },
    { TX_UPD_WIZ_FOR_PANEL,   { "65535.65535.65535" } },
    /* A refusal under an update: the longest UPD_RUNS_ name. */
    { TX_ALERT_SUPPLY_UPD,  { "Das Auswuchtmodul-Update" } },
    { TX_ALERT_P5_UPD,      { "Das Auswuchtmodul-Update" } },
    { TX_ALERT_PROG_UPD,    { "Das Auswuchtmodul-Update" } },
    /* LOGS' footer messages: the name of a log the bench wrote. */
    { TX_LOG_CANNOT_OPEN,   { "ATEST001.CSV" } },
    { TX_LOG_IS_FOLDER,     { "ATEST001.CSV" } },
    { TX_LOG_TOO_BIG,       { "ATEST001.CSV" } },
    { TX_LOG_CANNOT_DELETE, { "ATEST001.CSV" } },
    { TX_LOG_DELETED,       { "ATEST001.CSV" } },
    /* LOGS' notes on a file past a limit: a file of up to 9,999,999 rows,
     * TABLE's 4096 and the XY graph's 2048, a comparison's file 4. */
    { TX_LOG_FIG_CUT,       { "4096", "9999999" } },
    { TX_LOG_FIG_CUT_FILE,  { "4", "4096", "9999999" } },
    { TX_LOG_XY_CUT,        { "9999999", "2048" } },
    /* The plot's header line of a log without a time column: its name. */
    { TX_LOG_SUMMARY_ROWS,  { "RUDDR001.CSV" } },
    /* RUDDER AUTO: an error of "%+.2f°" at its widest; the longest phase
     * name, a pulse of 4 digits, SERVO_RAUTO_WRITES_MAX (8) writes and 99
     * sessions. */
    { TX_RA_VERIFY, { "+180.00\xc2\xb0", "-180.00\xc2\xb0",
                      "+180.00\xc2\xb0" } },
    { TX_RA_STEP,   { "SERVO AUSLESEN", "2000", "8", "8", "99" } },
    /* The limit run's line: the longest phase name, then the two
     * registers the servo holds, 16 bits each. */
    /* TEST's failed limits (servo_test_panel.c): a reading of the INA3221's
     * +-20.48A, limits up to 5A, a travel time up to its timeout of
     * 3300ms, up to 999 moves. */
    { TX_SV_FAIL_STALL, { "-20.480", "5.00" } },
    { TX_SV_FAIL_HOLD, { "-20.480", "5.000" } },
    { TX_SV_FAIL_IDLE, { "-20.480", "5.000" } },
    { TX_SV_FAIL_TRAVEL, { "3300", "3300" } },
    { TX_SV_FAIL_LATE, { "999" } },
    { TX_SV_LIM_VALUES, { "VERLASSEN", "65535", "65535" } },
    /* The password's least length, UI_TEXTKEY_PASS_MIN. */
    { TX_TEXTKEY_SHORT, { "63" } },
    /* Pins, ports and role names. */
    { TX_OUT_SLICE_OF,         { "47" } },
    { TX_OUT_COMPARE_OF,       { "47" } },
    { TX_OUT_OUT_SLICE_WHY,    { "J2-1", "47", "J2-2", "47" } },
    { TX_SV_TARGET_PN_PIN,     { "47", "9" } },
    { TX_SV_TARGET_PN_PIN_OFF, { "47", "9" } },
    /* A place on the carrier, J1-1 (port_name.h), or in a line GPIO 47 or
     * PORT 4; a port with what it does, J1-1 PROG PORT. */
    { TX_PNM_PROG,             { "J1-1" } },
    { TX_PNM_PROG_OFF,         { "J1-1" } },
    { TX_PNM_OFF,              { "J1-1" } },
    { TX_OUT_PORT_TESTER_ON,   { "WWWWWWWWWWWWWW" } },
    { TX_PC_REFUSED,           { "WWWWWWWWWWWWWW" } },
    { TX_P5_HELD,              { "WWWWWWWWWWWWWW" } },
    { TX_SUP_PD_PINS,          { "47", "47" } },
    /* RECEIVER's servo supply box (analyser_supply.c): ON or OFF, the set
     * points under the PD mini's caps, 21.00V and 5.00A. */
    { TX_RXS_TITLE_J2,         { "OFF" } },
    { TX_RXS_TITLE,            { "OFF" } },
    { TX_RXS_SET,              { "21.00V", "5.00A" } },
    { TX_RXS_BTN_ON,           { "21.00V" } },
    { TX_RXS_BTN_OFF,          { "21.00V" } },
    /* The settings backup: a file of BENCH/SETUP, a key of 15 characters,
     * the longest reason of a refused line. */
    { TX_SBK_RESULT_READING,   { "SETTINGS.TXT" } },
    { TX_SBK_RESULT_CARD,      { "SETTINGS.TXT" } },
    { TX_SBK_RESULT_FILE,      { "SETTINGS.TXT" } },
    { TX_SBK_RESULT_ARMED,     { "SETTINGS.TXT" } },
    { TX_SBK_REFUSED_NOLINE,   { "srv_travel_max_", "9999",
                                 "außerhalb des Bereichs" } },
    { TX_OUT_NEEDS_CHANNEL,    { "16", "16" } },
    { TX_OUT_NEEDS_CHANNELS,   { "16", "16" } },
    /* A frame rate of 3 digits on a port of 1. */
    { TX_SV_IN_FORCE_PORT, { "999", "PORT 4" } },
    /* Counts: a profile's steps, a maker's profiles, a page of files. */
    { TX_SP_WARN_HAND_READ, { "99" } },
    { TX_SP_MAKER_FOUND,    { "999", "999", "999" } },
    { TX_KP_FILES_TITLE_N,  { "999", "999", "999" } },
    /* A node's role and protocol, a byte each. */
    { TX_BNODE_ST_WRONG, { "255", "255" } },
    /* An input below 15V, in volts and tenths, and the volts it needs. */
    { TX_P5_IN_TAG, { "13", "4", "15" } },
    { TX_RDY_ON_INPUT, { "15" } },
    /* The 4S LiPo watch: an input of 20V. */
    { TX_ALERT_PACK_LOW, { "12", "0", "3", "00" } },
    { TX_ALERT_PACK_DEEP, { "9", "9" } },
    { TX_ALERT_PACK_HIGH, { "20", "0" } },
    /* The angle sensor's name: AS5600, the only one with a magnet and the
     * longest the run row names. */
    { TX_SV_ANG_RUN_NONE,   { "AS5600" } },
    { TX_RUD_SRC_NO_MAGNET, { "AS5600" } },
    /* A current limit as rcur_amps() writes it. */
    { TX_RDY_SEQ_ON_AT, { "10.00A" } },
    /* MOVE SERVO's notes: the longer end's name in either language, then
     * HITEC_LIVE_FIND_STEP, HITEC_LIVE_FIND_PASSES and HITEC_LIVE_FIND_MS
     * in seconds; a pulse of 4 digits and a share of 100%. */
    { TX_HP_FIND_RUN, { "ENDE RECHTS", "37", "2", "40" } },
    { TX_HP_LIVE_END, { "ENDE RECHTS", "2000", "2000", "100" } },
    /* A scan's notice: an id of SERVO_ID_MAX (23), a DUT NAME of
     * SETTINGS_TEXT_MAX - 1 (23), a refused line's first 24 characters. */
    { TX_SCAN_SET,       { "WWWWWWWWWWWWWWWWW-WWWWW" } },
    { TX_SCAN_SET_NAME,  { "WWWWWWWWWWWWWWWWW-WWWWW",
                           "WWWWWWWWWWWWWWWWWWWWWWW" } },
    { TX_SCAN_NEW,       { "WWWWWWWWWWWWWWWWW-WWWWW" } },
    { TX_SCAN_NO_CARD,   { "WWWWWWWWWWWWWWWWW-WWWWW" } },
    { TX_SCAN_SAME,      { "WWWWWWWWWWWWWWWWW-WWWWW" } },
    { TX_SCAN_RUN,       { "WWWWWWWWWWWWWWWWW-WWWWW" } },
};

/** @brief The arguments listed for @p id, or NULL. */
static const format_args_t *args_of(ui_text_id_t id)
{
    for (size_t i = 0; i < sizeof(k_args) / sizeof(k_args[0]); ++i) {
        if (k_args[i].id == id) {
            return &k_args[i];
        }
    }
    return NULL;
}

/**
 * @brief The widest argument of a conversion, as it shows: a string of 8
 *        cells or its precision, an integer of 4 digits or its width, a
 *        long of 10 digits, hexadecimal of its width (4 without one), and
 *        a float as -180 with its decimals.
 * @param conv  The conversion's letter.
 * @param width Its field width, 0 for none.
 * @param prec  Its precision, -1 for none.
 * @param lng   It has the length l or ll.
 * @param out   Where the argument is written.
 * @param n     The size of @p out.
 * @return false for an argument longer than @p out.
 */
static bool widest_of(char conv, int width, int prec, bool lng, char *out,
                      size_t n)
{
    int cells;
    switch (conv) {
    case 's':
        cells = (prec >= 0) ? prec : 8;
        break;
    case 'd': case 'i': case 'u':
        cells = lng ? 10 : 4;
        break;
    case 'x': case 'X':
        cells = (width > 0) ? width : 4;
        break;
    case 'c':
        cells = 1;
        break;
    case 'f': {
        const int p = (prec >= 0) ? prec : 6;
        (void)snprintf(out, n, "-180%s%.*s", (p > 0) ? "." : "", p,
                       "000000000");
        return true;
    }
    default:
        cells = 1;
        break;
    }
    if (cells < width) {
        cells = width;
    }
    if ((size_t)cells >= n) {
        return false;
    }
    memset(out, (conv == 's' || conv == 'c') ? 'W' : '8', (size_t)cells);
    out[cells] = '\0';
    return true;
}

/**
 * @brief @p fmt as the panel shows it at its widest.
 * @param fmt  The format.
 * @param args The entry's listed arguments, or NULL.
 * @param out  Where the text is written.
 * @param n    The size of @p out.
 * @return The conversions formatted, or -1 for a text longer than @p out.
 *         A percent sign that starts no conversion is text.
 */
static int format_widest(const char *fmt, const format_args_t *args,
                         char *out, size_t n)
{
    size_t len = 0;
    int count = 0;
    bool listed = (args != NULL);
    for (const char *p = fmt; *p != '\0'; ++p) {
        char piece[40];
        if (*p != '%') {
            piece[0] = *p;
            piece[1] = '\0';
        } else if (p[1] == '%') {
            ++p;
            piece[0] = '%';
            piece[1] = '\0';
        } else {
            const char *const sign = p;
            ++p;
            while (*p != '\0' && strchr("-+ 0#", *p) != NULL) {
                ++p;
            }
            int width = 0, prec = -1;
            bool lng = false;
            for (; *p >= '0' && *p <= '9'; ++p) {
                width = width * 10 + (*p - '0');
            }
            if (*p == '.') {
                prec = 0;
                for (++p; *p >= '0' && *p <= '9'; ++p) {
                    prec = prec * 10 + (*p - '0');
                }
            }
            for (; *p == 'l' || *p == 'h' || *p == 'z'; ++p) {
                lng = lng || *p == 'l';
            }
            if (*p == '\0' || strchr("sdiuxXcf", *p) == NULL) {
                /* A percent sign of the text ("0 to 100%."), which no
                 * call formats. */
                p = sign;
                piece[0] = '%';
                piece[1] = '\0';
            } else {
                listed = listed && count < ARGS_MAX
                         && args->arg[count] != NULL;
                if (listed) {
                    (void)snprintf(piece, sizeof(piece), "%s",
                                   args->arg[count]);
                } else if (!widest_of(*p, width, prec, lng, piece,
                                      sizeof(piece))) {
                    return -1;
                }
                ++count;
            }
        }
        const size_t add = strlen(piece);
        if (len + add >= n) {
            return -1;
        }
        memcpy(out + len, piece, add);
        len += add;
    }
    out[len] = '\0';
    return count;
}

TEST_CASE(the_formatter_writes_each_conversion_at_its_widest)
{
    char b[96];
    CHECK_EQ(format_widest("GPIO %u, %s", NULL, b, sizeof(b)), 2);
    CHECK_STR_EQ(b, "GPIO 8888, WWWWWWWW");
    CHECK_EQ(format_widest("%02X %04X %lu %d%%", NULL, b, sizeof(b)), 4);
    CHECK_STR_EQ(b, "88 8888 8888888888 8888%");
    CHECK_EQ(format_widest("%.2fA %+.1f %.0f %-6s|", NULL, b, sizeof(b)), 4);
    CHECK_STR_EQ(b, "-180.00A -180.0 -180 WWWWWWWW|");
    CHECK_EQ(format_widest("plain", NULL, b, sizeof(b)), 0);
    CHECK_STR_EQ(b, "plain");
    /* Listed arguments in order, the rest at their widest. */
    const format_args_t one = { TX_COUNT, { "AB.CSV" } };
    CHECK_EQ(format_widest("%s is %u", &one, b, sizeof(b)), 2);
    CHECK_STR_EQ(b, "AB.CSV is 8888");
    /* A percent sign of the text, and a text longer than the buffer. */
    CHECK_EQ(format_widest("0 to 100%.", NULL, b, sizeof(b)), 0);
    CHECK_STR_EQ(b, "0 to 100%.");
    CHECK_EQ(format_widest("in 0.1%/ms, %u", NULL, b, sizeof(b)), 1);
    CHECK_STR_EQ(b, "in 0.1%/ms, 8888");
    CHECK_EQ(format_widest("%s%s", NULL, b, 12), -1);
}

/* Every language, English included: a format no screenshot shows is held
 * to the width ui_text.def gives its field with its conversions at their
 * widest. */
TEST_CASE(every_format_fits_its_declared_field_as_formatted)
{
    int seen = 0;
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        for (int i = 0; i < TX_COUNT; ++i) {
            const ui_text_id_t id = (ui_text_id_t)i;
            const int cells = ui_text_cells(id);
            const char *fmt = ui_tr_in((ui_lang_t)l, id);
            if (cells <= 0 || strchr(fmt, '%') == NULL) {
                continue;
            }
            char text[512];
            const int n = format_widest(fmt, args_of(id), text,
                                        sizeof(text));
            if (n < 0) {
                T_FAIL("%s in language %d is longer than 511 bytes: \"%s\"",
                       ui_text_name(id), l, fmt);
                continue;
            }
            seen += (n > 0) ? 1 : 0;
            if (gfx_text_cells(text) > cells) {
                T_FAIL("%s in language %d is %d cells as shown, the field "
                       "%d: \"%s\"", ui_text_name(id), l,
                       gfx_text_cells(text), cells, text);
            }
        }
    }
    CHECK(seen >= 600);
}

/* An entry of k_args that no longer has a declared width or a conversion
 * is measured by nothing here: it leaves the list. */
TEST_CASE(every_listed_argument_belongs_to_a_format_with_a_declared_field)
{
    for (size_t i = 0; i < sizeof(k_args) / sizeof(k_args[0]); ++i) {
        const ui_text_id_t id = k_args[i].id;
        int listed = 0;
        while (listed < ARGS_MAX && k_args[i].arg[listed] != NULL) {
            ++listed;
        }
        char text[512];
        const int n = format_widest(ui_tr_in(UI_LANG_EN, id), &k_args[i],
                                    text, sizeof(text));
        if (ui_text_cells(id) <= 0 || listed < 1 || n < listed) {
            T_FAIL("%s lists %d arguments, has %d conversions and %d cells",
                   ui_text_name(id), listed, n, ui_text_cells(id));
        }
    }
}

/* LOGS draws its footer message between WI-FI and DELETE on two rows of
 * the 12 x 24 face (log_viewer_draw.c).  The five that name a file carry
 * both rows as their width; with the name of a log the bench wrote, each
 * breaks into at most those two rows. */
TEST_CASE(a_logs_message_with_an_8_3_name_fits_the_footers_two_rows)
{
    static const ui_text_id_t k_ids[] = {
        TX_LOG_CANNOT_OPEN, TX_LOG_IS_FOLDER, TX_LOG_TOO_BIG,
        TX_LOG_CANNOT_DELETE, TX_LOG_DELETED,
    };
    const gfx_rect_t del = BR_DELETE;
    const gfx_rect_t two = gfx_rect_make(BR_MSG_X, BR_FOOT_Y,
                                         del.x - 8 - BR_MSG_X, BR_MSG_LH);
    const int row = two.w / gfx_text_width(LV_FONT_BODY, "W", 1);
    CHECK_EQ(row, 37);
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        for (size_t i = 0; i < sizeof(k_ids) / sizeof(k_ids[0]); ++i) {
            char text[160];
            CHECK_EQ(ui_text_cells(k_ids[i]), 2 * row);
            (void)format_widest(ui_tr_in((ui_lang_t)l, k_ids[i]),
                                args_of(k_ids[i]), text, sizeof(text));
            const int rows = ui_text_wrap(NULL, two, BR_MSG_LH, text,
                                          LV_FONT_BODY, 0);
            if (rows < 1 || rows > 2) {
                T_FAIL("%s in language %d takes %d rows: \"%s\"",
                       ui_text_name(k_ids[i]), l, rows, text);
            }
        }
    }
}

int main(void)
{
    RUN(the_formatter_writes_each_conversion_at_its_widest);
    RUN(every_format_fits_its_declared_field_as_formatted);
    RUN(every_listed_argument_belongs_to_a_format_with_a_declared_field);
    RUN(a_logs_message_with_an_8_3_name_fits_the_footers_two_rows);
    return test_summary("text_formats");
}
