/**
 * @file    webserver.cpp
 * @author  Yutharsan S.
 * @date    2026-01-14
 * @brief   Implementation of Async Webserver logic
 *
 * @copyright Copyright (c) 2025
 */

#include <web_server.h>
#include <esp_log.h>
#include <LittleFS.h>
#include <tar_streamer.h>
#include <SD_MMC.h>
#include <filesystem_control.h>
#include <app_constants.h>
#include <mabutrace.h>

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

  // cleanup route
  server.on("/api/cleanup", HTTP_POST, handleCleanup);

  server.begin();
}

/**
 * @brief Callback executed for a GET request to the endpoint /api/download-all
 * @param[in] request Pointer to AsyncWebServerRequest object handling the connection
 * @warning currentBatchID is not thread safe, can be overidden by concurrent operations
 * @see tarChunckCallBack 
*/
void handleDownload(AsyncWebServerRequest *request) {

  TRACE_SCOPE("TAR_DOWNLOAD");

  // Disable Nagel's algorithm
  // if(request->client()) {
  //   request->client()->setNoDelay(true);
  // }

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

/**
 * @brief Callback executed for a GET request to the endpoint /api/cleanup
 * @param[in] request Pointer to AsyncWebServerRequest object handling the connection
 * @warning cleanup implementation is not reliable, needs more work
*/
void handleCleanup(AsyncWebServerRequest *request) {
  // // security check - header check
  // if (!request->hasHeader("X-Batch-ID")) {
  //   request->send(400, "text/plain", "Missing Batch ID");
  //   ESP_LOGW(TAG, "Batch ID not found in the request");
  //   return ;
  // }

  // String clientBatchID = request->getHeader("X-Batch-ID")->value();

  // // security check - batchID check
  // if (clientBatchID.toInt() == currentBatchID) {
  //   int count = 0;
  //   File root = SD_MMC.open("/");
  //   File file = root.openNextFile();

  //   while (file) {
  //     if(!file.isDirectory()){
  //       String path = String("/") + file.name();
  //       // TODO: File deletion, for now, deletes everything
  //       SD_MMC.remove(path);
  //       count++;
  //     }

  //     file = root.openNextFile();
  //   }
  //   request->send(200, "text/plain", "Deleted " + String(count) + " files");
  // } else {
  //   request->send(409, "text/plain", "Batch ID Mismatch - cleanup aborted");
  // }


  if(SD_MMC.exists(Path::ROOT_STAGE)) {
    deleteStagingDirectory();
    request->send(200, "text/plain", "Cleanup Suceess");
  } else {
    request->send(409, "text/plain", "Nothing to clean");
  }

}