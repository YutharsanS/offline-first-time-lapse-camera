/**
 * @file filesystem_control.cpp
 * @author Yutharsan Sivapalan
 * @brief Management of SD card and Flash storages
 * @version 1.0
 * @date 2026-01-16
 * @details
 * This module manages two distinct storage mediums.
 * * **1. SD_MMC: SD Card Management** * Implements a "Forward and Serve" pattern:
 * ```text
 * / (root)
 * ├── /spool/      # Camera task dumps output images here
 * └── /staging/    # Files moved here temporarily for serving/upload
 * ```
 * * **2. LittleFS: Flash Memory Management**
 * ```text
 * / (root)
 * └── [TODO: Define Config Structure]
 * ```
 */


#include <filesystem_control.h>
#include <app_constants.h>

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

  // create a spool directory 
  if(!SD_MMC.exists("/spool")){
    SD_MMC.mkdir("/spool");
  }


  ESP_LOGI(TAG, "Stroage Iniitalized"); 
}

void initFileSystem(){
  // LittleFS initialization
  ESP_LOGI(TAG, "Initializing LittleFS...");
  if (!LittleFS.begin(true)) {
    ESP_LOGE(TAG, "LittleFS Mount Failed");
    return;
  }
}

/**
 * @brief Stages the all the files in /spool directory
 * @param[out] bool is return to indicate the success of staging
 * @warning uses NON-ATOMIC operations, more reliable approaches to be taken to account failures
*/
bool stageFileForDownload() {
  // safety check: forcing previous staging
  if (SD_MMC.exists(Path::ROOT_STAGE)){
    ESP_LOGW(TAG, "Already staged. Client must finish previous batch");
    return true;
  }

  // safety check: checking if there's aything to stage
  File spool = SD_MMC.open("/spool");
  if(!spool || !spool.isDirectory()){
    ESP_LOGD(TAG, "/spool is empty or doesn't exist");
    return false;
  }

  // Critical: NOT ATOMIC
  // Not safe under Async operations
  // Renaming to stage
  if(SD_MMC.rename("/spool", Path::ROOT_STAGE)){
    SD_MMC.mkdir("/spool");
    ESP_LOGI(TAG, "File Staging Successful");
    return true;
  } else {
    ESP_LOGE(TAG, "Staging Error");
    return false;
  }
}

/**
 * @brief Excecuted upon POST request to /api/, deletes `/staging` directory 
 * @warning uses NON-ATOMIC operations, more reliable approaches to be taken to account failures
*/
void deleteStagingDirectory() {
  if (!SD_MMC.exists(Path::ROOT_STAGE)){
    return;
  }

  File stage = SD_MMC.open(Path::ROOT_STAGE);
  File file = stage.openNextFile(); 

  while(file){
    SD_MMC.remove(file.path());
    file = stage.openNextFile();
  }

  SD_MMC.rmdir(Path::ROOT_STAGE);
  ESP_LOGI(TAG, "Staging Deleted");
}

std::string getNewFileName() {
  //get current time
  std::time_t now = std::time(nullptr);
  std::tm* local_time = std::localtime(&now);

  char buffer[20];

  std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H-%M-%S", local_time);

  return std::string(buffer);
}