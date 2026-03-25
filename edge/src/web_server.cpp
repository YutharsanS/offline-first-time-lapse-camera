/**
 * @file    webserver.cpp
 * @author  Yutharsan S.
 * @date    2026-01-14
 * @brief   Implementation of Async Webserver logic
 *
 */

#include <web_server.h>
#include <esp_log.h>
#include <LittleFS.h>
#include <tar_streamer.h>
#include <SD_MMC.h>
#include <filesystem_control.h>
#include <app_constants.h>
#include "config.h"

const static char* TAG = "WEB_SERVER";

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
    if(!success) {
      request->send(204, "text/plain", "No new files");
      return;
    }
  }


  // mark the batch id
  currentBatchID = millis();

  AsyncWebServerResponse *response = request->beginChunkedResponse(
    "application/x-tar",
    tarChunkCallback
  );

  // header info for client to know the batch
  response->addHeader("X-Batch-ID", String(currentBatchID));

  request->send(response);
}


void handleCleanup(AsyncWebServerRequest *request) {
  
  if(SD_MMC.exists(Path::ROOT_STAGE)) {
    deleteStagingDirectory();
    request->send(200, "text/plain", "Cleanup Success");
  } else {
    request->send(409, "text/plain", "Nothing to clean");
  }

}

void sendConfig(AsyncWebServerRequest *request) {
  if(request) {
    getDeviceId();
    request->send(200, "text/plain", Device::currentTroughName.c_str());
  } else {
    request->send(400, "text/plain", "No request received");
  }
}

void receiveConfig(AsyncWebServerRequest *request) { 
  if(request->hasParam("trough_name", true)) {
    Device::currentTroughName = request->getParam("trough_name", true)->value().c_str();
    ESP_LOGI(TAG, "Trough Name is set to %s", Device::currentTroughName.c_str());
    const std::string reply = setDeviceId(Device::currentTroughName);
    // If setDeviceName failed Error is sent.
    if(strcmp(reply.c_str(),"Error!")==0){
      request->send(400,"text/plain","File not found!");
    } else {
      request->send(200, "text/plain", reply.c_str());
    }
  } else {
    request->send(400, "text/plain", "Missing parameter");
  }
}