#include <Arduino.h>
#include <app_constants.h>

// Showing iotcore published data 
#include "iotcore.h"
#include <Wire.h>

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

// Select whether camera code should run
bool run_camera_code = true;
unsigned camera_waited_time = 0;

// logger
static const char* TAG = "MAIN";

// Use 1 byte from EEPROM space - But ESP32 doesn't have a EEPROM
#define EEPROM_SIZE 1

// Count picture number
unsigned int pictureCount = 0;
// Define delay time
unsigned int delayTime = 600000;

std::string Device::currentTroughName = "Default";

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

  // Initialize i2c connection
  Wire.begin(OLED_SDA,OLED_SCL);

  // Initialize display
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)){
    Serial.println(F("SSD1306 initialization failed"));
  } else {
    display.clearDisplay();
    display.setTextSize(1);      // CRITICAL: Set text size
    display.setTextColor(WHITE); // CRITICAL: Set text color
    display.setCursor(0,0);
    display.println("System Starting...");
    display.display();
  }
  innit_custom_display_object_properties();

  Serial.println("OLED Display Initialized!");
  display.clearDisplay();

  // Initialize Iotcore connection
  connectAWS();
}
 
void loop() {

  if(run_camera_code){
    // timestamp
    unsigned long timestamp = millis();
  
    String photoPath = String(getNewFileName().c_str()) + ".jpg";
    ESP_LOGD(TAG, "Photo path: %s", photoPath.c_str());
    takeNewPhoto(photoPath);
  
    pictureCount++;
    run_camera_code = false;
    camera_waited_time = millis();
  }

  if(camera_waited_time - millis() >= delayTime){
    run_camera_code = true;
  }

  if(!client.connected()){
    connectAWS();
  }

  client.loop();
}
#endif
