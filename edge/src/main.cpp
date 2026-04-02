#include <Arduino.h>
#include <app_constants.h>

// experimental
#include <WiFi.h>
#include <LittleFS.h>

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
#include <web_server.h>
#include <time_sync.h>
#include "config.h"

// logger
static const char* TAG = "MAIN";

// Use 1 byte from EEPROM space - But ESP32 doesn't have a EEPROM
#define EEPROM_SIZE 1

// Count picture number
unsigned int pictureCount = 0;
// Define delay time
unsigned int delayTime = 60000;

// Memory allocation
std::string Device::deviceID = "Default";
std::string Device::currentTroughID = "Default";
std::string Device::currentRegion = "Default";
std::string Device::currentFactoryID = "Default";

#ifndef PIO_UNIT_TESTING 

void setup() {
 
  // Disable brownout detector
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
 
  // Start Serial Monitor
  Serial.begin(115200);
 
  // Initialize the camera
  configESPCamera();
  ESP_LOGD(TAG, "Camera OK!");
 
  ESP_LOGD(TAG, "Delay Time = %u ms", delayTime);

  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  // Wifi initialization : blocking
  wifiInit(WIFI_SSID, WIFI_PWD); 

  // Initialize SNTP : blocking
  initSNTP();

  // Initialize the MicroSD
  initMicroSDCard();

  // Initialize file system
  initFileSystem();

  // Initialize the Async web server
  initAsyncWebServer();

  // Reterive Device ID
  getDeviceId();
}
 
void loop() {

  ESP_LOGD(TAG, "%s", Device::deviceID.c_str());
  if (Device::deviceID != "Default") {
    String photoPath = String(getNewFileName().c_str()) + ".jpg";
    ESP_LOGD(TAG, "Photo path: %s", photoPath.c_str());
    takeNewPhoto(photoPath);

    pictureCount++;
  } else {
    ESP_LOGI(TAG, "Device ID is not set!");
  }

  delay(delayTime);
}
#endif
