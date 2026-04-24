/**
 * @file    webserver.cpp
 * @author  Yutharsan S.
 * @date    2026-01-14
 * @brief   Implementation of Async Webserver logic
 *
 */

#include "config.h"
#include <LittleFS.h>
#include <SD_MMC.h>
#include <app_constants.h>
#include <esp_log.h>
#include <filesystem_control.h>
#include <tar_streamer.h>
#include <web_server.h>
#include <iotcore.h>
#include <string>


const static char *TAG = "WEB_SERVER";

// track the batch
unsigned long currentBatchID = 0;

AsyncWebServer server(80);

void initAsyncWebServer() {
  ESP_LOGI(TAG, "Initializing Async Web Server....");

  // route UI
  server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

  // route http stream
  server.on("/api/download-all", HTTP_GET, handleDownload);

  // route cleanup
  server.on("/api/cleanup", HTTP_POST, handleCleanup);

  // route send through name
  server.on("/api/config-get", HTTP_GET, sendConfig);

  // route receive through name
  server.on("/api/config-push", HTTP_POST, receiveConfig);

  server.begin();
}

void handleDownload(AsyncWebServerRequest *request) {

  // Data preparation : Staging
  if (!SD_MMC.exists(Path::ROOT_STAGE)) {
    bool success = stageFileForDownload(); // stagiing happens
    if (!success) {
      request->send(204, "text/plain", "No new files");
      return;
    }
  }

  // mark the batch id
  currentBatchID = millis();

  AsyncWebServerResponse *response =
      request->beginChunkedResponse("application/x-tar", tarChunkCallback);

  // header info for client to know the batch
  response->addHeader("X-Batch-ID", String(currentBatchID));

  request->send(response);
}

void handleCleanup(AsyncWebServerRequest *request) {

  if (SD_MMC.exists(Path::ROOT_STAGE)) {
    deleteStagingDirectory();
    request->send(200, "text/plain", "Cleanup Success");
  } else {
    request->send(409, "text/plain", "Nothing to clean");
  }
}

void sendConfig(AsyncWebServerRequest *request) {
  if(request) {
    getDeviceId(); // Populates the current config variables

    // Create a buffer large enough to hold our JSON string
    char jsonBuffer[256];
    
    // Format the JSON safely without using the += operator
    snprintf(jsonBuffer, sizeof(jsonBuffer), 
             "{\"id\":\"%s\",\"region\":\"%s\",\"factoryId\":\"%s\"}", 
             Device::currentTroughID.c_str(),
             Device::currentRegion.c_str(),
             Device::currentFactoryID.c_str());

    // Send the formatted buffer
    request->send(200, "application/json", jsonBuffer);
  } else {
    request->send(400, "text/plain", "No request received");
  }
}

void receiveConfig(AsyncWebServerRequest *request) { 
  // Check that ALL required parameters are present in the POST request
  if(request->hasParam("trough_id", true) && 
     request->hasParam("trough_region", true) && 
     request->hasParam("trough_factory_id", true)) {
      
    // Extract values
    Device::currentTroughID = request->getParam("trough_id", true)->value().c_str();
    Device::currentRegion = request->getParam("trough_region", true)->value().c_str();
    Device::currentFactoryID = request->getParam("trough_factory_id", true)->value().c_str();

    // Prepre topic 
    mqtt_topic = Device::currentRegion + "/" + Device::currentFactoryID + "/" + Device::currentTroughID;


    ESP_LOGI(TAG, "Config Set - ID: %s, Region: %s, Factory: %s", 
             Device::currentTroughID.c_str(),
             Device::currentRegion.c_str(),
             Device::currentFactoryID.c_str());
      
    char buffer[128];
    // FIX: Removed the extra %s and added .c_str() to prevent ESP32 memory panics
    std::snprintf(buffer, sizeof(buffer), "%s_%s_%s", 
                  Device::currentRegion.c_str(), 
                  Device::currentFactoryID.c_str(), 
                  Device::currentTroughID.c_str());

    const std::string reply = setDeviceId(buffer);
    const std::string topic_reply = setMqttTopic(mqtt_topic.c_str());

    ESP_LOGD(TAG, "Device ID: %s", Device::deviceID.c_str());
    
    // If setDeviceName failed Error is sent.
    if(strcmp(reply.c_str(), "Error!") == 0) {
      request->send(500, "text/plain", "Failed to save configuration!");
    } else {
      // Send "OK" back to the frontend to trigger the success message
      request->send(200, "text/plain", "OK");
    }
  } else {
    request->send(400, "text/plain", "Missing parameters");
  }
}