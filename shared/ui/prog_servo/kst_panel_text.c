/**
 * @file
 * @brief The texts of the programmer's overlay.
 *
 * The texts of the programmer's overlay for KST and Chaservo servos: the
 * tables from the model's codes to the interface's words, and the lines
 * of a message.  The state and the seam are kst_panel_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_panel.h"
#include "kst_panel_test.h"

#include <stdio.h>
#include <string.h>

#include "kst_limits.h"
#include "kst_port.h"
#include "link_pages_kst.h"
#include "port_name.h"
#include "ui_card_text.h"
#include "prog_choice.h"
#include "prog_node.h"
#include "supply_refusal.h"
#include "ui_text.h"

/* Last: k names the state, which no header included after it may meet. */
#include "kst_panel_int.h"

/* ---------------------------------------------------------------- the texts */

/** @brief A message's first line and, where it has one, its second. */
static const int16_t k_fixed[][2] = {
    [KST_PROG_MSG_NONE]            = { -1, -1 },
    [KST_PROG_MSG_READ]            = { TX_KP_M_READ, -1 },
    [KST_PROG_MSG_READ_ONLY]       = { TX_KP_M_READ_ONLY, TX_KP_M_READ_ONLY_2 },
    [KST_PROG_MSG_WRITTEN]         = { TX_KP_M_WRITTEN, -1 },
    [KST_PROG_MSG_VERIFIED]        = { TX_KP_M_VERIFIED, -1 },
    [KST_PROG_MSG_VERIFY_DIFF]     = { TX_KP_M_VERIFY_DIFF, -1 },
    [KST_PROG_MSG_RESTORED]        = { TX_KP_M_RESTORED, -1 },
    [KST_PROG_MSG_RELEASED]        = { TX_KP_M_RELEASED, -1 },
    [KST_PROG_MSG_LEFT]            = { TX_KP_M_LEFT, -1 },
    [KST_PROG_MSG_SAVED]           = { TX_KP_M_SAVED, -1 },
    [KST_PROG_MSG_CARD_NONE]       = { TX_KP_M_CARD_NONE, -1 },
    [KST_PROG_MSG_STORE_FAILED]    = { TX_KP_M_STORE_FAILED, -1 },
    [KST_PROG_MSG_FILE_BAD]        = { TX_KP_M_FILE_BAD, -1 },
    [KST_PROG_MSG_JOURNAL]         = { TX_KP_M_JOURNAL, TX_KP_M_JOURNAL_2 },
    [KST_PROG_MSG_JOURNAL_SAME]    = { TX_KP_M_JOURNAL_ASK,
                                       TX_KP_M_JOURNAL_SAME },
    [KST_PROG_MSG_JOURNAL_DONE]    = { TX_KP_M_JOURNAL_ASK,
                                       TX_KP_M_JOURNAL_DONE },
    [KST_PROG_MSG_JOURNAL_DIFF]    = { TX_KP_M_INCONSISTENT, TX_KP_M_DO_NOT_USE },
    [KST_PROG_MSG_FORGOTTEN]       = { TX_KP_M_FORGOTTEN, -1 },
    [KST_PROG_MSG_EDIT_HARD]       = { TX_KP_M_OUTSIDE, -1 },
    [KST_PROG_MSG_EDIT_LOCKED]     = { TX_KP_M_EDIT_LOCKED, -1 },
    [KST_PROG_MSG_NO_CHANGES]      = { TX_KP_M_NO_CHANGES, -1 },
    [KST_PROG_MSG_NEED_ENABLE]     = { TX_KP_M_NEED_ENABLE, -1 },
    [KST_PROG_MSG_NEED_READ]       = { TX_KP_M_NEED_READ, -1 },
    [KST_PROG_MSG_NEED_PORT]       = { TX_KP_M_NEED_PORT, -1 },
    [KST_PROG_MSG_NO_RESTORE]      = { TX_KP_M_NO_RESTORE, -1 },
    [KST_PROG_MSG_RESTORE_REFUSED] = { TX_KP_M_RESTORE_REFUSED, -1 },
    [KST_PROG_MSG_STOPPED]         = { TX_KP_M_STOPPED, -1 },
    [KST_PROG_MSG_TIMEOUT]         = { TX_KP_M_TIMEOUT, -1 },
    [KST_PROG_MSG_JOURNAL_OTHER]   = { TX_KP_M_JOURNAL_OTHER,
                                       TX_KP_M_JOURNAL_OTHER_2 },
    [KST_PROG_MSG_CARD_FULL]       = { TX_KP_M_CARD_FULL, -1 },
    [KST_PROG_MSG_CARD_WRITE]      = { TX_KP_M_CARD_WRITE, -1 },
    [KST_PROG_MSG_CARD_READ]       = { TX_KP_M_CARD_READ, -1 },
    [KST_PROG_MSG_NO_FILES]        = { TX_KP_M_NO_FILES, -1 },
    [KST_PROG_MSG_NAME_BAD]        = { TX_KP_M_NAME_BAD, -1 },
    [KST_PROG_MSG_NAME_EXISTS]     = { TX_KP_M_NAME_EXISTS, -1 },
    [KST_PROG_MSG_LOAD_BAD]        = { TX_KP_M_LOAD_BAD, -1 },
    [KST_PROG_MSG_LOAD_CHECKSUM]   = { TX_KP_M_LOAD_CHECKSUM,
                                       TX_KP_M_LOAD_CHECKSUM_2 },
    [KST_PROG_MSG_LOAD_NEWER]      = { TX_KP_M_LOAD_NEWER, -1 },
    [KST_PROG_MSG_LOAD_TYPE]       = { TX_KP_M_LOAD_TYPE, -1 },
    [KST_PROG_MSG_LOAD_VALUE]      = { TX_KP_M_LOAD_VALUE, -1 },
    [KST_PROG_MSG_LOAD_REFUSED]    = { TX_KP_M_LOAD_REFUSED, -1 },
    [KST_PROG_MSG_LOAD_SAME]       = { TX_KP_M_LOAD_SAME, -1 },
    [KST_PROG_MSG_LOAD_SOFT]       = { TX_KP_M_LOAD_SOFT, -1 },
    [KST_PROG_MSG_LOADED]          = { TX_KP_M_LOADED, -1 },
    [KST_PROG_MSG_LOADED_EDITED]   = { TX_KP_M_LOADED, TX_KP_FILE_EDITED },
    [KST_PROG_MSG_LOADED_UNTYPED]  = { TX_KP_M_LOADED, TX_KP_FILE_UNTYPED },
    [KST_PROG_MSG_NEED_TARGET]     = { TX_KP_NEED_TARGET, TX_KP_NEED_TARGET_2 },
    [KST_PROG_MSG_LEAVE_SUPPLY]    = { TX_KP_M_LEAVE_SUPPLY,
                                       TX_KP_M_LEAVE_SUPPLY_2 },
    [KST_PROG_MSG_LEFT_NO_WAIT]    = { TX_KP_M_LEFT, TX_KP_M_LEFT_NO_WAIT },
    [KST_PROG_MSG_LEFT_DOUBT]      = { TX_KP_M_LEFT, TX_KP_M_LEFT_DOUBT },
    [KST_PROG_MSG_LEAVE_CUT]       = { TX_KP_M_LEAVE_CUT, -1 },
    [KST_PROG_MSG_NEED_DISARM]     = { TX_KP_M_NEED_DISARM, -1 },
    [KST_PROG_MSG_BACKUP_OTHER]    = { TX_KP_M_BACKUP_OTHER,
                                       TX_KP_M_BACKUP_OTHER_2 },
    [KST_PROG_MSG_SESSION_ENDED]   = { TX_KP_M_SESSION_ENDED,
                                       TX_KP_M_SESSION_ENDED_2 },
    [KST_PROG_MSG_UNKNOWN]         = { TX_KP_M_UNKNOWN_CODE, -1 },
    [KST_PROG_MSG_CARD_DENIED]     = { TX_KP_FILE_DENIED, -1 },
    [KST_PROG_MSG_SUPPLY_CAPS]     = { TX_KP_M_SUPPLY_CAPS,
                                       TX_KP_M_SUPPLY_CAPS_2 },
    [KST_PROG_MSG_NEED_TYPE]       = { TX_KP_M_NEED_TYPE, -1 },
    [KST_PROG_MSG_CYCLE_CUT]       = { TX_KP_M_CYCLE_CUT, -1 },
    [KST_PROG_MSG_LEFT_CYCLED]     = { TX_KP_M_LEFT, TX_KP_M_LEFT_CYCLED },
    [KST_PROG_MSG_LEFT_NOTE]       = { TX_KP_M_LEFT, TX_KP_M_LEFT_NOTE },
    [KST_PROG_MSG_LEFT_CYCLED_OLD] = { TX_KP_M_LEFT_CYCLED,
                                       TX_KP_M_CYCLED_NO_WAIT },
    [KST_PROG_MSG_OFF_ASKED]       = { TX_PROG_ST_OFF, -1 },
};
_Static_assert(KST_PROG_MSG_OFF_ASKED < KST_PROG_MSG_START,
               "the fixed messages end below the start results");
/* KP_M_ACT_AT_LEAVE and KP_M_LEFT_CYCLED name the off time. */
_Static_assert(KST_PORT_RAIL_OFF_MS == 1000u,
               "the texts of the supply cycle name 1s");
/** @brief The number of rows in k_fixed. */
#define FIXED_COUNT ((unsigned)(sizeof(k_fixed) / sizeof(k_fixed[0])))

/** @brief Text of each kst_link_start_t result. */
static const int16_t k_start[] = {
    [KST_LINK_START_OK]        = TX_KP_ST_OK,
    [KST_LINK_START_DOWN]      = TX_KP_ST_DOWN,
    [KST_LINK_START_NO_PAGE]   = TX_KP_ST_NO_PAGE,
    [KST_LINK_START_BUSY]      = TX_KP_ST_BUSY,
    [KST_LINK_START_ARG]       = TX_KP_ST_ARG,
    [KST_LINK_START_NO_ENABLE] = TX_KP_M_NEED_ENABLE,
    [KST_LINK_START_NO_IMAGE]  = TX_KP_M_NEED_READ,
    [KST_LINK_START_NO_OP]     = TX_KP_ST_NO_OP,
    [KST_LINK_START_ERROR]     = TX_PROG_ST_ERROR,
    [KST_LINK_START_MOVED]     = TX_PROG_ST_MOVED,
};
/** @brief The number of rows in k_start. */
#define START_COUNT ((unsigned)(sizeof(k_start) / sizeof(k_start[0])))

/** @brief Text of each kst_link_outcome_t. */
static const int16_t k_out[] = {
    [KST_LINK_OUT_NONE]      = TX_KP_O_NONE,
    [KST_LINK_OUT_DONE]      = TX_KP_O_DONE,
    [KST_LINK_OUT_REFUSED]   = TX_KP_O_REFUSED,
    [KST_LINK_OUT_NACK]      = TX_KP_O_NACK,
    [KST_LINK_OUT_NO_ANSWER] = TX_KP_O_NO_ANSWER,
    [KST_LINK_OUT_RESTARTED] = TX_KP_O_RESTARTED,
    [KST_LINK_OUT_DROPPED]   = TX_KP_O_DROPPED,
};
/** @brief The number of rows in k_out. */
#define OUT_COUNT ((unsigned)(sizeof(k_out) / sizeof(k_out[0])))

/** @brief Text of each LINK_KST_REF_* refusal. */
static const int16_t k_ref[] = {
    [LINK_KST_REF_NONE]            = TX_KP_O_DONE,
    [LINK_KST_REF_BUSY]            = TX_KP_R_BUSY,
    [LINK_KST_REF_PORT]            = TX_KP_R_PORT,
    [LINK_KST_REF_UNSAFE]          = TX_KP_R_UNSAFE,
    [LINK_KST_REF_NOT_PROGRAMMING] = TX_KP_R_NOT_PROGRAMMING,
    [LINK_KST_REF_NO_ENABLE]       = TX_KP_M_NEED_ENABLE,
    [LINK_KST_REF_STAGED]          = TX_KP_R_STAGED,
    [LINK_KST_REF_START]           = TX_KP_R_START,
    [LINK_KST_REF_MUST_READ]       = TX_KP_R_MUST_READ,
    [LINK_KST_REF_NO_IMAGE]        = TX_KP_M_NEED_READ,
    [LINK_KST_REF_PLAN_RULES]      = TX_KP_R_PLAN_RULES,
    [LINK_KST_REF_PLAN_R00]        = TX_KP_R_PLAN_R00,
    [LINK_KST_REF_PLAN_PAIRING]    = TX_KP_R_PLAN_PAIRING,
    [LINK_KST_REF_PLAN_NO_PATH]    = TX_KP_R_PLAN_NO_PATH,
    [LINK_KST_REF_NO_PIN]          = TX_KP_R_NO_PIN,
    [LINK_KST_REF_SUPPLY_RANGE]    = TX_KP_R_SUPPLY_RANGE,
    [LINK_KST_REF_NO_SUPPLY]       = TX_KP_R_NO_SUPPLY,
    [LINK_KST_REF_LEAVE_MS]        = TX_KP_R_LEAVE_MS,
    [LINK_KST_REF_LOCKED]          = TX_KP_R_LOCKED,
    [LINK_KST_REF_SUPPLY_LOW]      = TX_KP_R_SUPPLY_LOW,
};
/** @brief The number of rows in k_ref. */
#define REF_COUNT ((unsigned)(sizeof(k_ref) / sizeof(k_ref[0])))

/** @brief Text of each KST_SES_* session result. */
static const int16_t k_ses[] = {
    [KST_SES_OK]               = TX_KP_O_DONE,
    [KST_SES_BUSY]             = TX_KP_ST_BUSY,
    [KST_SES_ERR_BUSY]         = TX_KP_S_BUSY,
    [KST_SES_ERR_ARG]          = TX_KP_S_ARG,
    [KST_SES_ERR_NO_SERVO]     = TX_KP_S_NO_SERVO,
    [KST_SES_ERR_NOT_IN_MODE]  = TX_KP_S_NOT_IN_MODE,
    [KST_SES_ERR_READ]         = TX_KP_S_READ,
    [KST_SES_ERR_NO_BACKUP]    = TX_KP_S_NO_BACKUP,
    [KST_SES_ERR_FINGERPRINT]  = TX_KP_M_READ_ONLY,
    [KST_SES_ERR_LOCKED]       = TX_KP_S_LOCKED,
    [KST_SES_ERR_BAD_PLAN]     = TX_KP_S_BAD_PLAN,
    [KST_SES_ERR_UNCONFIRMED]  = TX_KP_S_UNCONFIRMED,
    [KST_SES_ERR_CHANGED]      = TX_KP_S_CHANGED,
    [KST_SES_ERR_WRITE_FAILED] = TX_KP_S_WRITE_FAILED,
    [KST_SES_ERR_ROLLED_BACK]  = TX_KP_S_ROLLED_BACK,
    [KST_SES_ERR_TORN]         = TX_KP_S_TORN,
    [KST_SES_ERR_UNINTENDED]   = TX_KP_S_UNINTENDED,
    [KST_SES_ERR_VERIFY]       = TX_KP_S_VERIFY,
    [KST_SES_ERR_DRIVER]       = TX_KP_S_DRIVER,
    [KST_SES_ERR_ABORTED]      = TX_KP_S_ABORTED,
    [KST_SES_ERR_NO_PLAN]      = TX_KP_R_PLAN_NO_PATH,
    [LINK_KST_RESULT_SUPPLY]   = TX_KP_S_SUPPLY,
    [LINK_KST_RESULT_NO_PATH]  = TX_KP_R_PLAN_NO_PATH,
    [LINK_KST_RESULT_TOO_COMPLEX] = TX_KP_S_TOO_COMPLEX,
};
/** @brief The number of rows in k_ses. */
#define SES_COUNT ((unsigned)(sizeof(k_ses) / sizeof(k_ses[0])))

const int16_t kpn_rule[KST_RULE_COUNT] = {
    [KST_H_DUTY_HIGH]          = TX_KP_H_DUTY_HIGH,
    [KST_H_DUTY_LOW]           = TX_KP_H_DUTY_LOW,
    [KST_H_DUTY_COPY]          = TX_KP_H_DUTY_COPY,
    [KST_H_BOOST_HIGH]         = TX_KP_H_BOOST_HIGH,
    [KST_H_STRETCH_INDEX]      = TX_KP_H_STRETCH_INDEX,
    [KST_H_SPD_HIGH]           = TX_KP_H_SPD_HIGH,
    [KST_H_SPD_SEL_LOW_SPD]    = TX_KP_H_SPD_SEL_LOW_SPD,
    [KST_H_UNCONT_POS_LOW]     = TX_KP_H_UNCONT_POS_LOW,
    [KST_H_UNCONT_POS_HIGH]    = TX_KP_H_UNCONT_POS_HIGH,
    [KST_H_UNCONT_POS_SPAN]    = TX_KP_H_UNCONT_POS_SPAN,
    [KST_H_UNCONT_TIME_LOW]    = TX_KP_H_UNCONT_TIME_LOW,
    [KST_H_UNCONT_TIME_HIGH]   = TX_KP_H_UNCONT_TIME_HIGH,
    [KST_H_LOWER_LOW]          = TX_KP_H_LOWER_LOW,
    [KST_H_LOWER_MARGIN]       = TX_KP_H_LOWER_MARGIN,
    [KST_H_UPPER_HIGH]         = TX_KP_H_UPPER_HIGH,
    [KST_H_UPPER_MARGIN]       = TX_KP_H_UPPER_MARGIN,
    [KST_H_SPAN]               = TX_KP_H_SPAN,
    [KST_H_NEUTRAL_LOW]        = TX_KP_H_NEUTRAL_LOW,
    [KST_H_NEUTRAL_HIGH]       = TX_KP_H_NEUTRAL_HIGH,
    [KST_H_LEFT_ZERO]          = TX_KP_H_LEFT_ZERO,
    [KST_H_RIGHT_ZERO]         = TX_KP_H_RIGHT_ZERO,
    [KST_H_GYRO_MODE]          = TX_KP_H_GYRO_MODE,
    [KST_H_LOCKED]             = TX_KP_H_LOCKED,
    [KST_H_NEVER]              = TX_KP_H_NEVER,
    [KST_S_DUTY_RAISED]        = TX_KP_W_DUTY_RAISED,
    [KST_S_DUTY_BELOW_HALF]    = TX_KP_W_DUTY_BELOW_HALF,
    [KST_S_BOOST_RAISED]       = TX_KP_W_BOOST_RAISED,
    [KST_S_STRETCH_RAISED]     = TX_KP_W_STRETCH_RAISED,
    [KST_S_SOFT_START_OFF]     = TX_KP_W_SOFT_START_OFF,
    [KST_S_SPD_SEL_ON]         = TX_KP_W_SPD_SEL_ON,
    [KST_S_SPD_SLOW]           = TX_KP_W_SPD_SLOW,
    [KST_S_DEAD_BAND_NARROWED] = TX_KP_W_DEAD_BAND_NARROWED,
    [KST_S_DEAD_BAND_BELOW_1US] = TX_KP_W_DEAD_BAND_BELOW_1US,
    [KST_S_ALLOW_UNCONT_ON]    = TX_KP_W_ALLOW_UNCONT_ON,
    [KST_S_UNCONT_POS_FAR]     = TX_KP_W_UNCONT_POS_FAR,
    [KST_S_UNCONT_TIME_SHORT]  = TX_KP_W_UNCONT_TIME_SHORT,
    [KST_S_LOWER_NEAR]         = TX_KP_W_END_NEAR,
    [KST_S_LOWER_MOVED]        = TX_KP_W_END_MOVED,
    [KST_S_UPPER_NEAR]         = TX_KP_W_END_NEAR,
    [KST_S_UPPER_MOVED]        = TX_KP_W_END_MOVED,
    [KST_S_NEUTRAL_MOVED]      = TX_KP_W_NEUTRAL_MOVED,
    [KST_S_REVERSION_CHANGED]  = TX_KP_W_REVERSION_CHANGED,
    [KST_S_LEFT_RAISED]        = TX_KP_W_ANGLE_RAISED,
    [KST_S_LEFT_SMALL]         = TX_KP_W_ANGLE_SMALL,
    [KST_S_RIGHT_RAISED]       = TX_KP_W_ANGLE_RAISED,
    [KST_S_RIGHT_SMALL]        = TX_KP_W_ANGLE_SMALL,
    [KST_S_GYRO_CHANGED]       = TX_KP_W_GYRO_CHANGED,
    [KST_S_NARROW_BAND_GAIN]   = TX_KP_W_NARROW_BAND_GAIN,
    [KST_S_HIGH_DUTY_TRAVEL]   = TX_KP_W_HIGH_DUTY_TRAVEL,
};

/* ----------------------------------------------------------------- messages */

const char *kst_panel_rule_text(unsigned rule)
{
    return rule < (unsigned)KST_RULE_COUNT
               ? ui_tr((ui_text_id_t)kpn_rule[rule]) : TR(KP_M_OUTSIDE);
}

/**
 * @brief A session result that leaves a servo nobody should use.
 * @param id a KST_PROG_MSG_* id
 * @return true for a torn, an unintended or an unverified write
 */
static bool do_not_use(unsigned id)
{
    return id == KST_PROG_MSG_SES + (unsigned)KST_SES_ERR_TORN
        || id == KST_PROG_MSG_SES + (unsigned)KST_SES_ERR_UNINTENDED
        || id == KST_PROG_MSG_SES + (unsigned)KST_SES_ERR_VERIFY;
}

/**
 * @brief Whether message @p id ends a write to the servo: a write, a
 *        restore, a pairing release, or a check after one.
 *
 * @param id the message id
 * @return true for those messages
 */
static bool wrote(unsigned id)
{
    return id == KST_PROG_MSG_WRITTEN || id == KST_PROG_MSG_RESTORED
        || id == KST_PROG_MSG_RELEASED || id == KST_PROG_MSG_VERIFIED;
}

/* The lines that count: 1 has its own text. */
void kpn_stay_line(char *out, unsigned n)
{
    if (n == 1u) {
        snprintf(out, KST_PANEL_LINE, "%s", TR(KP_STAY_ONE));
    } else {
        snprintf(out, KST_PANEL_LINE, TR(KP_STAY), n);
    }
}

/* A line of the interrupted write's record, kst_prog_journal_arg() in
 * @p arg: it names the place the write went through by its pin, and the
 * port when the record holds no pin. */
void kpn_journal_line(char *out, int text, unsigned arg)
{
    const unsigned pin1 = (arg >> 8) & 0xFFu;
    const unsigned node = (arg >> 4) & 0xFu;
    const port_place_t place = {
        .node = (node == KST_PROG_ARG_NODE_OPEN) ? PORT_NAME_NODE_OPEN
                                                 : (uint8_t)node,
        /* The wire is the servo's: a pin known names a bench port. */
        .port = (pin1 != 0u && node == 0u) ? 0u : (uint8_t)(arg & 0xFu),
        .gpio = (pin1 != 0u) ? (uint8_t)(pin1 - 1u) : PORT_NAME_NO_PIN,
    };
    char at[PORT_NAME_SESSION_SIZE];

    port_name_session(place, PORT_NAME_SHORT, at, sizeof(at));
    snprintf(out, KST_PANEL_LINE,
             text == TX_KP_M_JOURNAL_ASK       ? TR(KP_M_JOURNAL_ASK)
             : text == TX_KP_M_JOURNAL_OTHER_2 ? TR(KP_M_JOURNAL_OTHER_2)
                                               : TR(KP_M_JOURNAL_2),
             at);
}

/* What an edited file is, with the fields it gives a value for where the
 * card's side counted them. */
void kpn_kind_line(char *out, int text)
{
    unsigned fields = 0;
    const unsigned named = kst_prog_load_named(&k.prog, &fields);

    if (fields == 0u) {
        snprintf(out, KST_PANEL_LINE, "%s", ui_tr((ui_text_id_t)text));
    } else if (text == TX_KP_FILE_EDITED) {
        snprintf(out, KST_PANEL_LINE, TR(KP_FILE_EDITED_N), named, fields);
    } else {
        snprintf(out, KST_PANEL_LINE, TR(KP_FILE_UNTYPED_N), named, fields);
    }
}

/**
 * @brief Writes the line that says how many values stay as they are after a
 *        file load.
 * @param out takes the line, KST_PANEL_LINE bytes
 * @param n how many values
 */
static void file_stay_line(char *out, unsigned n)
{
    if (n == 1u) {
        snprintf(out, KST_PANEL_LINE, "%s", TR(KP_FILE_STAY_ONE));
    } else {
        snprintf(out, KST_PANEL_LINE, TR(KP_FILE_STAY), n);
    }
}

void kpn_write_n(char *out, size_t size, unsigned n)
{
    if (n == 1u) {
        snprintf(out, size, "%s", TR(KP_WRITE_ONE));
    } else {
        snprintf(out, size, TR(KP_WRITE_N), n);
    }
}

int kst_panel_message_lines(const kst_prog_msg_t *m,
                            char out[KST_PANEL_MSG_LINES][KST_PANEL_LINE])
{
    const unsigned id = m->id;
    const unsigned arg = m->arg;
    int16_t first = -1, second = -1;
    int n = 0;

    if (id == KST_PROG_MSG_NONE) {
        return 0;
    }
    if (id == KST_PROG_MSG_EDIT_HARD) {
        snprintf(out[n++], KST_PANEL_LINE, "%s", kst_panel_rule_text(arg));
        return n;
    }
    if (id == KST_PROG_MSG_LOAD_BAD && arg != 0u) {
        snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_LOAD_LINE), arg);
        return n;
    }
    if (id == KST_PROG_MSG_LOAD_VALUE) {
        const char *name = kpn_field_name(m->reg);

        if (name != NULL) {
            snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_LOAD_VALUE), arg, name);
        } else {
            snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_LOAD_VALUE_ANY), arg);
        }
        return n;
    }
    if (id == KST_PROG_MSG_CARD_NONE) {
        first = (int16_t)kpn_card_text_id(UI_CARD_AT_KP_MSG);
    } else if (id < FIXED_COUNT) {
        first = k_fixed[id][0];
        second = (int16_t)prog_choice_text(k_fixed[id][1]);
        if (id == KST_PROG_MSG_CYCLE_CUT) {
            /* The supply the port cycled, by name. */
            first = prog_node_k() != 0u ? (int16_t)TX_KP_M_CYCLE_CUT_NODE
                  : prog_node_fixed_5v() >= 0 ? (int16_t)TX_KP_M_CYCLE_CUT_5V
                                              : first;
        }
    } else if (id >= KST_PROG_MSG_SES && id - KST_PROG_MSG_SES < SES_COUNT) {
        first = k_ses[id - KST_PROG_MSG_SES];
        if (arg != 0u && (first == TX_KP_S_WRITE_FAILED
                          || first == TX_KP_S_ROLLED_BACK)) {
            /* Writes before the one that failed are on the servo. */
            first = TX_KP_S_WRITE_PART;
        }
        if (id == KST_PROG_MSG_SES + (unsigned)KST_SES_ERR_FINGERPRINT) {
            second = TX_KP_M_READ_ONLY_2;
        } else if (id == KST_PROG_MSG_SES + (unsigned)KST_SES_ERR_LOCKED) {
            second = TX_KP_S_LOCKED_2;
        } else if (id == KST_PROG_MSG_SES + LINK_KST_RESULT_TOO_COMPLEX) {
            second = TX_KP_S_TOO_COMPLEX_2;
        } else if (do_not_use(id)) {
            second = TX_KP_M_DO_NOT_USE;
        }
    } else if (id >= KST_PROG_MSG_REF && id - KST_PROG_MSG_REF < REF_COUNT) {
        first = k_ref[id - KST_PROG_MSG_REF];
        if (id == KST_PROG_MSG_REF + (unsigned)LINK_KST_REF_UNSAFE) {
            /* A node port's IOmcu is the node's: the band's faults are not
             * its own, STOP's reset does not reach it, ARM's CLEAR does.
             * No CLEAR lifts this bench's heartbeat fault.  ARM is refused while
             * the session holds the port: it is left first. */
            first = prog_node_k() != 0u
                      ? (int16_t)(kst_panel_holds_port()
                                      ? TX_KP_R_UNSAFE_NODE_HELD
                                      : TX_KP_R_UNSAFE_NODE)
                  : supply_refusal_no_beat() ? (int16_t)supply_refusal_beat_line()
                                             : first;
        }
        if (id == KST_PROG_MSG_REF + (unsigned)LINK_KST_REF_LOCKED) {
            /* Only a port with a PD mini is asked to leave in doubt. */
            second = TX_KP_M_LEAVE_SUPPLY_2;
        }
    } else if (id >= KST_PROG_MSG_OUT && id - KST_PROG_MSG_OUT < OUT_COUNT) {
        first = k_out[id - KST_PROG_MSG_OUT];
        if (first == TX_KP_O_RESTARTED) {
            /* With no PD mini the servo is in programming mode still. */
            second = TX_KP_O_RESTARTED_2;
        }
    } else if (id >= KST_PROG_MSG_START
               && id - KST_PROG_MSG_START < START_COUNT) {
        first = k_start[id - KST_PROG_MSG_START];
    }
    /* A number the tables leave out between two names has no line. */
    if (first <= 0) {
        snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_UNKNOWN), id);
        return n;
    }
    /* The lines with a conversion are formatted by name, so that
     * tools/check_formats.py holds each to its argument. */
    switch (first) {
    case TX_KP_M_JOURNAL_ASK:
        kpn_journal_line(out[n++], first, arg);
        break;
    case TX_KP_M_WRITTEN:
        if (arg == 1u) {
            snprintf(out[n++], KST_PANEL_LINE, "%s", TR(KP_M_WRITTEN_ONE));
        } else {
            snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_WRITTEN), arg);
        }
        break;
    case TX_KP_M_VERIFY_DIFF:
        if (arg == 1u) {
            snprintf(out[n++], KST_PANEL_LINE, "%s",
                     TR(KP_M_VERIFY_DIFF_ONE));
        } else {
            snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_VERIFY_DIFF), arg);
        }
        break;
    case TX_KP_O_NACK:
        snprintf(out[n++], KST_PANEL_LINE, TR(KP_O_NACK), arg);
        break;
    case TX_KP_M_UNKNOWN_CODE:
        snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_UNKNOWN_CODE), arg);
        break;
    case TX_KP_S_SUPPLY:
        snprintf(out[n++], KST_PANEL_LINE, TR(KP_S_SUPPLY),
                 (unsigned)KST_PORT_SUPPLY_MS);
        break;
    case TX_KP_M_SAVED:
        snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_SAVED),
                 kpn_shown(kst_prog_card_name(&k.prog)));
        break;
    case TX_KP_M_LOAD_TYPE:
        snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_LOAD_TYPE), arg & 0xFFu,
                 arg >> 8);
        break;
    case TX_KP_M_LOAD_SAME:
        snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_LOAD_SAME),
                 kpn_shown(kst_prog_card_name(&k.prog)));
        break;
    case TX_KP_M_LOADED:
        if ((arg & 0xFFu) == 1u) {
            snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_LOADED_ONE),
                     kpn_shown(kst_prog_card_name(&k.prog)));
        } else {
            snprintf(out[n++], KST_PANEL_LINE, TR(KP_M_LOADED),
                     kpn_shown(kst_prog_card_name(&k.prog)), arg & 0xFFu);
        }
        break;
    default:
        snprintf(out[n++], KST_PANEL_LINE, "%s",
                 ui_tr((ui_text_id_t)first));
        break;
    }
    if (id == KST_PROG_MSG_RESTORE_REFUSED
        || id == KST_PROG_MSG_LOAD_REFUSED) {
        snprintf(out[n++], KST_PANEL_LINE, "%s", kst_panel_rule_text(arg));
    } else if (id == KST_PROG_MSG_NO_RESTORE && arg != 0u) {
        kpn_stay_line(out[n++], arg);
    } else if (id == KST_PROG_MSG_LOAD_SAME && arg != 0u) {
        file_stay_line(out[n++], arg);
    }
    if (second == TX_KP_M_JOURNAL_2 || second == TX_KP_M_JOURNAL_OTHER_2) {
        kpn_journal_line(out[n++], second, arg);
    } else if (second == TX_KP_FILE_EDITED || second == TX_KP_FILE_UNTYPED) {
        kpn_kind_line(out[n++], second);
    } else if (second >= 0) {
        snprintf(out[n++], KST_PANEL_LINE, "%s",
                 ui_tr((ui_text_id_t)second));
    }
    if (first == TX_KP_M_LOADED && n < KST_PANEL_MSG_LINES) {
        if ((arg >> 8) != 0u) {
            file_stay_line(out[n++], arg >> 8);
        } else if (second < 0) {
            snprintf(out[n++], KST_PANEL_LINE, "%s", TR(KP_EDIT_NOTE_2));
        }
    }
    if (wrote(id) && kst_prog_cycle_owed(&k.prog)
        && n < KST_PANEL_MSG_LINES) {
        /* A written value acts after the servo's next power-up: LEAVE
         * makes it with a PD mini, the operator without one. */
        snprintf(out[n++], KST_PANEL_LINE, "%s",
                 kst_prog_leave_cycles(&k.prog) ? TR(KP_M_ACT_AT_LEAVE)
                                                : TR(KP_M_LEFT_NOTE));
    }
    if (id >= KST_PROG_MSG_SES && m->reg != 0xFFu && n < KST_PANEL_MSG_LINES) {
        if (arg == 1u) {
            snprintf(out[n++], KST_PANEL_LINE, TR(KP_AT_REG_ONE),
                     (unsigned)m->reg);
        } else {
            snprintf(out[n++], KST_PANEL_LINE, TR(KP_AT_REG),
                     (unsigned)m->reg, arg);
        }
    }
    return n;
}

/* ------------------------------------------------------------ the screen */

bool kpn_switches_supply(void)
{
    return prog_node_fixed_5v() >= 0 || kpn_flag(LINK_KS_F_RAIL);
}

/**
 * @brief Why CONNECT starts nothing, by the READY row it belongs to.  With
 *        no port state from the IOmcu the choice and the node are looked at
 *        too: each names a second row.
 * @param p   the programmer
 * @param st  its state
 * @param out receives the reason and its part
 */
static void refusal(const kst_prog_t *p, kst_prog_state_t st,
                    prog_session_t *out)
{
    switch (st) {
    case KST_PROG_DOWN:
        out->servo_why = TR(KP_ST_DOWN);
        break;
    case KST_PROG_NO_PAGE:
        out->servo_why = TR(KP_ST_NO_PAGE);
        break;
    case KST_PROG_SYNC:
        out->servo_why = TR(KP_STATE_SYNC);
        break;
    case KST_PROG_PWM: {
        const char *why = kpn_connect_why();
        const unsigned m = (unsigned)kst_prog_connect_gate(p, kpn_port_no());
        const bool no_pin =
            m == KST_PROG_MSG_REF + (unsigned)LINK_KST_REF_NO_PIN;
        const bool input = why == prog_node_input_why();
        const bool supply = input
                            || m == (unsigned)KST_PROG_MSG_SUPPLY_CAPS
                            || m == KST_PROG_MSG_REF
                                        + (unsigned)LINK_KST_REF_SUPPLY_LOW;
        const bool choice = prog_node_why() != NULL
                            || (!kpn_on_port() && prog_node_k() == 0u);
        if (kpn_connect_waits()) {
            out->port_why = TR(OUT_PORT_NOT_READ);
        } else if (why == NULL) {
            break;
        } else if (!input
                   && (choice || no_pin
                       || m == (unsigned)KST_PROG_MSG_NEED_TARGET)) {
            out->port_why = !choice && no_pin ? TR(KP_R_NO_PIN) : why;
        } else if (supply) {
            out->supply_why = why;
        } else {
            out->servo_why = why;
        }
        break;
    }
    default:
        break;
    }
    if (out->servo_why != NULL && out->port_why == NULL) {
        out->port_why = prog_node_k() != 0u        ? prog_node_why()
                        : !prog_choice_wanted() ? prog_choice_no_session()
                                                : NULL;
    }
    if (prog_node_k() != 0u && out->port_why != NULL) {
        out->servo_why = NULL;      /* the node's: one cause, PORT's row */
    }
    out->why = out->port_why != NULL     ? out->port_why
               : out->supply_why != NULL ? out->supply_why
                                         : out->servo_why;
}

void kst_panel_session(prog_session_t *out)
{
    const kst_prog_t *p = &k.prog;
    const kst_prog_state_t st = kst_prog_state(p);
    const row_t *w = kpn_row_at(PG_SERVO, 3, 1);

    memset(out, 0, sizeof(*out));
    /* The supply the state line names before CONNECT (kst_panel_draw.c). */
    if (!kpn_switches_supply()) {
        out->supply = (uint8_t)PROG_SES_AS_IS;
        out->by_hand = true;
    } else if (prog_node_fixed_5v() >= 0) {
        out->supply = (uint8_t)PROG_SES_5V;
    } else {
        out->supply = (uint8_t)PROG_SES_PD_MINI;
        out->mv = kst_prog_supply_mv(p);
        out->ma = kst_prog_supply_ma(p);
    }
    refusal(p, st, out);
    out->held = kst_panel_holds_port();
    out->busy = st == KST_PROG_ENTERING || st == KST_PROG_WORKING
                || st == KST_PROG_LEAVING || kpn_leave_waits(p)
                || kst_prog_card_busy(p);
    out->read = st == KST_PROG_PROGRAMMING && kst_prog_have_servo(p);
    if (out->read) {
        /* The type the operator chose, or 20k_sel's guess with its mark. */
        const char *t = kst_panel_button(PG_SERVO, 1, 1);

        if (t != NULL && strcmp(t, "--") != 0) {
            snprintf(out->servo, sizeof(out->servo), "%s", t);
        }
    }
    if (w != NULL) {
        snprintf(out->write, sizeof(out->write), "%s",
                 kst_panel_button(PG_SERVO, 3, 1));
        out->write_live = kpn_row_live(w);
    }
}
