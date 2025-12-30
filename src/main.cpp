#include <Arduino.h>
// camera libraries
#include <esp_camera.h> // having camera related operations, buit in board
#include <soc/soc.h> // has low level definitions
#include <soc/rtc_cntl_periph.h> // has register address to control the burnout detector
#include <driver/rtc_io.h>

// micro sd libraries
#include <FS.h> // file system create abstraction on different files
#include <SD_MMC.h> // replaces SPI mode for acessing SD card

// eeprom
#include <EEPROM.h> // to store the variables in flash memory

// custom header files
#include <wifi_control.h>
#include <camera_pins.h>
#include <camera_quality_adjustments.h>

// wifi server
#include <WebServer.h>

// Use 1 byte from EEPROM space
#define EEPROM_SIZE 1

// Count picture number
unsigned int pictureCount = 0;
// Define delay time
unsigned int delayTime = 1000;


void configESPCamera() {
  // Configure Camera parameters
 
  // Object to store the camera configuration parameters
  camera_config_t config;
 
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG; // Choices are YUV422, GRAYSCALE, RGB565, JPEG
 
  // Select lower framesize if the camera doesn't support PSRAM
  if (psramFound()) {
    config.frame_size = FRAMESIZE_UXGA; // FRAMESIZE_ + QVGA|CIF|VGA|SVGA|XGA|SXGA|UXGA
    config.jpeg_quality = 10; //10-63 lower number means higher quality
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }
 
  // Initialize the Camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
 
  // Camera quality adjustments
  sensor_t * s = esp_camera_sensor_get();
 
  // Apply camera settings
  s->set_brightness(s, CAM_BRIGHTNESS);
  s->set_contrast(s, CAM_CONTRAST);
  s->set_saturation(s, CAM_SATURATION);
  s->set_special_effect(s, CAM_SPECIAL_EFFECT);
  s->set_whitebal(s, CAM_WHITEBAL);
  s->set_awb_gain(s, CAM_AWB_GAIN);
  s->set_wb_mode(s, CAM_WB_MODE);
  s->set_exposure_ctrl(s, CAM_EXPOSURE_CTRL);
  s->set_aec2(s, CAM_AEC2);
  s->set_ae_level(s, CAM_AE_LEVEL);
  s->set_aec_value(s, CAM_AEC_VALUE);
  s->set_gain_ctrl(s, CAM_GAIN_CTRL);
  s->set_agc_gain(s, CAM_AGC_GAIN);
  s->set_gainceiling(s, (gainceiling_t)CAM_GAIN_CEILING);
  s->set_bpc(s, CAM_BPC);
  s->set_wpc(s, CAM_WPC);
  s->set_raw_gma(s, CAM_RAW_GMA);
  s->set_lenc(s, CAM_LENC);
  s->set_hmirror(s, CAM_HMIRROR);
  s->set_vflip(s, CAM_VFLIP);
  s->set_dcw(s, CAM_DCW);
  s->set_colorbar(s, CAM_COLORBAR);
 
}

void initMicroSDCard() {
  Serial.println("Mounting MicroSD card");
  if (!SD_MMC.begin()){
    Serial.println("MicroSD card mounted failed");
    return;
  }
}

void takeNewPhoto(String path) {
  // Setup frme buffer
  camera_fb_t* fb = esp_camera_fb_get(); // pointer since pass by value requried memory allocation of large amount of image data

  if(!fb) {
    Serial.println("Camera capture failed");
    return; 
  }

  // Save picture to microSD card
  fs::FS &fs = SD_MMC; // create file system abstraction
  File file = fs.open(path.c_str(), FILE_WRITE); // c style character array for underlying C code 
  if (!file) {
    Serial.println("Failed to open file in write mode");
  }
  else {
    file.write(fb->buf, fb->len); // payload, payload length
    Serial.printf("Saved file to path: %s\n", path.c_str());
  }

  // cleanup
  file.close();

  // return the frambe buffer back to the driver for reuse
  esp_camera_fb_return(fb);
}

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
  Serial.println("handleFileRead: " + path);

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
  
  Serial.println("\tFile Not Found: " + path);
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
  Serial.print("Initializing the camera module...");
  configESPCamera();
  Serial.println("Camera OK!");
 
  // Initialize the MicroSD
  Serial.print("Initializing the MicroSD card module... ");
  initMicroSDCard();
 
  Serial.print("Delay Time = ");
  Serial.print(delayTime);
  Serial.println(" ms");

  // Wifi initialization
  wifiInit(WIFI_SSID, WIFI_PWD);
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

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
  Serial.printf("Picture file name: %s\n", path.c_str());
 
  // Take and Save Photo
  takeNewPhoto(path);
 
  // Increment picture count
  pictureCount++;
 
  // Delay for specified period
  delay(delayTime);
}