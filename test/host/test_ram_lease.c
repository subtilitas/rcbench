/*
 * The lease on the IOmcu's shared block of RAM (shared/outputs/ram_lease.c).
 *
 * Under test: one owner at a time; a second owner refused with the first
 * kept; a take again by the owner; a give by anyone but the owner changing
 * nothing; the names a refusal says; NULL and out-of-range arguments.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ram_lease.h"

TEST_CASE(a_free_lease_goes_to_the_first_owner_only)
{
    ram_lease_t l;
    ram_lease_init(&l);
    CHECK_EQ(ram_lease_owner(&l), RAM_LEASE_FREE);
    CHECK(ram_lease_take(&l, RAM_LEASE_TONE));
    CHECK_EQ(ram_lease_owner(&l), RAM_LEASE_TONE);
    CHECK(!ram_lease_take(&l, RAM_LEASE_LA));
    CHECK_EQ(ram_lease_owner(&l), RAM_LEASE_TONE);
    /* The owner again: still its. */
    CHECK(ram_lease_take(&l, RAM_LEASE_TONE));
    CHECK_EQ(ram_lease_owner(&l), RAM_LEASE_TONE);
}

TEST_CASE(only_the_owner_gives_it_back)
{
    ram_lease_t l;
    ram_lease_init(&l);
    CHECK(ram_lease_take(&l, RAM_LEASE_LA));
    CHECK(!ram_lease_give(&l, RAM_LEASE_TONE));
    CHECK(!ram_lease_give(&l, RAM_LEASE_FREE));
    CHECK_EQ(ram_lease_owner(&l), RAM_LEASE_LA);
    CHECK(ram_lease_give(&l, RAM_LEASE_LA));
    CHECK_EQ(ram_lease_owner(&l), RAM_LEASE_FREE);
    /* Given back twice: the second changes nothing. */
    CHECK(!ram_lease_give(&l, RAM_LEASE_LA));
    CHECK(ram_lease_take(&l, RAM_LEASE_TONE));
}

TEST_CASE(a_refusal_names_the_owner)
{
    CHECK_STR_EQ(ram_lease_name(RAM_LEASE_LA), "LA");
    CHECK_STR_EQ(ram_lease_name(RAM_LEASE_TONE), "TONE");
    CHECK_STR_EQ(ram_lease_name(RAM_LEASE_FREE), "nobody");
    CHECK_STR_EQ(ram_lease_name(RAM_LEASE_OWNERS), "nobody");
}

TEST_CASE(no_owner_and_no_lease_are_refused)
{
    ram_lease_t l;
    ram_lease_init(&l);
    CHECK(!ram_lease_take(&l, RAM_LEASE_FREE));
    CHECK(!ram_lease_take(&l, RAM_LEASE_OWNERS));
    CHECK_EQ(ram_lease_owner(&l), RAM_LEASE_FREE);
    CHECK(!ram_lease_take(NULL, RAM_LEASE_LA));
    CHECK(!ram_lease_give(NULL, RAM_LEASE_LA));
    CHECK_EQ(ram_lease_owner(NULL), RAM_LEASE_FREE);
    ram_lease_init(NULL);
    /* A corrupted owner reads as free and is taken by nobody's give. */
    l.owner = 0xFFu;
    CHECK_EQ(ram_lease_owner(&l), RAM_LEASE_FREE);
    CHECK(!ram_lease_give(&l, RAM_LEASE_LA));
    CHECK(!ram_lease_take(&l, RAM_LEASE_LA));
}

int main(void)
{
    RUN(a_free_lease_goes_to_the_first_owner_only);
    RUN(only_the_owner_gives_it_back);
    RUN(a_refusal_names_the_owner);
    RUN(no_owner_and_no_lease_are_refused);
    return test_summary("ram_lease");
}
