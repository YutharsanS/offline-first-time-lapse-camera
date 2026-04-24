/**
 * @file filesystem_control.cpp
 * @author Yutharsan Sivapalan
 * @brief Management of SD card and Flash storages
 * @version 1.0
 * @date 2026-01-16
 * @details
 * This module manages two distinct storage mediums.
 * * **1. SD_MMC: SD Card Management** * Implements a "Forward and Serve"
 * pattern:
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

#include <app_constants.h>
#include <filesystem_control.h>
#include "iotcore.h"

#include <LittleFS.h>
#include <SD_MMC.h>

// loging tag for the file
#include <esp_log.h>
static const char* TAG = "FILE_SYSTEM";

#include "config.h"


void initMicroSDCard() {
  ESP_LOGI(TAG, "Mounting MicroSD card.....\n");
  // account for dynamic pin matrix
  SD_MMC.setPins(39, 38, 40);
  if (!SD_MMC.begin("/sdcard", true)){ // 1 bit mode for s3 chips to avoid pin conflict
    ESP_LOGE(TAG, "MicroSD card mounted failed\n");
    return;
  }

  // create a spool directory
  if (!SD_MMC.exists("/spool")) {
    SD_MMC.mkdir("/spool");
  }

  ESP_LOGI(TAG, "Stroage Iniitalized");
}

void initFileSystem() {
  // LittleFS initialization
  ESP_LOGI(TAG, "Initializing LittleFS...");
  if (!LittleFS.begin(true)) {
    ESP_LOGE(TAG, "LittleFS Mount Failed");
    return;
  }
}

bool stageFileForDownload() {
  // safety check: forcing previous staging
  if (SD_MMC.exists(Path::ROOT_STAGE)) {
    ESP_LOGW(TAG, "Already staged. Client must finish previous batch");
    return true;
  }

  // safety check: checking if there's aything to stage
  File spool = SD_MMC.open("/spool");
  if (!spool || !spool.isDirectory()) {
    ESP_LOGD(TAG, "/spool is empty or doesn't exist");
    return false;
  }

  // Critical: NOT ATOMIC
  // Not safe under Async operations
  // Renaming to stage
  if (SD_MMC.rename("/spool", Path::ROOT_STAGE)) {
    SD_MMC.mkdir("/spool");
    ESP_LOGI(TAG, "File Staging Successful");
    return true;
  } else {
    ESP_LOGE(TAG, "Staging Error");
    return false;
  }
}

void deleteStagingDirectory() {
  if (!SD_MMC.exists(Path::ROOT_STAGE)) {
    return;
  }

  File stage = SD_MMC.open(Path::ROOT_STAGE);
  File file = stage.openNextFile();

  while (file) {
    SD_MMC.remove(file.path());
    file = stage.openNextFile();
  }

  SD_MMC.rmdir(Path::ROOT_STAGE);
  ESP_LOGI(TAG, "Staging Deleted");
}

std::string getTimeStamp() {
  //get current time
  std::time_t now = std::time(nullptr);
  std::tm *local_time = std::localtime(&now);

  assert(local_time != nullptr);

  if (local_time == nullptr) {
    ESP_LOGW(TAG, "Time convertion falied, fallback to default time");
  }

  char buffer[20];

  // memory safe: boundary check
  std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H-%M-%S", local_time);

  return std::string(buffer); // returns a copy
}

std::string getNewFileName() {
  char buffer[100];
  const std::string timestamp = getTimeStamp();
  
  std::snprintf(buffer, sizeof(buffer), "%s_%s", Device::deviceID.c_str(), timestamp.c_str());

  return buffer;
}

/**
 * @brief Set the Device device id
 * 
 * @param device_id Device id assign by external
 * @return std::string 
 */
std::string setDeviceId(std::string device_id){
  const int ID_LENDGTH = 50;

  // set the variable
  Device::deviceID = device_id;

  // Validate device_id
  if(device_id.empty() || device_id.size() > ID_LENDGTH){
    device_id = "Default";
  }

  // Writing the new device id to the file system
  File file = LittleFS.open(Path::ROOT_CONFIG, "w");

  if(!file){
    return "Error!";
  }

  file.print(device_id.c_str());
  file.close();

  // Fetching device id from the file system
  file = LittleFS.open(Path::ROOT_CONFIG,"r");
  if(!file){
    return "Error!";
  }
  String temp = file.readString(); // Arduino string
  temp.trim();
  std::string stored_id = temp.c_str();  
  file.close();
  return stored_id;
}

/**
 * @brief Get the device id
 * 
 * @return std::string device id available or Empty for empty
 */
bool getDeviceId(){
  if(!LittleFS.exists(Path::ROOT_CONFIG)){
    // If the file location is empty
    Device::deviceID = "Default";
    return false;
  }else{
    File file = LittleFS.open(Path::ROOT_CONFIG, "r");
    if(!file){
      // If the file is unreadable
      Device::deviceID = "Default";
      return false;
    }

    String temp = file.readString();
    file.close();

    temp.trim();
    Device::deviceID = temp.c_str();
    return true;
  }
}


void resetDeviceConfig(){
  File config_file = LittleFS.open(Path::ROOT_CONFIG, "w");
  File topic_file = LittleFS.open(Path::ROOT_TOPIC, "w");
  std::string throughName = "Default";

  if(!config_file || !topic_file){
    ESP_LOGE(TAG, "Error trying access config file!");
    return;
  }

  config_file.print(throughName.c_str());
  topic_file.print(throughName.c_str());
}
/**
 * @brief Get the mqtt topic
 * 
 * @return std::string device id available or "Default" for empty
 */
bool getMqttTopic(){
  if(!LittleFS.exists(Path::ROOT_CONFIG)){
    // If the file location is empty
    mqtt_topic = "Default";
    return false;
  }else{
    File file = LittleFS.open(Path::ROOT_CONFIG, "r");
    if(!file){
      // If the file is unreadable
      mqtt_topic = "Default";
      return false;
    }

    String temp = file.readString();
    file.close();

    temp.trim();
    mqtt_topic = temp.c_str();
    return true;
  }
}

/**
 * @brief Set the Device device id
 * 
 * @param device_id Device id assign by external
 * @return std::string 
 */
std::string setMqttTopic(std::string topic){
  const int ID_LENDGTH = 50;

  // Validate device_id
  if(topic.empty() || topic.size() > ID_LENDGTH){
    topic = "Default";
  }

  // Writing the new device id to the file system
  File file = LittleFS.open(Path::ROOT_TOPIC, "w");

  if(!file){
    return "Error!";
  }

  file.print(topic.c_str());
  file.close();

  // Fetching device id from the file system
  file = LittleFS.open(Path::ROOT_TOPIC,"r");
  if(!file){
    return "Error!";
  }
  String temp = file.readString(); // Arduino string
  temp.trim();
  std::string stored_id = temp.c_str();  file.close();
  return stored_id;
}
