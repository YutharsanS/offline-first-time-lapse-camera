#include <filesystem_control.h>

#include <SD_MMC.h>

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