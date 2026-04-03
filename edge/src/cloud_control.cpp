#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "app_constants.h"

// logging
#include <esp_log.h>

static char urlBuffer[2048]; 

static const char* TAG = "CLOUD";

/**
 * @brief Get the Presigned Url object
 * 
 * @details
 * 1. Device authentication is done through a mutual secret key visible to devices and the AWS lambda server,
 *  and baked into the firmware during the compilation.
 * 2. Static variable is used for URL to prevent automatic destruction of stack variables(stored in .Data segment)
 * 
 */
char* getPresignedUrl(const char* object_name, const char* bucket_name) {
    ESP_LOGI(TAG, "Getting presigned URL");

    HTTPClient http;

    if(!http.begin(Cloud::API_ENDPOINT)){
        ESP_LOGE(TAG, "Failed to connect to API endpoint");
        return NULL;
    }

    // Headers
    http.addHeader("Content-Type", "application/json");
    http.addHeader("x-api-key", LAMBDA_SECRET);

    // Retrive the json body
    JsonDocument doc;

    doc["bucket_name"] = bucket_name;
    doc["object_name"] = object_name;
    doc["expiration"] = "300";

    // String Serialization
    String jsonString;
    serializeJson(doc, jsonString);

    // POST request
    int httpResponseCode = http.POST(jsonString);
    ESP_LOGD(TAG, "Response code: %d", httpResponseCode);
    
    // Track the sucesss of the request
    bool success = false;
    if (httpResponseCode == 200) {
        success = true;
        String payload = http.getString();

        strncpy(urlBuffer, payload.c_str(), sizeof(urlBuffer) - 1);
        urlBuffer[sizeof(urlBuffer) - 1] = '\0';
    } else {
        ESP_LOGE(TAG, "Error on sending POST: %s", http.errorToString(httpResponseCode).c_str());
        urlBuffer[0] = '\0';
    }

    // cleanup
    http.end();

    // detect request failure
    if (!success) { 
        return NULL;
    }

    ESP_LOGD(TAG, "URI: %s", urlBuffer);
    return urlBuffer;
}
/**
 * @brief uploads image to AWS s3 bucket
 * 
 * @details
 * The URL received from getPresignedUrl() function has already signed to handle
 * 1. PUT request
 * 2. image/jpeg Content-Type
 */
bool uploadPhotoToS3(char* uri, uint8_t* imageBuffer, size_t image_size) {
    ESP_LOGI(TAG, "Starting image upload...");

    ESP_LOGD(TAG, "Image size: %d", image_size);

    // http client
    HTTPClient http;

    if(!http.begin(uri)) {
        ESP_LOGE(TAG, "Failed to connect presigned url");
        return false;
    }

    http.addHeader("Content-Type", "image/jpeg");
    http.addHeader("Content-Length", String(image_size));

    // upload
    int httpResponseCode = http.PUT(imageBuffer, image_size);
    ESP_LOGD(TAG, "Response code: %d", httpResponseCode);

    bool success = false;
    if (httpResponseCode == 200) {
        ESP_LOGI(TAG, "File uploaded successfully");
        success = true;
    } else {
        ESP_LOGE(TAG, "S3 upload failed, Error: %s", http.errorToString(httpResponseCode).c_str());
        // response body
        String response_body = http.getString();
        ESP_LOGE(TAG, "AWS response: %s", response_body.c_str());
    }

    // cleanup
    http.end();

    return success;
}

bool uploadPhotoToEdge(const char* targetUrl, uint8_t* imageBuffer, size_t image_size) {
    ESP_LOGI(TAG, "Starting edge image upload...");
    ESP_LOGD(TAG, "Image size: %d bytes", image_size);

    // http client
    HTTPClient http;

    // Begin connection to the local Raspberry Pi Flask server
    if(!http.begin(targetUrl)) {
        ESP_LOGE(TAG, "Failed to connect to edge node URL");
        return false;
    }

    // Tell the Pi we are sending raw JPEG binary data
    http.addHeader("Content-Type", "image/jpeg");
    http.addHeader("Content-Length", String(image_size));

    // Execute the upload
    // CRITICAL CHANGE: S3 uses PUT, but standard web webservers use POST
    int httpResponseCode = http.POST(imageBuffer, image_size);
    ESP_LOGD(TAG, "Response code: %d", httpResponseCode);

    bool success = false;
    if (httpResponseCode == 200) {
        ESP_LOGI(TAG, "File uploaded to Edge Node successfully");
        success = true;
    } else {
        ESP_LOGE(TAG, "Edge upload failed, Error: %s", http.errorToString(httpResponseCode).c_str());
        // response body from the Flask app
        String response_body = http.getString();
        ESP_LOGE(TAG, "Server response: %s", response_body.c_str());
    }

    // cleanup
    http.end();

    return success;
}

