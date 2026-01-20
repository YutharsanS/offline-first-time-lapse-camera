#ifndef TIME_SYNC_H
#define TIME_SYNC_H

/**
 * @defgroup Time synchoronization 
 * @brief Time synchoronization using SNTP protocol
 * @{
 */

#include "time.h"
#include "esp_sntp.h"

void initSNTP();
bool isTimeSet();
void timeSyncCallback(struct timeval *t);

/** @} */

#endif 