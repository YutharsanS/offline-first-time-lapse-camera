#include <web_server.h>
#include <esp_log.h>
#include <LittleFS.h>
#include <tar_streamer.h>

const static char* TAG = "WEB_SERVER";

AsyncWebServer server(80);

void initAsyncWebServer() {
    ESP_LOGI(TAG, "Initializing Async Web Server....");

    // route UI
    server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html");

    // route http stream
    server.on("/api/download-all", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginChunkedResponse(
      "application/x-tar",
      tarChunkCallback
    );
    request->send(response);
  });

  server.begin();
}