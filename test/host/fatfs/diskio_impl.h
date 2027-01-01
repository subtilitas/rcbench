/**
 * @file
 * @brief Host stand-in for ESP-IDF's diskio_impl.h: the functions of a drive,
 *         registered by number.  storage_fat_rig.h holds the table.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "ff.h"
#include "diskio.h"

typedef struct {
    DSTATUS (*init)(unsigned char pdrv);
    DSTATUS (*status)(unsigned char pdrv);
    DRESULT (*read)(unsigned char pdrv, unsigned char *buff, uint32_t sector,
                    UINT count);
    DRESULT (*write)(unsigned char pdrv, const unsigned char *buff,
                     uint32_t sector, UINT count);
    DRESULT (*ioctl)(unsigned char pdrv, unsigned char cmd, void *buff);
} ff_diskio_impl_t;

void ff_diskio_register(BYTE pdrv, const ff_diskio_impl_t *impl);
#define ff_diskio_unregister(pdrv_) ff_diskio_register(pdrv_, NULL)
