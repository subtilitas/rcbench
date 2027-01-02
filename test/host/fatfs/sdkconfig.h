/**
 * @file
 * @brief What FatFs of ESP-IDF asks of the build, as the panel sets it
 *         (firmware/panel/sdkconfig.defaults): names of 255 characters on the
 *         heap, UTF-8, a cache per file.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#define CONFIG_FATFS_API_ENCODING_UTF_8 1
#define CONFIG_FATFS_CODEPAGE 437
#define CONFIG_FATFS_FS_LOCK 0
#define CONFIG_FATFS_LFN_HEAP 1
#define CONFIG_FATFS_MAX_LFN 255
#define CONFIG_FATFS_PER_FILE_CACHE 1
#define CONFIG_FATFS_TIMEOUT_MS 10000
#define CONFIG_FATFS_USE_DYN_BUFFERS 0
#define CONFIG_FATFS_USE_FASTSEEK 0
#define CONFIG_FATFS_USE_LABEL 1
#define CONFIG_FATFS_USE_STRFUNC_NONE 1
#define CONFIG_FATFS_VOLUME_COUNT 2
/* The panel's is 4096: fatfs_exfat_host sets it. */
#ifndef CONFIG_WL_SECTOR_SIZE
#define CONFIG_WL_SECTOR_SIZE 512
#endif
