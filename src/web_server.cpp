#include <web_server.h>
#include <esp_log.h>
#include <LittleFS.h>
#include <tar_streamer.h>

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

void handleDownload(AsyncWebServerRequest *request) {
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
  
}