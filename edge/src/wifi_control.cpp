// helper functions signatures
#include <wifi_control.h>

#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiClient.h>

#include <Arduino.h>
#include <iostream>

// logger
#include <esp_log.h>

static const char *TAG = "WIFI";

void wifiInit(const char *SSID, const char *PWD) {
  WiFi.setAutoReconnect(true);
  WiFi.begin(SSID, PWD);

  while (WiFi.status() != WL_CONNECTED) {
    ESP_LOGW(TAG, "Wifi not connected. Reconnecting ...");
    delay(1000);
  }

  ESP_LOGD(TAG, "Wifi Connected!");
  ESP_LOGD(TAG, "IP Address: %s", WiFi.localIP().toString().c_str());

  // disable sleep
  WiFi.setSleep(false);

  // Initialize mDNS
  ESP_LOGI(TAG, "Initialize mDNS...");
  if (!MDNS.begin("esp32cam")) {
    ESP_LOGE(TAG, "Error setting up mDNS responder!");
  } else {
    ESP_LOGI(TAG, "mDNS responder started");
    ESP_LOGI(TAG, "Access at: http://esp32cam.local");
    MDNS.addService("http", "tcp", 80);
  }
}
