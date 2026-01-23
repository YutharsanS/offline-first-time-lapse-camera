#include <tar_streamer.h>
#include <SD_MMC.h>
#include <app_constants.h>
#include <esp_log.h>
#include <mabutrace.h> 

const static char* TAG = "TAR_STREAMER";

File rootDir;
File currentFile;
bool isStreaming = false;
bool sendHeader = false;
size_t remainingFileBytes = 0;

size_t tarChunkCallback(uint8_t *buffer, size_t maxLen, size_t index) {
    // [TRACE] Measure the total time the network keeps us busy
    TRACE_SCOPE("TarCallback_Total");

    if (index == 0) {
        TRACE_INSTANT("Stream_Reset", COLOR_DARK_RED);
        isStreaming = true;
        if (rootDir) rootDir.close();
        if (currentFile) currentFile.close();
        sendHeader = true;
        remainingFileBytes = 0;

        // [TRACE] Measure Root Open Time
        {
            TRACE_SCOPE("FS_Open_Root");
            rootDir = SD_MMC.open(Path::ROOT_STAGE);
        }
        
        if(!rootDir) {
            ESP_LOGE(TAG, "Failed to open root directory");
            return 0;
        }
    }

    if (index > 0 && !rootDir) {
        return 0;
    }

    size_t bytesWritten = 0;

    while (bytesWritten < maxLen) {
        // State: Search for a file
        if (!currentFile) {
            // [TRACE] CRITICAL: This measures the "Directory Walk" latency
            // If this bar is long, your file system is the bottleneck.
            {
                TRACE_SCOPE("FS_Dir_NextFile");
                currentFile = rootDir.openNextFile();
            }

            if(!currentFile) {
                // EOF Logic
                if (maxLen - bytesWritten >= 1024) {
                    memset(buffer + bytesWritten, 0, 1024);
                    rootDir.close();
                    isStreaming = false;
                    TRACE_INSTANT("Stream_Success", COLOR_GREEN);
                    return bytesWritten + 1024;
                }
                return bytesWritten;
            }

            if (currentFile.isDirectory()) {
                currentFile.close();
                continue;
            }
            sendHeader = true;
        }

        // State: Sending header
        if (sendHeader) {
            if (maxLen - bytesWritten < 512) {
                return bytesWritten;
            }

            // [TRACE] Measure Header Creation (CPU Bound)
            {
                TRACE_SCOPE("CPU_Make_Header");
                TarStreamer::createHeader(currentFile.name(), currentFile.size(), buffer + bytesWritten);
            }

            bytesWritten += 512;
            remainingFileBytes = currentFile.size();
            sendHeader = false;
        }

        // State: Sending data
        if (remainingFileBytes > 0) {
            size_t toRead = min(maxLen - bytesWritten, remainingFileBytes);
            if (toRead == 0) return bytesWritten;

            // [TRACE] CRITICAL: This measures raw SD Card Read Speed
            // If this bar is long, your SD card class/wiring is the bottleneck.
            size_t read = 0;
            {
                TRACE_SCOPE("FS_Read_Data");
                read = currentFile.read(buffer + bytesWritten, toRead);
            }

            bytesWritten += read;
            remainingFileBytes -= read;
        }

        // State: Finishing file (padding)
        if (remainingFileBytes == 0 && !sendHeader) {
            // [TRACE] Measure Padding Logic
            TRACE_SCOPE("CPU_Padding_Logic");

            size_t paddingNeeded = 512 - (currentFile.size() % 512);
            if (paddingNeeded == 512) paddingNeeded = 0;

            if (paddingNeeded > 0) {
                if(maxLen - bytesWritten < paddingNeeded){
                    return bytesWritten;
                }
                memset(buffer + bytesWritten, 0, paddingNeeded);
                bytesWritten += paddingNeeded;
            }

            currentFile.close();
            currentFile = File();
        }
    }

    // [TRACE] Track buffer utilization efficiency
    TRACE_COUNTER("Buffer_Fill_Level", bytesWritten);

    return bytesWritten;
}