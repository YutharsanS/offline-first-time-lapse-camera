#include <Arduino.h>

// experimental
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <ESPmDNS.h>

#include "tar_streamer.h"

// micro sd libraries
#include <FS.h> // file system create abstraction on different files
#include <SD_MMC.h> // replaces SPI mode for acessing SD card

// eeprom and other low level controls
#include <EEPROM.h> // to store the variables in flash memory
#include <soc/rtc_cntl_periph.h> // has register address to control the burnout detector
#include <driver/rtc_io.h>

// custom header files
#include <wifi_control.h>
#include <camera_pins.h>
#include <camera_quality_adjustments.h>
#include <camera_control.h>
#include <filesystem_control.h>

// logger
static const char* TAG = "MAIN";

// wifi server
// #include <WebServer.h>

// Use 1 byte from EEPROM space - But ESP32 doesn't have a EEPROM
#define EEPROM_SIZE 1

// Count picture number
unsigned int pictureCount = 0;
// Define delay time
unsigned int delayTime = 60000;


AsyncWebServer server(80);


void setup() {
 
  // Disable brownout detector
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
 
  // Start Serial Monitor
  Serial.begin(115200);
 
  // Initialize the camera
  ESP_LOGD(TAG, "Initializing the camera module...");
  configESPCamera();
  ESP_LOGD(TAG, "Camera OK!");
 
  ESP_LOGD(TAG, "Delay Time = %u ms", delayTime);

  // Wifi initialization
  wifiInit(WIFI_SSID, WIFI_PWD);
  ESP_LOGD(TAG, "IP Address: %s", WiFi.localIP().toString().c_str());

  // Initialize mDNS
  if (!MDNS.begin("esp32cam")) {
    ESP_LOGE(TAG, "Error setting up mDNS responder!");
  } else {
    ESP_LOGI(TAG, "mDNS responder started");
    ESP_LOGI(TAG, "Access at: http://esp32cam.local");
    MDNS.addService("http", "tcp", 80);
  }

  // LittleFS
  ESP_LOGD(TAG, "Initializing LittleFS...");
  if (!LittleFS.begin(true)) {
    ESP_LOGE(TAG, "LittleFS Mount Failed");
    return;
  }

  // Initialize the MicroSD
  ESP_LOGD(TAG, "Initializing the MicroSD card module...");
  initMicroSDCard();

  // Route: UI
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

  // Route HTTP Stream
  server.on("/api/download-all", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginChunkedResponse(
      "application/x-tar",
      tarChunkCallback
    );
    request->send(response);
  });

  server.begin();
}
 
void loop() {

  // C-style file path 
  char photoPath[32];
  snprintf(photoPath, sizeof(photoPath), "/image%u.jpg", pictureCount);
  ESP_LOGD(TAG, "Photo path: %s", photoPath);
  takeNewPhoto(photoPath);

  pictureCount++;
  delay(delayTime);
}
