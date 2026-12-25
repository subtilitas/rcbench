/**
 * @file kst_cut_record.h
 * @brief A record of an interrupted KST write, for the suites of the runs that
 *        do not start on its port.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdio.h>

#include "greatest.h"
#include "kst_panel.h"
#include "kst_prog.h"
#include "kst_sim.h"
#include "ui_text.h"

/** @brief The servo node's address the next records name, "" none. */
static const char *cut_addr = "";

/** @brief The record of a write that was cut, as the card has it.
 *  @param port the programming port, from 0  @param node the servo node's
 *  port, 0 the bench's, KST_PROG_NODE_OPEN as version 2 has it
 *  @param pin the port's GPIO, KST_PROG_NO_PIN not known  @param f the field it wrote */
static inline void cut_record(uint8_t port, uint8_t node, uint8_t pin,
                              kst_field_id_t f)
{
    static kst_prog_t w;
    char text[KST_PROG_FILE_MAX];
    kst_prog_init(&w);
    w.journal = true;
    w.journal_port = port;
    w.journal_pin = pin;
    w.journal_node = node;
    (void)snprintf(w.journal_addr, sizeof(w.journal_addr), "%s", cut_addr);
    w.journal_img = sim_bench_image();
    w.journal_target = w.journal_img;
    CHECK(kst_field_set(&w.journal_target, f,
                        (uint16_t)(kst_field_get(&w.journal_img, f) + 3u)));
    const size_t n = kst_prog_file_text(&w, text, sizeof(text));
    CHECK(kst_panel_file_load(text, n));
}

/** @brief Why a run on a port with such a record does not start.
 *  @param on the port as the line names it: P1, S3  @return it */
static inline const char *cut_why(const char *on)
{
    static char b[160];
    (void)snprintf(b, sizeof(b), TR(SV_CUT_WRITE), on);
    return b;
}
