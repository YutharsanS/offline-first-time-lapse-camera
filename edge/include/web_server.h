#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <ESPAsyncWebServer.h>

void initAsyncWebServer();

/**
 * @brief Callback executed for a GET request to the endpoint /api/download-all
 * @param[in] request Pointer to AsyncWebServerRequest object handling the
 * connection
 * @warning currentBatchID is not thread safe, can be overidden by concurrent
 * operations
 * @see tarChunckCallBack
 */
void handleDownload(AsyncWebServerRequest *request);

/**
 * @brief Callback executed for a GET request to the endpoint /api/cleanup
 * @param[in] request Pointer to AsyncWebServerRequest object handling the
 * connection
 * @warning cleanup implementation is not reliable, needs more work
 */
void handleCleanup(AsyncWebServerRequest *request);

/**
 * @brief Callback executed for a GET request to the endpoint /api/config-push
 * @param[in] request Pointer to AsyncWebServerRequest object handling the
 * connection
 */
void receiveConfig(AsyncWebServerRequest *request);

/**
 * @brief Callback executed for a GET request to the endpoint /api/config-get
 * @param[in] request Pointer to AsyncWebServerRequest object handling the
 * connection
 */
void sendConfig(AsyncWebServerRequest *request);

#endif