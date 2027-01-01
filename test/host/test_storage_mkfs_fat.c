/**
 * @file
 * @brief The card's format (firmware/panel/components/storage/storage_mkfs.c)
 *         with FatFs as the panel builds it, on cards of 32MiB to 2TiB in
 *         memory (storage_fat_rig.h).
 *
 * Under test: the format, the cluster size and the alignment each size gets;
 * the count made beforehand is what is written; a volume that takes files and
 * a label; and a power cut at every write, whole and half done, which leaves
 * the card as it was or reading as not formatted, never a damaged volume, and
 * always one that can be formatted again.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "storage_fat_rig.h"

#define GB32  62333952u                 /* cards as they are sold */
#define GB64  124735488u
#define GB256 499122176u

static uint8_t  g_work[16384];          /* cardjob's buffer */
static uint32_t g_done;                 /* the last progress */
static uint32_t g_total;
static unsigned g_steps;
static bool     g_backwards;

static void progress(uint32_t done, uint32_t total, void *ctx)
{
    (void)ctx;
    g_backwards = g_backwards || done <= g_done;
    g_done = done;
    g_total = total;
    ++g_steps;
}

/* As storage_format() calls the three. */
static card_fmt_code_t format(void)
{
    const storage_disk_t d = rig_disk();
    uint32_t total = 0u;
    g_done = 0u;
    g_steps = 0u;
    g_backwards = false;
    if (!storage_mkfs_count(0u, &d, g_work, sizeof(g_work), &total)) {
        return CARD_FMT_SIZE;
    }
    const card_fmt_code_t r = storage_mkfs_clear(&d, g_work);
    return (r != CARD_FMT_OK)
               ? r
               : storage_mkfs_run(0u, &d, g_work, sizeof(g_work), total,
                                  progress, NULL);
}

static FRESULT mount(void)
{
    (void)f_mount(NULL, "0:", 0);
    g_power = true;
    g_cut = -1;
    return f_mount(&g_fs, "0:", 1);
}

/* The new volume is empty and takes a label, a folder and a file, which the
 * next mount reads. */
static void volume_works(void)
{
    FF_DIR d;
    FILINFO i;
    FIL f;
    UINT n = 0u;
    DWORD free_now = 0u;
    FATFS *fs = NULL;
    char label[34];
    static uint8_t block[65536];
    CHECK_EQ(mount(), FR_OK);
    CHECK_EQ(f_opendir(&d, "0:/"), FR_OK);
    CHECK_EQ(f_readdir(&d, &i), FR_OK);
    CHECK_STR_EQ(i.fname, "");
    CHECK_EQ(f_getfree("0:", &free_now, &fs), FR_OK);
    CHECK(free_now + 32u >= fs->n_fatent - 2u);
    CHECK_EQ(f_setlabel("0:UNITEST"), FR_OK);
    CHECK_EQ(f_mkdir("0:/Servos"), FR_OK);
    memset(block, 0x5A, sizeof(block));
    CHECK_EQ(f_open(&f, "0:/Servos/a long name.csv",
                    FA_WRITE | FA_CREATE_NEW), FR_OK);
    for (int k = 0; k < 5; ++k) {
        CHECK_EQ(f_write(&f, block, sizeof(block), &n), FR_OK);
        CHECK_EQ(n, sizeof(block));
    }
    CHECK_EQ(f_close(&f), FR_OK);
    CHECK_EQ(mount(), FR_OK);
    CHECK_EQ(f_getlabel("0:", label, NULL), FR_OK);
    CHECK_STR_EQ(label, "UNITEST");
    CHECK_EQ(f_stat("0:/Servos/a long name.csv", &i), FR_OK);
    CHECK_EQ(i.fsize, 5u * sizeof(block));
}

TEST_CASE(each_size_gets_its_format_its_clusters_and_its_alignment)
{
    static const struct {
        uint32_t sectors;
        BYTE type;
        unsigned csize, align;
    } k[] = {
        { STORAGE_FMT_SECTORS_MIN, FS_FAT16, 4u, 128u },
        { 1u << 20, FS_FAT16, 16u, 128u },          /* 512MiB less a track */
        { 1u << 21, FS_FAT16, 32u, 128u },          /* 1GiB                */
        { 3862528u, FS_FAT16, 64u, 128u },          /* 2GB                 */
        { 1u << 22, FS_FAT32, 32u, 128u },          /* 2GiB, the last small */
        { (1u << 22) + 2048u, FS_FAT32, 32u, 8192u },
        { 15523840u, FS_FAT32, 64u, 8192u },        /* 8GB                 */
        { GB32, FS_FAT32, 64u, 8192u },
        { (1u << 26) + 62u, FS_FAT32, 64u, 8192u }, /* 32GiB, one short    */
        { (1u << 26) + 63u, FS_EXFAT, 256u, 8192u },
        { GB64, FS_EXFAT, 256u, 8192u },
        { GB256, FS_EXFAT, 256u, 8192u },
        { 1u << 31, FS_EXFAT, 256u, 8192u },        /* 1TiB                */
        { 0xFFFFFFFFu, FS_EXFAT, 256u, 8192u },     /* 2TiB less a sector  */
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        rig_new(k[i].sectors);
        CHECK_EQ(format(), CARD_FMT_OK);
        /* The count beforehand is what was written, and the bar's end. */
        CHECK_EQ(g_bytes / RIG_SECTOR, g_total);
        CHECK_EQ(g_done, g_total);
        CHECK_EQ(g_steps + 2u, g_writes);
        CHECK(!g_backwards);
        CHECK(g_first_was_0);
        CHECK_EQ(g_last_at, 0u);
        CHECK_EQ(mount(), FR_OK);
        printf("%u sectors: type %u, %u sectors a cluster\n", k[i].sectors,
               g_fs.fs_type, g_fs.csize);
        CHECK_EQ(g_fs.fs_type, k[i].type);
        CHECK_EQ(g_fs.csize, k[i].csize);
        CHECK_EQ(g_fs.database % k[i].align, 0u);
        volume_works();
    }
}

TEST_CASE(the_writes_of_the_cards_the_docs_name)
{
    static const struct { uint32_t sectors; unsigned writes, kb; } k[] = {
        { GB32, 485u, 7829u }, { GB64, 159u, 2160u }, { GB256, 528u, 8193u },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        rig_new(k[i].sectors);
        CHECK_EQ(format(), CARD_FMT_OK);
        printf("%uGB: %u writes, %lluB\n",
               (unsigned)((uint64_t)k[i].sectors * 512u / 1000000000u),
               g_writes, (unsigned long long)g_bytes);
        CHECK_NEAR(g_writes, k[i].writes, 0.5);
        CHECK_NEAR(g_bytes / 1000u, k[i].kb, 1.5);
    }
}

TEST_CASE(whatever_the_card_held_it_is_an_empty_volume_after)
{
    for (int kind = 0; kind < OLD_COUNT; ++kind) {
        old_card((old_t)kind, GB32);
        CHECK_EQ(format(), CARD_FMT_OK);
        CHECK(!old_whole());
        uint8_t s[RIG_SECTOR];
        CHECK(rig_get(NULL, s, 1u, 1u));
        CHECK(memcmp(s, "EFI PART", 8u) != 0);
        volume_works();
    }
}

/* Every write of a format of the card @p kind of @p sectors, with the power
 * gone in it: @p step is how many writes lie between two cuts. */
static void cut_everywhere(old_t kind, uint32_t sectors, int step)
{
    old_card(kind, sectors);
    CHECK_EQ(format(), CARD_FMT_OK);
    const int writes = (int)g_writes;
    unsigned whole = 0u;
    unsigned other = 0u;
    for (int half = 0; half < 2; ++half) {
        for (int cut = 0; cut < writes;
             cut += (cut < 8 || cut > writes - 8) ? 1 : step) {
            old_card(kind, sectors);
            g_cut = cut;
            g_half = half != 0;
            const card_fmt_code_t r = format();
            CHECK_EQ(r, CARD_FMT_WRITE);
            CHECK_EQ(g_writes, (unsigned)cut);
            const FRESULT fr = mount();
            (void)f_mount(NULL, "0:", 0);
            if (cut == 0) {
                whole += old_whole() ? 1u : 0u;
            } else {
                other += (fr == FR_NO_FILESYSTEM) ? 0u : 1u;
            }
        }
    }
    CHECK_EQ(whole, (kind == OLD_FAT32 || kind == OLD_EXFAT) ? 2u : 0u);
    CHECK_EQ(other, 0u);
    /* And the last of them formats. */
    rig_power();
    CHECK_EQ(format(), CARD_FMT_OK);
    volume_works();
}

TEST_CASE(a_cut_at_any_write_of_a_32gb_card_leaves_no_damaged_volume)
{
    cut_everywhere(OLD_FAT32, GB32, 1);
}

TEST_CASE(a_cut_at_any_write_of_a_64gb_card_leaves_no_damaged_volume)
{
    cut_everywhere(OLD_EXFAT, GB64, 1);
}

TEST_CASE(a_cut_on_another_kind_of_card_leaves_no_damaged_volume)
{
    cut_everywhere(OLD_GPT, GB64, 16);
    cut_everywhere(OLD_NTFS, GB32, 64);
    cut_everywhere(OLD_BLANK, 1u << 21, 4);
}

static bool put_lost(void *ctx, const uint8_t *from, uint32_t at, uint32_t n)
{
    (void)ctx;
    (void)from;
    (void)at;
    (void)n;
    return true;
}

TEST_CASE(a_card_that_keeps_nothing_is_found_before_the_second_write)
{
    old_card(OLD_FAT32, GB32);
    storage_disk_t d = rig_disk();
    d.write = put_lost;
    CHECK_EQ(storage_mkfs_clear(&d, g_work), CARD_FMT_PROTECTED);
    CHECK(old_whole());
}

TEST_CASE(a_card_too_small_for_a_volume_is_refused_without_a_write)
{
    rig_new(64u);
    CHECK_EQ(format(), CARD_FMT_SIZE);
    CHECK_EQ(g_writes, 0u);
}

int main(void)
{
    RUN(each_size_gets_its_format_its_clusters_and_its_alignment);
    RUN(the_writes_of_the_cards_the_docs_name);
    RUN(whatever_the_card_held_it_is_an_empty_volume_after);
    RUN(a_cut_at_any_write_of_a_32gb_card_leaves_no_damaged_volume);
    RUN(a_cut_at_any_write_of_a_64gb_card_leaves_no_damaged_volume);
    RUN(a_cut_on_another_kind_of_card_leaves_no_damaged_volume);
    RUN(a_card_that_keeps_nothing_is_found_before_the_second_write);
    RUN(a_card_too_small_for_a_volume_is_refused_without_a_write);
    rig_free();
    return test_summary("storage_mkfs_fat");
}
