/**
 * @file
 * @brief The node's one link (firmware/nodecore/ble/nc_link.h) and the reason a
 *         second panel reads from it.
 *
 * The failures this is about: a second central that takes the link over, or
 * whose end frees the first one's; an access of it that is taken; a reason
 * the two sides read differently.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "nc_link.h"
#include "rcnode.h"

TEST_CASE(the_first_central_keeps_the_link_and_the_second_is_turned_away)
{
    uint16_t link = NC_LINK_NONE;
    CHECK(nc_link_takes(link, 0u));
    link = 0u;
    CHECK(!nc_link_takes(link, 1u));
    CHECK(nc_link_is(link, 0u));
    CHECK(!nc_link_is(link, 1u));       /* its writes and its end */
    link = NC_LINK_NONE;                /* the first one left */
    CHECK(nc_link_takes(link, 1u));
}

TEST_CASE(no_handle_is_ever_the_link)
{
    CHECK(!nc_link_takes(NC_LINK_NONE, NC_LINK_NONE));
    CHECK(!nc_link_is(NC_LINK_NONE, NC_LINK_NONE));
    CHECK(!nc_link_is(NC_LINK_NONE, 0u));
}

TEST_CASE(the_hosts_own_read_for_a_notification_is_answered)
{
    CHECK(nc_link_reads(0u, NC_LINK_NONE));     /* NimBLE, STATUS notified */
    CHECK(nc_link_reads(NC_LINK_NONE, NC_LINK_NONE));
    CHECK(nc_link_reads(0u, 0u));
    CHECK(!nc_link_reads(0u, 1u));              /* a second central's */
    CHECK(!nc_link_reads(NC_LINK_NONE, 1u));
}

TEST_CASE(the_panel_reads_the_reason_the_node_gives)
{
    CHECK_EQ(RCNODE_DISC_TAKEN, 0x200u + NC_LINK_TAKEN);
}

int main(void)
{
    RUN(the_first_central_keeps_the_link_and_the_second_is_turned_away);
    RUN(no_handle_is_ever_the_link);
    RUN(the_hosts_own_read_for_a_notification_is_answered);
    RUN(the_panel_reads_the_reason_the_node_gives);
    return test_summary("nc_link");
}
