#include <Arduino.h>
#include <app_constants.h>

// Showing iotcore published data 
#include "iotcore.h"
#include <Wire.h>

// experimental
#include <LittleFS.h>
#include <WiFi.h>

#include "tar_streamer.h"

// micro sd libraries
#include <FS.h>     // file system create abstraction on different files
#include <SD_MMC.h> // replaces SPI mode for acessing SD card

// eeprom and other low level controls
#include <EEPROM.h> // to store the variables in flash memory
#include <driver/rtc_io.h>
#include <soc/rtc_cntl_periph.h> // has register address to control the burnout detector

// custom header files
#include "config.h"
#include <camera_control.h>
#include <camera_pins.h>
#include <camera_quality_adjustments.h>
#include <filesystem_control.h>
#include <time_sync.h>
#include "config.h"
#include "display_control.h"
#include "btn_control.h"
#include "inticator_led_control.h"
#include "wifi_control.h"
#include "web_server.h"

// Select whether camera code should run
bool run_camera_code = true;
unsigned long camera_waited_time = 0;

// logger
static const char *TAG = "MAIN";

// Use 1 byte from EEPROM space - But ESP32 doesn't have a EEPROM
#define EEPROM_SIZE 1

// Count picture number
unsigned int pictureCount = 0;
// Define delay time
unsigned int delayTime = 30000;

// Memory allocation
std::string Device::deviceID = "Default";
std::string Device::currentTroughID = "Default";
std::string Device::currentRegion = "Default";
std::string Device::currentFactoryID = "Default";


#ifndef PIO_UNIT_TESTING

void setup() {

  camera_waited_time = millis();
 
  // Disable brownout detector
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  // Start Serial Monitor
  Serial.begin(115200);

  // Initialize the camera
  configESPCamera();
 
  // Log delaytime
  ESP_LOGD(TAG, "Delay Time = %u ms", delayTime);

  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  // Wifi initialization : blocking
  wifiInit();

  // Initialize SNTP : blocking
  initSNTP();

  // Initialize the MicroSD
  initMicroSDCard();

  // Initialize file system
  initFileSystem();

  // Initialize the Async web server
  initAsyncWebServer();

  // Initialize i2c connection
  Wire.begin(OLED_SDA,OLED_SCL);

  // Initialize display
  initDisplay();

  // Initialize Iotcore connection
  connectAWS();

  // get device id
  getDeviceId();
  getMqttTopic();

  neopixelWrite(INDICATOR_LED_PIN, 255, 0, 0);
}

void loop() {

  
  if(run_camera_code){
    ESP_LOGD(TAG, "%s", Device::deviceID.c_str());
    if (Device::deviceID != "Default") {
      neopixelWrite(INDICATOR_LED_PIN, 0, 255, 0);
      String photoPath = String(getNewFileName().c_str()) + ".jpg";
      ESP_LOGD(TAG, "Photo path: %s", photoPath.c_str());
      takeNewPhoto(photoPath);
    
      pictureCount++;
      run_camera_code = false;
      camera_waited_time = millis();
    } else {
      neopixelWrite(INDICATOR_LED_PIN, 255, 0, 0);
      ESP_LOGI(TAG, "Device ID is not set!");
      delay(2000);
    }
    
  }

  if(millis() - camera_waited_time >= delayTime){ 
    run_camera_code = true;
  }

  if(!client.connected()){
    connectAWS();
  }
  // Check whether wifi is connected
  if(WiFi.status() != WL_CONNECTED){
    wifiInit();
  }

  // Trigger reset button
  if(buttonPressed){
    if(digitalRead(RESET_PIN) == LOW){
      if(millis() - lastInterruptTime >= HOLD_TIME){
        Serial.println("Threshold reached! Resetting...");
        wm.resetSettings();
        resetDeviceConfig();
        delay(500);
        ESP.restart();
      } else{
        // User let go button too early
        buttonPressed = false;
        Serial.println("Reset cancelled.");
      }
    }
  }

  delay(1000);

  client.loop();
}
#endif
