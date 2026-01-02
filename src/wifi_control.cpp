// helper functions signatures
#include <wifi_control.h>

#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClient.h>

#include <iostream>
#include <Arduino.h>

// logger
#include <esp_log.h>

static const char* TAG = "WIFI";

void wifiInit( const char* SSID, const char* PWD){
    WiFi.begin(SSID, PWD);

    while(WiFi.status() != WL_CONNECTED) {
        ESP_LOGW(TAG, "Wifi not connected. Reconnecting ...");
        delay(1000);
    }
}

