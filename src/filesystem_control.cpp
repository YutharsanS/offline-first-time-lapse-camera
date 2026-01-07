#include <filesystem_control.h>

#include <SD_MMC.h>
#include <LittleFS.h>

// loging tag for the file
#include <esp_log.h>
static const char* TAG = "FILE_SYSTEM";

void initMicroSDCard() {
  ESP_LOGI(TAG, "Mounting MicroSD card.....\n");
  if (!SD_MMC.begin()){
    ESP_LOGE(TAG, "MicroSD card mounted failed\n");
    return;
  }
}

void initFileSystem(){
  // LittleFS initialization
  ESP_LOGI(TAG, "Initializing LittleFS...");
  if (!LittleFS.begin(true)) {
    ESP_LOGE(TAG, "LittleFS Mount Failed");
    return;
  }
}