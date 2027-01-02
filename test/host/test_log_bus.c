/**
 * @file
 * @brief The telemetry sensor's columns of a bench file (log_bus.h): a file
 *        with and without them, an unknown value as an empty cell and never
 *        a 0, the event row's width, and a line too short.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "log_bus.h"
#include "log_writer.h"

static char g_buf[8192];
static size_t g_len;

static int mem_write(void *ctx, const void *data, size_t len)
{
    (void)ctx;
    memcpy(g_buf + g_len, data, len);
    g_len += len;
    g_buf[g_len] = '\0';
    return (int)len;
}
static log_writer_t writer(void)
{
    const log_sink_t sink = { .write = mem_write };
    log_writer_t w;
    g_len = 0u;
    g_buf[0] = '\0';
    log_writer_init(&w, &sink);
    return w;
}
static log_bus_t sensor(void)
{
    return (log_bus_t){ .cols = true, .at = {
        .volt_ok = true, .curr_ok = true, .volts = 23.28f, .amps = 36.0f,
        .age_ms = 14u, .iv_mean = 100u, .iv_n = 50u } };
}
/* The separators of line @p k. */
static unsigned seps(unsigned k)
{
    const char *p = g_buf;
    unsigned n = 0u;
    while (k-- != 0u) {
        p = strchr(p, '\n') + 1;
    }
    for (; *p != '\0' && *p != '\n'; ++p) {
        n += *p == ';' ? 1u : 0u;
    }
    return n;
}
static const char *cells(const bustel_feed_t *f)
{
    static char line[64];
    int n = 0;
    memset(line, 0, sizeof(line));
    CHECK(log_bus_cells(line, sizeof(line), &n, ';', f));
    CHECK_EQ((size_t)n, strlen(line));
    return line;
}

TEST_CASE(an_unknown_value_is_an_empty_cell)
{
    log_bus_t b = sensor();
    CHECK_STR_EQ(cells(&b.at), ";23.28;36.00;14;100");
    b.at.volt_ok = false;
    CHECK_STR_EQ(cells(&b.at), ";;36.00;14;100");
    b.at.iv_n = 0u;
    CHECK_STR_EQ(cells(&b.at), ";;36.00;14;");
    b.at.curr_ok = false;
    CHECK_STR_EQ(cells(&b.at), ";;;;");
    CHECK_STR_EQ(cells(NULL), ";;;;");
}

TEST_CASE(a_measured_zero_is_written)
{
    log_bus_t b = sensor();
    b.at.amps = 0.0f;
    b.at.age_ms = 0u;
    CHECK_STR_EQ(cells(&b.at), ";23.28;0.00;0;100");
}

TEST_CASE(a_line_too_short_is_refused)
{
    const log_bus_t b = sensor();
    char line[20];
    int n = 0;
    CHECK(log_bus_cells(line, 20u, &n, ';', &b.at));   /* 19 and the end */
    n = 0;
    CHECK(!log_bus_cells(line, 19u, &n, ';', &b.at));
    n = 19;
    CHECK(!log_bus_cells(line, 19u, &n, ';', &b.at));
    n = -1;
    CHECK(!log_bus_cells(line, 20u, &n, ';', &b.at));
    CHECK(!log_bus_cells(NULL, 20u, &n, ';', &b.at));
    CHECK(!log_bus_cells(line, 20u, NULL, ';', &b.at));
    CHECK_STR_EQ(log_bus_head(LOG_BUS_COLS), "");
}

TEST_CASE(a_motor_file_has_them_before_source)
{
    log_writer_t w = writer();
    bench_state_t st;
    log_bus_t b = sensor();
    memset(&st, 0, sizeof(st));
    log_writer_set_bus(&w, &b);
    CHECK(log_writer_row(&w, 0.05f, &st));
    CHECK(strstr(g_buf, ";bus sensor voltage (V);bus sensor current (A);"
                        "bus sensor age (ms);bus sensor interval (ms);source;")
          != NULL);
    CHECK(strstr(g_buf, ";23.28;36.00;14;100;") != NULL);
    b.cols = false;                    /* the columns stay as they are */
    b.at.volt_ok = b.at.curr_ok = false;
    log_writer_set_bus(&w, &b);
    CHECK(log_writer_row(&w, 0.10f, &st));
    log_writer_set_bus(&w, NULL);
    CHECK(log_writer_row(&w, 0.15f, &st));
    CHECK(log_writer_event_row(&w, 0.20f));
    for (unsigned k = 1u; k < 5u; ++k) {
        CHECK_EQ(seps(k), seps(0u));
    }
    log_writer_set_bus(NULL, &b);
}

TEST_CASE(a_file_without_the_sensor_keeps_its_header)
{
    log_writer_t w = writer();
    bench_state_t st;
    log_bus_t b = sensor();
    memset(&st, 0, sizeof(st));
    CHECK(log_writer_servo_row(&w, 0.05f, &st, NULL, NULL));
    log_writer_set_bus(&w, &b);        /* switched on during the run */
    CHECK(log_writer_servo_row(&w, 0.10f, &st, NULL, NULL));
    CHECK(strstr(g_buf, "bus sensor") == NULL);
    CHECK_EQ(seps(2u), seps(0u));
}

int main(void)
{
    RUN(an_unknown_value_is_an_empty_cell);
    RUN(a_measured_zero_is_written);
    RUN(a_line_too_short_is_refused);
    RUN(a_motor_file_has_them_before_source);
    RUN(a_file_without_the_sensor_keeps_its_header);
    return test_summary("log_bus");
}
