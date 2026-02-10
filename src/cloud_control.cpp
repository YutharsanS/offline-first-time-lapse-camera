#include <HTTPClient.h>
#include <cJSON.h>

#include "app_constants.h"

// logging
#include <esp_log.h>

static char urlBuffer[512]; 

static const char* TAG = "CLOUD";

char* getPresignedUrl(char* object_name, char* bucket_name) {
    ESP_LOGI(TAG, "Getting presigned URL");

    HTTPClient http;

    if(!http.begin(Cloud::API_ENDPOINT)){
        ESP_LOGE(TAG, "Failed to connect to API endpoint");
        return "";
    }

    // Headers
    http.addHeader("Content-Type", "application/json");
    http.addHeader("x-api-key", LAMBDA_SECRET);

    // Retrive the json body
    cJSON *json = cJSON_CreateObject();

    cJSON_AddStringToObject(json, "bucket_name", bucket_name);
    cJSON_AddStringToObject(json, "object_name", object_name);
    cJSON_AddStringToObject(json, "expiration", "300"); 

    char* postData = cJSON_PrintUnformatted(json);

    // POST request

    http.POST(postData);
    
    String payload = http.getString();
    strncpy(urlBuffer, payload.c_str(), sizeof(urlBuffer) - 1);
    urlBuffer[sizeof(urlBuffer) - 1] = '\0';

    // cleanup
    free(postData);
    http.end();
    cJSON_Delete(json);

    return urlBuffer;
}
