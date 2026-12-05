/**
 * @file nc_nvs.h
 * @brief The node core's NVS (non-volatile storage) backend for the
 *        settings records of shared/ncore (ncore_store.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ncore_store.h"

/** @brief The backend: each record in its namespace under its key, read
 *         and written with the NVS call of its kind, every write
 *         committed. */
extern const ncore_store_t nc_nvs;
