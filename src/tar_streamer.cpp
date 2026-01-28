#include <tar_streamer.h>
#include <SD_MMC.h>
#include <app_constants.h>
#include <esp_log.h>
#include <mabutrace.h> 

const static char* TAG = "TAR_STREAMER";

// Global State Variables
File rootDir;
File currentFile;
bool isStreaming = false;
size_t remainingFileBytes = 0;

// NEW: Header State Machine variables to allow partial header writes
uint8_t headerBuffer[512];
size_t headerBytesSent = 0;
bool processingHeader = false; 

size_t tarChunkCallback(uint8_t *buffer, size_t maxLen, size_t index) {
    TRACE_SCOPE("TarCallback_Total");

    if (index == 0) {
        TRACE_INSTANT("Stream_Reset", COLOR_DARK_RED);
        isStreaming = true;
        processingHeader = false;
        headerBytesSent = 0;
        
        if (rootDir) rootDir.close();
        if (currentFile) currentFile.close();
        remainingFileBytes = 0;

        {
            TRACE_SCOPE("FS_Open_Root");
            rootDir = SD_MMC.open(Path::ROOT_STAGE);
        }
        
        if(!rootDir) {
            ESP_LOGE(TAG, "Failed to open root directory");
            return 0;
        }
    }

    if (index > 0 && !rootDir) return 0;

    size_t bytesWritten = 0;

    while (bytesWritten < maxLen) {
        
        // 1. STATE: Find Next File
        // Only enter if we aren't currently busy sending a file or a header
        if (!currentFile && !processingHeader) {
            {
                TRACE_SCOPE("FS_Dir_NextFile");
                currentFile = rootDir.openNextFile();
            }

            if (!currentFile) {
                // EOF Logic: Pad with zeros
                size_t remainingSpace = maxLen - bytesWritten;
                size_t paddingToWrite = (remainingSpace > 1024) ? 1024 : remainingSpace;
                
                memset(buffer + bytesWritten, 0, paddingToWrite);
                
                // Only stop if we successfully wrote the full 1024 byte TAR EOF marker
                if (paddingToWrite == 1024) {
                    rootDir.close();
                    isStreaming = false;
                    TRACE_INSTANT("Stream_Success", COLOR_GREEN);
                    return bytesWritten + paddingToWrite;
                }
                return bytesWritten + paddingToWrite; 
            }

            if (currentFile.isDirectory()) {
                currentFile.close();
                continue;
            }

            // Prepare Header (Store in RAM, don't write to network yet)
            {
                TRACE_SCOPE("CPU_Make_Header");
                TarStreamer::createHeader(currentFile.name(), currentFile.size(), headerBuffer);
            }
            
            processingHeader = true;
            headerBytesSent = 0;
            remainingFileBytes = currentFile.size();
        }

        // 2. STATE: Send Header (Optimized for Partial Sends)
        if (processingHeader) {
            TRACE_SCOPE("Mem_Write_Header");
            
            size_t headerRemaining = 512 - headerBytesSent;
            size_t spaceInPacket = maxLen - bytesWritten;
            size_t toWrite = min(headerRemaining, spaceInPacket);
            
            memcpy(buffer + bytesWritten, headerBuffer + headerBytesSent, toWrite);
            
            bytesWritten += toWrite;
            headerBytesSent += toWrite;

            if (headerBytesSent >= 512) {
                processingHeader = false; // Done with header, ready for data
            } else {
                // Packet is full! Return now.
                // We will pick up exactly where we left off next time.
                return bytesWritten;
            }
        }

        // 3. STATE: Send Data
        if (remainingFileBytes > 0 && !processingHeader) {
            size_t toRead = min(maxLen - bytesWritten, remainingFileBytes);
            if (toRead == 0) return bytesWritten;

            size_t read = 0;
            {
                TRACE_SCOPE("FS_Read_Data");
                read = currentFile.read(buffer + bytesWritten, toRead);
            }

            bytesWritten += read;
            remainingFileBytes -= read;
        }

        // 4. STATE: File Padding (512-byte alignment)
        if (remainingFileBytes == 0 && !processingHeader) {
            TRACE_SCOPE("CPU_Padding_Logic");

            size_t paddingNeeded = 512 - (currentFile.size() % 512);
            if (paddingNeeded == 512) paddingNeeded = 0;

            if (paddingNeeded > 0) {
                size_t spaceInPacket = maxLen - bytesWritten;
                
                // Optimization: If we can't fit the padding, just return.
                // Padding is small (max 511 bytes), so splitting it is rarely needed.
                // Returning early here is acceptable as it happens only once per file.
                if (spaceInPacket < paddingNeeded) {
                    return bytesWritten;
                }
                
                memset(buffer + bytesWritten, 0, paddingNeeded);
                bytesWritten += paddingNeeded;
            }

            currentFile.close();
            currentFile = File(); // Reset for next loop
        }
    }

    TRACE_COUNTER("Buffer_Fill_Level", bytesWritten);
    return bytesWritten;
}