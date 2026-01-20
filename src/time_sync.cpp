#include <time_sync.h>
#include <app_constants.h>
#include <Arduino.h>
#include <esp_log.h>

static const char* TAG = "TIME_SYNC";

void timeSyncCallback(struct timeval *t){
    ESP_LOGI(TAG, "Time adjusted from NTP server");
}

void setupSNTP() {
    // set the time zone
    configTzTime(Path::TIME_ZONE, Path::NTP_SERVER_1, Path::NTP_SERVER_2);

    // set callback
    sntp_set_time_sync_notification_cb(timeSyncCallback);

    ESP_LOGI(TAG, "SNTP request sent, waiting to sync ...");
}

void initSNTP() {
    setupSNTP();

    ESP_LOGD(TAG, "Syncing time");
    while(!isTimeSet()) {
        printf(".");
        delay(500);
    }

    ESP_LOGD(TAG, "Time synced");
}

bool isTimeSet() {
    struct tm timeinfo; 
    // Arduino dependency
    if(!getLocalTime(&timeinfo)){
        return false;
    }

    return true;
}
