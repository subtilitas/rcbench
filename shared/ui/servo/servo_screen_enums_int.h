/**
 * @file
 * @brief The SERVO screen's enumerations: the pages of rows and what a row
 * edits, what a press is on, what the choice list, the keypad and the
 * question are for, the runs' outboxes and the stages of TEST's restore.
 *
 * They name the values of the fields of servo_screen_int.h's state.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/* --- the pages of rows and the hub's list -------------------------------- */

/** @brief The pages of rows (ov_row_t): the servo profile's, which the hub's
 *         SETTINGS list edits without a page of its own, and KST's EXPERT
 *         MODE.  TEST's and LIMIT RUN's settings are lists
 *         (servo_test_list.c, servo_lists.c). */
enum {
    PG_OUTPUT = 0,     /**< the servo profile's rows, which the hub's SETTINGS
                            edits */
    PG_COUNT,          /**< how many pages the hub's SETTINGS edits */
    PG_KST = PG_COUNT  /**< KST EXPERT MODE's page, from the footer's SETTINGS
                            on KST */
};

/** @brief Which page of rows shows, one level down from its screen.  The
 *         numbers are the ones servo_screen_run_settings() hands out. */
enum {
    RL_NONE = 0, /**< no page of rows over the screen */
    RL_KST = 1   /**< KST EXPERT MODE's page */
};

/** @brief What a settings row edits. */
enum {
    R_TYPE = 0,   /**< the servo type */
    R_RATE,       /**< the PWM rate, Hz */
    R_MIN,        /**< the lowest pulse, us */
    R_CENTER,     /**< the center pulse, us */
    R_MAX,        /**< the highest pulse, us */
    R_TRIM,       /**< the trim, us */
    R_TRAVEL,     /**< the travel, degrees */
    R_REVERSE,    /**< the direction */
    R_SETTING,    /**< a setting of the settings table, by its id */
    R_TEXT,       /**< the DUT name, a text setting */
    R_HV,         /**< HV SERVO: the TEST steps of 7.4V and 8.4V */
    R_KST_EXPERT  /**< KST EXPERT MODE, ON with a 2s hold */
};

/** @brief The profile's rows in the hub's list: OUTPUT, TYPE, FRAME RATE,
 *         PULSE MIN, CENTER and MAX, TRIM, TRAVEL, REVERSE, HV SERVO, then
 *         DUT, its NAME, RUN NOTE and REPORT. */
enum {
    SVS_PROF_OUTPUT = 0, /**< the OUTPUT heading             */
    SVS_PROF_TYPE,       /**< TYPE                           */
    SVS_PROF_RATE,       /**< FRAME RATE                     */
    SVS_PROF_MIN,        /**< PULSE MIN                      */
    SVS_PROF_ROWS = 19   /**< the hub list's rows, the SERVO LABEL
                              block's 5 last                  */
};

/* --- presses, the choice list, the keypad and the question --------------- */

/** @brief What a press is on, in the pages and the panels they open. */
enum {
    OP_NONE = 0,      /**< no press taken */
    OP_ROW,           /**< a row of a page */
    OP_KEYPAD,        /**< the keypad */
    OP_TEXT,          /**< the text keyboard */
    OP_CHOICE,        /**< an entry of the list, by its index */
    OP_CHOICE_CANCEL, /**< the list's CANCEL */
    OP_WARN_APPLY,    /**< the warning's APPLY, a 2s hold */
    OP_WARN_CANCEL,   /**< the warning's CANCEL */
    OP_SUP_V,         /**< the voltage set point of the READY card's supply */
    OP_SUP_I,         /**< the current set point of the READY card's supply */
    OP_ASK_APPLY,     /**< the question's APPLY */
    OP_ASK_CANCEL,    /**< the question's CANCEL */
    OP_TEST_START,    /**< TEST's ARM + START */
    OP_LIM_START,     /**< LIMIT RUN's start */
    OP_RUN_CLOSE,     /**< CLOSE of a page of rows, back to its screen */
    OP_OPEN_CAPS,     /**< the supply's limits on TEST's page */
    OP_KST_EXPERT,    /**< the KST EXPERT MODE row */
    OP_GRAPH          /**< the graph's key */
};

/** @brief The footer's and the PORT button's presses. */
enum {
    FP_NONE = 0, /**< no footer press */
    FP_PORT,     /**< the PORT button */
    FP_SETTINGS, /**< the footer's SETTINGS */
    FP_TILE      /**< a tile of the hub */
};

/** @brief What the choice list chooses, the PORT button's port, the programmer
 *         family (servo_pick.c) and the angle source (servo_angle_pick.c)
 *         among them. */
enum {
    CH_NONE = 0,  /**< no target; never compared */
    CH_TYPE,      /**< the servo type */
    CH_RATE,      /**< the PWM rate */
    CH_ENUM,      /**< the value of an enumerated setting */
    CH_PORT,      /**< the PORT button's port */
    CH_FAMILY,    /**< the programmer family */
    CH_SERIES,    /**< the programmer's series */
    CH_ANGLE,     /**< the angle source */
    CH_ANGLE_FIX  /**< the fixed yaw axis, X or Y */
};

/** @brief What the keypad types. */
enum {
    KT_NONE = 0, /**< no keypad open */
    KT_MIN,      /**< the lowest pulse, us */
    KT_CENTER,   /**< the center pulse, us */
    KT_MAX,      /**< the highest pulse, us */
    KT_TRAVEL,   /**< the travel, degrees */
    KT_RATE,     /**< a PWM rate typed, Hz */
    KT_SETTING,  /**< a setting's value */
    KT_SUP_V,    /**< the supply's voltage set point */
    KT_SUP_I,    /**< the supply's current set point */
    KT_TRIM      /**< the trim, us */
};

/** @brief What the question or the HV warning applies. */
enum {
    ASK_SET = 0, /**< a set point typed on the SET row of LIVE, SWEEP or
                      RUDDER */
    ASK_ON,      /**< the supply's output switched on */
    ASK_TEST,    /**< the automatic test started with steps above 6.0V */
    ASK_RESTORE  /**< the operator's two set points put back onto the live
                      output a programming port left on */
};

/* --- the runs ------------------------------------------------------------ */

/** @brief The outboxes servo_screen_test_peek() hands out, in its order. */
enum {
    PEEK_TEST = 0, /**< TEST's outbox */
    PEEK_LIM,      /**< LIMIT RUN's outbox */
    PEEK_RAUTO     /**< RUDDER AUTO's outbox */
};

/** @brief The stages in which TEST's end puts SUPPLY's set points back
 *         (test_restore_service()). */
enum {
    RS_OFF_POSTED = 0, /**< the run's OFF is posted and not yet taken */
    RS_OFF_SENT,       /**< taken, waiting for the next frame */
    RS_SAMPLE,         /**< waiting for a sample taken since */
    RS_OFF_SEEN        /**< a sample showed the output off */
};
