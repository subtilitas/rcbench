/**
 * @file
 * @brief The Dial's STATUS value between its two tasks
 *         (firmware/dial/main/dial_status.c), on the critical section of
 *         nc_stub/.
 *
 * The failure this is about: a read by NimBLE's host task on one core while
 * the face task writes on the other gives the head of one STATUS with the
 * tail of the next.  The other task runs here at the only places it can: as
 * the section is entered and after it is left.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "dial_status.h"

static int      g_depth;       /**< sections open */
static int      g_sections;    /**< sections entered */
static uint8_t *g_other;       /**< the buffer the other task writes */
static uint8_t  g_other_enter; /**< with this as the section is entered */
static uint8_t  g_other_exit;  /**< and with this once it is left */

/** @brief The other task fills its buffer.  @param v the byte */
static void other(uint8_t v)
{
    if (g_other != NULL) {
        memset(g_other, v, DK_LEN_STATUS);
    }
}

void nc_stub_enter(portMUX_TYPE *m)
{
    (void)m;
    CHECK_EQ(g_depth, 0);
    other(g_other_enter);
    ++g_depth;
    ++g_sections;
}

void nc_stub_exit(portMUX_TYPE *m)
{
    (void)m;
    CHECK_EQ(g_depth, 1);
    --g_depth;
    other(g_other_exit);
}

/** @brief Whether every byte is @p v. */
static bool all(const uint8_t *b, uint8_t v)
{
    for (size_t i = 0; i < DK_LEN_STATUS; ++i) {
        if (b[i] != v) {
            return false;
        }
    }
    return true;
}

TEST_CASE(nothing_is_kept_before_the_first_and_a_longer_one_is_refused)
{
    uint8_t out[DK_LEN_STATUS];
    uint8_t big[DK_LEN_STATUS + 1u] = { 0 };
    CHECK_EQ(dial_status_get(out), 0u);
    CHECK(!dial_status_put(big, sizeof big));
    CHECK_EQ(dial_status_get(out), 0u);
}

TEST_CASE(a_status_is_copied_whole_inside_one_section_each_way)
{
    uint8_t in[DK_LEN_STATUS];
    uint8_t out[DK_LEN_STATUS];
    memset(in, 1, sizeof in);
    /* The bytes taken are those as the section is entered, all of them. */
    g_other = in;
    g_other_enter = 2u;
    g_other_exit = 3u;
    g_sections = 0;
    CHECK(dial_status_put(in, sizeof in));
    CHECK_EQ(g_sections, 1);
    g_other = NULL;
    CHECK_EQ(dial_status_get(out), sizeof out);
    CHECK(all(out, 2u));
    /* The read's copy is made before the section is left. */
    memset(out, 0, sizeof out);
    g_other = out;
    g_other_enter = 8u;
    g_other_exit = 9u;
    g_sections = 0;
    CHECK_EQ(dial_status_get(out), sizeof out);
    CHECK_EQ(g_sections, 1);
    CHECK(all(out, 9u));
    g_other = NULL;
}

int main(void)
{
    RUN(nothing_is_kept_before_the_first_and_a_longer_one_is_refused);
    RUN(a_status_is_copied_whole_inside_one_section_each_way);
    return test_summary("dial_status");
}
