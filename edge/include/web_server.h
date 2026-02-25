#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <ESPAsyncWebServer.h>

void initAsyncWebServer();
void handleDownload(AsyncWebServerRequest *request);
void handleCleanup(AsyncWebServerRequest *request);

#endif 