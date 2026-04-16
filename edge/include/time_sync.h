/**
 * @file time_sync.h
 * @brief Header file for SNTP Time Synchronization
 */

#ifndef TIME_SYNC_H
#define TIME_SYNC_H

/**
 * @defgroup Time synchronization
 * @brief Time synchronization using SNTP protocol
 * @{
 */

#include "esp_sntp.h"
#include "time.h"

/**
 * @brief Establishes SNTP protocol using TZ Objects
 */
void setupSNTP();

/**
 * @brief Polls the CPU until time is synced
 * @warning BLOCKING operation
 */
void initSNTP();

/**
 * @brief Checks whether the system time has been successfully synchronized with
 * the NTP server. Checks whether the time is established or not by reading from
 * `tm` object
 * @return true If the time value initialized properly
 * @return false If the time value is not initialized properly
 */
bool isTimeSet();

/**
 * @brief Callback function triggered when SNTP sync completes.
 * @param t Pointer to the timeval structure containing the synced time.
 */
void timeSyncCallback(struct timeval *t);

/** @} */

#endif