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
    configTzTime(Time::TIME_ZONE, Time::NTP_SERVER_1, Time::NTP_SERVER_2);

    // set callback
    sntp_set_time_sync_notification_cb(timeSyncCallback);

    ESP_LOGI(TAG, "SNTP request sent, waiting to sync ...");
}

void initSNTP() {
    setupSNTP();

    unsigned long start_time = millis();

    ESP_LOGI(TAG, "Syncing time");
    while(!isTimeSet() && (millis() - start_time) < Time::SNTP_TIMEOUT) {
        ESP_LOGD(TAG, "Re-sync time");
        delay(500);
    }

    if (isTimeSet()) {
        ESP_LOGD(TAG, "Time synced");
    } else {
        ESP_LOGW(TAG, "Time not synced; using default time");
    }
}

bool isTimeSet() {
    struct tm timeinfo; 
    // Arduino dependency
    if(!getLocalTime(&timeinfo)){
        return false;
    }

    return true;
}
