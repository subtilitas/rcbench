/**
 * @file
 * @brief The card's format as the panel asks for it
 *         (firmware/panel/components/storage/storage_format.c), over the slot
 *         of storage_stub/storage_fake.c: this suite holds what is checked
 *         before the first write, test_storage_mkfs_fat what FatFs writes.
 *
 * Under test: each refusal leaves the card's sector 0 and its volume as they
 * were, with no write made; a hold, a walk or an open file refuses it, the
 * hold taken after the press too; no hold, look or mount works while it runs,
 * and none of them waits; a failed write or a card pulled leaves a card that
 * reads as not formatted and can be formatted again; the label comes back.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "storage_fake.h"
#include "storage_format.h"
#include "storage_priv.h"

static uint8_t g_work[16384];
static storage_fmt_info_t g_out;
static unsigned g_go_n;             /* the gate's calls */
static bool     g_go;               /* its answer */
static unsigned g_writes_at_go;     /* writes made when it was asked */
static uint32_t g_done, g_all;
static bool     g_probe_inside;     /* the panel's other calls, mid-format */

// cppcheck-suppress constParameterCallback
static bool go(void *ctx)
{
    CHECK(ctx == &g_work);
    ++g_go_n;
    g_writes_at_go = g_writes;
    return g_go;
}

// cppcheck-suppress constParameterCallback
static void progress(uint32_t done, uint32_t total, void *ctx)
{
    CHECK(ctx == &g_work);
    CHECK(done > g_done && done <= total);
    g_done = done;
    g_all = total;
    if (!g_probe_inside) {
        return;
    }
    /* Every way to the card, from another task, in the middle of it. */
    CHECK(!g_lock_taken);
    CHECK(!storage_mounted());
    CHECK_EQ(storage_fs_type(), 0u);
    CHECK(!storage_hold());
    CHECK(!storage_hold_mount(storage_mount_count()));
    CHECK(storage_fopen("/sdcard/A", "rb") == NULL);
    CHECK(storage_fopen_new("/sdcard/A") == NULL);
    CHECK(storage_dir_open(STORAGE_MOUNT_POINT "/BIG") == NULL);
    CHECK_EQ(storage_walk("BIG", NULL, NULL, NULL, NULL), -1);
    CHECK_EQ(storage_total_bytes(), 0u);
    CHECK_EQ(storage_init(), ESP_ERR_INVALID_STATE);
    CHECK_EQ(storage_check(), CARD_STATE_NONE);
    CHECK_EQ(storage_confirm(), CARD_STATE_NONE);
    storage_deinit();
    CHECK(g_pwr_on);
    /* And a second format. */
    storage_fmt_info_t out;
    const storage_fmt_req_t again = { .key = 1u, .work = g_work,
                                      .work_size = sizeof(g_work),
                                      .go = go, .progress = progress,
                                      .ctx = g_work };
    const unsigned before = g_writes;
    CHECK_EQ(storage_format(&again, &out), CARD_FMT_IN_USE);
    CHECK_EQ(g_writes, before);
}

static card_fmt_code_t format_key(uint32_t key)
{
    g_go_n = 0u;
    g_done = 0u;
    const storage_fmt_req_t r = { .key = key, .work = g_work,
                                  .work_size = sizeof(g_work), .go = go,
                                  .progress = progress, .ctx = g_work };
    memset(&g_out, 0xA5, sizeof(g_out));
    return storage_format(&r, &g_out);
}

static card_fmt_code_t format(void) { return format_key(storage_card_key()); }

/* A mounted card, its gate open. */
static void setup(void)
{
    card_in(FS_FAT32, 16ull * 1000u * 1000u * 1000u);
    g_go = true;
    g_probe_inside = false;
}

/* Nothing was written and the volume is there again, with the lock free. */
static void untouched(void)
{
    static uint8_t was[512];
    memset(was, 0xA5, sizeof(was));
    CHECK_EQ(g_writes, 0u);
    CHECK_EQ(memcmp(g_sector0, was, sizeof(was)), 0);
    CHECK(storage_mounted());
    CHECK_STR_EQ(name_now(), "UNITEST");
    CHECK(!g_lock_taken);
    CHECK_EQ(g_lock_misuse, 0u);
    CHECK_EQ(g_out.sectors, 0u);
}

TEST_CASE(a_mounted_card_is_erased_and_keeps_its_label)
{
    setup();
    g_probe_inside = true;
    const unsigned mounts = storage_mount_count();
    CHECK_EQ(format(), CARD_FMT_OK);
    CHECK_EQ(g_go_n, 1u);
    CHECK_EQ(g_writes_at_go, 0u);           /* the last check is before */
    CHECK_EQ(g_written, 12u);
    CHECK_EQ(g_done, 12u);
    CHECK_EQ(g_all, 12u);
    CHECK_EQ(g_sector0[510], 0x55u);
    CHECK_EQ(g_mkfs_n, 2u);                 /* counted once, run once */
    CHECK_EQ(g_mkfs_opt.n_fat, 2u);
    CHECK_EQ(g_mkfs_opt.align, 8192u);
    CHECK(storage_mounted());
    CHECK_EQ(storage_mount_count(), mounts + 1u);   /* other files now */
    CHECK_STR_EQ(name_now(), "UNITEST");
    CHECK_EQ(g_out.fs_type, FS_FAT32);
    CHECK_EQ(g_out.cluster_kb, 32u);
    CHECK_EQ(g_out.sectors, 31116288u);
    CHECK(!g_lock_taken);
    CHECK_EQ(g_lock_misuse, 0u);
    CHECK(storage_hold());
    storage_release();
    /* The radio's slot stays, and the drive is free again. */
    CHECK_EQ(g_host_stops, 0u);
    CHECK_EQ(g_drive_live, 0);
}

TEST_CASE(a_card_without_a_label_gets_rcbench)
{
    setup();
    g_label = "";
    storage_deinit();
    CHECK_EQ(storage_init(), ESP_OK);
    CHECK_STR_EQ(name_now(), "SC16G");
    CHECK_EQ(format(), CARD_FMT_OK);
    CHECK_STR_EQ(name_now(), "RCBENCH");
    /* As one whose label the new format does not take. */
    setup();
    g_setlabel = FR_INVALID_NAME;
    CHECK_EQ(format(), CARD_FMT_OK);
    CHECK_STR_EQ(name_now(), "RCBENCH");
}

TEST_CASE(a_card_the_panel_cannot_mount_is_formatted_too)
{
    slot_empty();
    g_go = true;
    g_card = true;
    g_card_fs = FR_NO_FILESYSTEM;
    CHECK_EQ(storage_init(), ESP_FAIL);
    CHECK_EQ(storage_card_state(), CARD_STATE_NO_FAT);
    CHECK(storage_card_key() != 0u);
    CHECK_EQ(storage_card_sectors(), 31116288u);
    CHECK_EQ(format(), CARD_FMT_OK);
    CHECK(storage_mounted());
    CHECK_STR_EQ(name_now(), "RCBENCH");
}

TEST_CASE(any_hold_refuses_it)
{
    setup();
    CHECK(!storage_held());
    CHECK_EQ(storage_fs_type(), FS_FAT32);
    CHECK(storage_hold());
    CHECK(storage_held());
    CHECK_EQ(format(), CARD_FMT_IN_USE);
    CHECK_EQ(g_go_n, 0u);
    untouched();
    storage_release();
    storage_dir_t *d = storage_dir_open(STORAGE_MOUNT_POINT "/BIG");
    CHECK(d != NULL);
    CHECK_EQ(format(), CARD_FMT_IN_USE);
    untouched();
    storage_dir_close(d);
    CHECK_EQ(g_mounts, 1u);                 /* never let go */
    CHECK_EQ(format(), CARD_FMT_OK);
}

TEST_CASE(the_gate_asked_last_refuses_it)
{
    setup();
    g_go = false;
    CHECK_EQ(format(), CARD_FMT_REFUSED);
    CHECK_EQ(g_go_n, 1u);
    untouched();
}

TEST_CASE(another_card_than_at_the_press_is_not_erased)
{
    setup();
    const uint32_t key = storage_card_key();
    g_cid.serial = 4712;                    /* the same kind, another one */
    CHECK_EQ(format_key(key), CARD_FMT_CHANGED);
    CHECK_EQ(g_go_n, 0u);
    untouched();
    /* A card that did not mount, swapped for a good one. */
    slot_empty();
    g_go = true;
    g_card = true;
    g_card_fs = FR_NO_FILESYSTEM;
    (void)storage_init();
    const uint32_t bad = storage_card_key();
    g_cid.serial = 1;
    g_card_fs = FR_OK;
    CHECK_EQ(format_key(bad), CARD_FMT_CHANGED);
    untouched();
}

TEST_CASE(each_part_of_the_cards_identity_counts)
{
    sdmmc_card_t a = { .cid = { 3, 0x5344, "SC16G", 128, 4711, 0x18A },
                       .csd = { 31116288, 512 } };
    const uint32_t key = storage_key_of(&a);
    CHECK(key != 0u);
    for (int i = 0; i < 7; ++i) {
        sdmmc_card_t b = a;
        int *const field[] = { &b.cid.mfg_id, &b.cid.oem_id, &b.cid.revision,
                               &b.cid.serial, &b.cid.date, &b.csd.capacity };
        if (i < 6) {
            ++*field[i];
        } else {
            b.cid.name[1] = 'D';
        }
        CHECK(storage_key_of(&b) != key);
    }
}

TEST_CASE(no_card_is_no_format)
{
    slot_empty();
    g_go = true;
    CHECK_EQ(storage_init(), ESP_ERR_NOT_FOUND);
    CHECK_EQ(storage_card_key(), 0u);
    CHECK_EQ(storage_card_sectors(), 0u);
    CHECK_EQ(format(), CARD_FMT_GONE);
    CHECK_EQ(g_writes, 0u);
    /* Pulled between the press and the start. */
    setup();
    const uint32_t key = storage_card_key();
    g_card = false;
    CHECK_EQ(format_key(key), CARD_FMT_GONE);
    CHECK_EQ(g_writes, 0u);
    CHECK_EQ(storage_card_state(), CARD_STATE_NONE);
    CHECK_EQ(storage_card_key(), 0u);
    /* Found gone by a look: the key goes with it. */
    setup();
    g_card = false;
    g_live = false;
    (void)storage_confirm();
    CHECK_EQ(storage_card_key(), 0u);
}

TEST_CASE(a_slot_or_a_supply_that_fails_writes_nothing)
{
    setup();
    g_dev_fail = ESP_ERR_NO_MEM;
    CHECK_EQ(format(), CARD_FMT_GONE);
    untouched();
    setup();
    g_drives_full = true;
    CHECK_EQ(format(), CARD_FMT_MEMORY);
    g_drives_full = false;
    untouched();
}

TEST_CASE(a_size_or_a_buffer_it_cannot_use_writes_nothing)
{
    static const int k_size[] = { 0, 1, (int)STORAGE_FMT_SECTORS_MIN - 1 };
    for (size_t i = 0u; i < sizeof(k_size) / sizeof(k_size[0]); ++i) {
        setup();
        g_sectors = k_size[i];
        storage_deinit();
        CHECK_EQ(storage_init(), ESP_OK);
        CHECK_EQ(format(), CARD_FMT_SIZE);
        untouched();
    }
    setup();
    g_sector_size = 1024;
    CHECK_EQ(format(), CARD_FMT_SIZE);
    untouched();
    setup();
    g_mkfs = FR_MKFS_ABORTED;
    CHECK_EQ(format(), CARD_FMT_SIZE);
    untouched();
    setup();
    g_mkfs_past_end = true;
    CHECK_EQ(format(), CARD_FMT_SIZE);
    untouched();
    setup();
    const storage_fmt_req_t none = { .key = storage_card_key(), .go = go,
                                     .progress = progress };
    CHECK_EQ(storage_format(&none, &g_out), CARD_FMT_MEMORY);
    const storage_fmt_req_t small = { .key = storage_card_key(),
                                      .work = g_work,
                                      .work_size = STORAGE_FMT_WORK_MIN - 1u,
                                      .go = go, .progress = progress };
    CHECK_EQ(storage_format(&small, &g_out), CARD_FMT_MEMORY);
    untouched();
}

TEST_CASE(a_card_of_1_tib_and_more_counts_its_sectors_whole)
{
    setup();
    g_sectors = (int)0xFFFFFC00u;           /* 2TiB less 512KiB */
    storage_deinit();
    CHECK_EQ(storage_init(), ESP_OK);
    CHECK_EQ(storage_card_sectors(), 0xFFFFFC00u);
    CHECK_EQ(format(), CARD_FMT_OK);
    CHECK_EQ(g_out.sectors, 0xFFFFFC00u);
}

TEST_CASE(a_card_that_takes_no_write_keeps_its_files)
{
    setup();
    g_write_fail_at = 0;
    CHECK_EQ(format(), CARD_FMT_PROTECTED);
    CHECK_EQ(g_written, 0u);
    CHECK_EQ(g_sector0[0], 0xA5u);
    CHECK(storage_mounted());
    /* One that answers and keeps nothing, as a worn card does. */
    setup();
    g_write_lost = true;
    CHECK_EQ(format(), CARD_FMT_PROTECTED);
    CHECK_EQ(g_writes, 1u);
    CHECK(storage_mounted());
    /* The first write half taken, or a card that no longer reads: what it
     * holds is not what it held. */
    setup();
    g_write_fail_at = 0;
    g_write_torn = true;
    CHECK_EQ(format(), CARD_FMT_WRITE);
    CHECK_EQ(storage_card_state(), CARD_STATE_NO_FAT);
    setup();
    g_read_sector_fail = true;
    CHECK_EQ(format(), CARD_FMT_WRITE);
}

TEST_CASE(a_failed_write_leaves_a_card_to_format_again)
{
    /* Sector 0 whole, sector 1, the sector whose answer FatFs passes over,
     * the table, and the partition table. */
    for (int at = 1; at < 5; ++at) {
        setup();
        g_write_fail_at = at;
        CHECK_EQ(format(), CARD_FMT_WRITE);
        CHECK_EQ(g_writes, (unsigned)at + 1u);      /* and none after it */
        CHECK_EQ(g_sector0[510], 0u);
        CHECK(!storage_mounted());
        CHECK_EQ(storage_card_state(), CARD_STATE_NO_FAT);
        CHECK(storage_card_key() != 0u);
        CHECK_EQ(g_out.sectors, 0u);
        g_write_fail_at = -1;
        CHECK_EQ(format(), CARD_FMT_OK);
        CHECK(storage_mounted());
    }
}

TEST_CASE(a_card_pulled_out_reads_as_no_card_and_formats_when_it_is_back)
{
    for (int at = 1; at < 5; ++at) {
        setup();
        g_write_fail_at = at;
        g_write_pull = true;
        CHECK_EQ(format(), CARD_FMT_WRITE);
        CHECK_EQ(storage_card_state(), CARD_STATE_NONE);
        g_write_fail_at = -1;
        g_card = true;
        CHECK_EQ(storage_check(), CARD_STATE_NO_FAT);
        CHECK_EQ(format(), CARD_FMT_OK);
    }
}

TEST_CASE(a_new_volume_that_does_not_mount_is_said_so)
{
    setup();
    g_fs_made = FR_DISK_ERR;
    CHECK_EQ(format(), CARD_FMT_MOUNT);
    CHECK_EQ(storage_card_state(), CARD_STATE_UNREADABLE);
    /* One that mounts and does not take its label. */
    setup();
    g_setlabel_new = FR_DISK_ERR;
    g_setlabel = FR_DISK_ERR;
    CHECK_EQ(format(), CARD_FMT_MOUNT);
    CHECK(!g_lock_taken);
    /* One taken out behind the last write is not called bad. */
    setup();
    g_fs_made = FR_OK;
    g_pull_at_mount = true;
    CHECK_EQ(format(), CARD_FMT_WRITE);
    CHECK_EQ(storage_card_state(), CARD_STATE_NONE);
}

int main(void)
{
    RUN(a_mounted_card_is_erased_and_keeps_its_label);
    RUN(a_card_without_a_label_gets_rcbench);
    RUN(a_card_the_panel_cannot_mount_is_formatted_too);
    RUN(any_hold_refuses_it);
    RUN(the_gate_asked_last_refuses_it);
    RUN(another_card_than_at_the_press_is_not_erased);
    RUN(each_part_of_the_cards_identity_counts);
    RUN(no_card_is_no_format);
    RUN(a_slot_or_a_supply_that_fails_writes_nothing);
    RUN(a_size_or_a_buffer_it_cannot_use_writes_nothing);
    RUN(a_card_of_1_tib_and_more_counts_its_sectors_whole);
    RUN(a_card_that_takes_no_write_keeps_its_files);
    RUN(a_failed_write_leaves_a_card_to_format_again);
    RUN(a_card_pulled_out_reads_as_no_card_and_formats_when_it_is_back);
    RUN(a_new_volume_that_does_not_mount_is_said_so);
    return test_summary("storage_format");
}
