#include <Arduino.h>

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
#include <WebServer.h>

// Use 1 byte from EEPROM space
#define EEPROM_SIZE 1

// Count picture number
unsigned int pictureCount = 0;
// Define delay time
unsigned int delayTime = 1000;


WebServer server(80);

// 1. Helper to determine file type (MIME type)
String getContentType(String filename) {
  if (server.hasArg("download")) return "application/octet-stream";
  if (filename.endsWith(".htm")) return "text/html";
  if (filename.endsWith(".html")) return "text/html";
  if (filename.endsWith(".css")) return "text/css";
  if (filename.endsWith(".js")) return "application/javascript";
  if (filename.endsWith(".png")) return "image/png";
  if (filename.endsWith(".gif")) return "image/gif";
  if (filename.endsWith(".jpg")) return "image/jpeg";
  if (filename.endsWith(".ico")) return "image/x-icon";
  return "text/plain";
}

// 2. The "Nginx-like" Handler
bool handleFileRead(String path) {
  ESP_LOGD(TAG, "handleFileRead: %s", path.c_str());

  // If the path is just "/", load index.html
  if (path.endsWith("/")) path += "index.html";

  // Check if file exists on SD Card
  if (SD_MMC.exists(path)) {
    File file = SD_MMC.open(path);
    String contentType = getContentType(path);
    
    // Efficiently stream the file to the client
    server.streamFile(file, contentType);
    file.close();
    return true;
  }
  
  ESP_LOGD(TAG, "File Not Found: %s", path.c_str());
  return false;
}

void handleFileList() {
  // 1. Open the root directory
  File root = SD_MMC.open("/");
  if (!root || !root.isDirectory()) {
    server.send(500, "text/plain", "Failed to open directory");
    return;
  }

  String output = "[";
  File file = root.openNextFile();
  
  // 2. Loop through files
  bool first = true;
  while (file) {
    if (first) {
      first = false;
    } else {
      output += ","; // Add comma between items
    }
    
    // 3. Append file info to JSON string
    output += "{\"name\":\"";
    output += String(file.name());
    output += "\",\"size\":";
    output += String(file.size());
    output += "}";
    
    file = root.openNextFile();
  }
  
  output += "]";
  
  // 4. Send the response
  server.send(200, "application/json", output);
}


void setup() {
 
  // Disable brownout detector
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
 
  // Start Serial Monitor
  Serial.begin(115200);
 
  // Initialize the camera
  ESP_LOGD(TAG, "Initializing the camera module...");
  configESPCamera();
  ESP_LOGD(TAG, "Camera OK!");
 
  // Initialize the MicroSD
  ESP_LOGD(TAG, "Initializing the MicroSD card module...");
  initMicroSDCard();
 
  ESP_LOGD(TAG, "Delay Time = %u ms", delayTime);

  // Wifi initialization
  wifiInit(WIFI_SSID, WIFI_PWD);
  ESP_LOGD(TAG, "IP Address: %s", WiFi.localIP().toString().c_str());

  // 3. Register the Catch-All Handler
  // If the user requests a specific route we haven't defined, 
  // try to find it on the SD card.
  server.onNotFound([]() {
    if (!handleFileRead(server.uri())) {
      // If file is strictly not found, send 404
      server.send(404, "text/plain", "404: File Not Found");
    }
  });

  server.on("/list", HTTP_GET, handleFileList);

  server.begin();
}
 
void loop() {

  server.handleClient();
 
  // Path where new image will be saved in MicroSD card
  String path = "/image" + String(pictureCount) + ".jpg";
  ESP_LOGD(TAG, "Picture file name: %s", path.c_str());
 
  // Take and Save Photo
  takeNewPhoto(path);
 
  // Increment picture count
  pictureCount++;
 
  // Delay for specified period
  delay(delayTime);
}
