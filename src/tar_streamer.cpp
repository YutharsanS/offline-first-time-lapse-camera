#include <tar_streamer.h>
#include <SD_MMC.h>
#include <app_constants.h>
#include <esp_log.h>
#include <mabutrace.h> 
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/stream_buffer.h>


const static char* TAG = "TAR_STREAMER";

// Global Handles
StreamBufferHandle_t xStreamBuffer = NULL;
TaskHandle_t producerTaskHandle = NULL;
volatile bool keepStreaming = false;

// 32KB Buffer logic
#define STREAM_BUFFER_SIZE (32 * 1024) 

// --- THE PRODUCER TASK (Runs on Core 0) ---
void producerTask(void *pvParameters) {
    TRACE_SCOPE("TAR producer");
    // 1. Allocate buffer on HEAP to prevent Stack Overflow
    uint8_t *tempBuffer = (uint8_t *)malloc(4096);
    if (tempBuffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate producer buffer");
        producerTaskHandle = NULL;
        vTaskDelete(NULL);
        return;
    }

    // 2. Open Root Directory
    // Note: Ensure SD_MMC is free to be used here
    File rootDir = SD_MMC.open(Path::ROOT_STAGE);
    if (!rootDir) {
        ESP_LOGE(TAG, "Producer failed to open root");
        free(tempBuffer);
        producerTaskHandle = NULL;
        vTaskDelete(NULL);
        return;
    }

    File file = rootDir.openNextFile();

    while (keepStreaming) {



        if (!file) {
            // EOF of all files. Send two 512-byte blocks of zeros (Standard TAR EOF)
            memset(tempBuffer, 0, 1024);
            xStreamBufferSend(xStreamBuffer, tempBuffer, 1024, portMAX_DELAY);
            break; 
        }

        if (file.isDirectory()) {
            file = rootDir.openNextFile();
            continue;
        }

        {
            TRACE_SCOPE("Create_Header"); 
            TarStreamer::createHeader(file.name(), file.size(), tempBuffer);
            xStreamBufferSend(xStreamBuffer, tempBuffer, 512, portMAX_DELAY);
        }

        // --- Send File Data ---
        size_t remaining = file.size();
        while (remaining > 0 && keepStreaming) {
            size_t toRead = (remaining > 4096) ? 4096 : remaining;
            
            // 1. Trace the SD Card Read (This is the critical metric)
            // We use a block { } to force the scope to end immediately after reading
            {
                TRACE_SCOPE("SD_Read_Chunk"); 
                size_t bytesRead = file.read(tempBuffer, toRead);
                if (bytesRead == 0) break;
                
                // Update variable for the next step
                remaining -= bytesRead;
            } 

            // 2. Trace the Buffer Push (To see if Consumer is slow/full)
            {
                TRACE_SCOPE("Stream_Push");
                xStreamBufferSend(xStreamBuffer, tempBuffer, toRead, portMAX_DELAY);
            }
        }

        // --- Send Padding ---
        size_t padding = 512 - (file.size() % 512);
        if (padding < 512 && padding > 0) {
            memset(tempBuffer, 0, padding);
            xStreamBufferSend(xStreamBuffer, tempBuffer, padding, portMAX_DELAY);
        }

        file.close();
        file = rootDir.openNextFile();
    }

    // Clean up
    if(rootDir) rootDir.close();
    free(tempBuffer);
    
    // IMPORTANT: Signal we are done
    producerTaskHandle = NULL;
    vTaskDelete(NULL);
}

// --- THE CONSUMER CALLBACK (Runs on Network Task) ---
size_t tarChunkCallback(uint8_t *buffer, size_t maxLen, size_t index) {
    TRACE_SCOPE("TAR Chunk callback");
    
    // 1. Initialization (First Call)
    if (index == 0) {
        ESP_LOGI(TAG, "Starting TAR Stream...");
        
        // Reset or Create Buffer
        if (xStreamBuffer != NULL) {
            vStreamBufferDelete(xStreamBuffer);
        }
        xStreamBuffer = xStreamBufferCreate(STREAM_BUFFER_SIZE, 1);

        // Start Producer Task
        keepStreaming = true;
        // Stack size 8192 to be safe
        xTaskCreatePinnedToCore(producerTask, "TarProducer", 8192, NULL, 1, &producerTaskHandle, 0);
    }

    // 2. Fetch Data (THE FIX IS HERE)
    // We wait up to 100ms for data. This handles the SD card "warm up" latency.
    // If we passed 0 here, it would return immediately and close the stream.
    size_t bytesRead = xStreamBufferReceive(xStreamBuffer, buffer, maxLen, pdMS_TO_TICKS(100));

    if (bytesRead == 0) {
        // Buffer is empty. Is the producer dead?
        if (producerTaskHandle == NULL) {
            ESP_LOGI(TAG, "Stream Finished (Producer Dead)");
            return 0; // Truly EOF
        }
        
        // Producer is alive but slow? 
        // We return 0, which might close connection, but we waited 100ms already.
        // Usually, 100ms is enough for SD to read 4KB.
        // If this hits, your SD card is stalling for >100ms.
        return 0; 
    }

    return bytesRead;
}