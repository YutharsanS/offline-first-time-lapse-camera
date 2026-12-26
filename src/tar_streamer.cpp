#include <tar_streamer.h>
#include <SD_MMC.h>
#include <app_constants.h>
#include <esp_log.h>

const static char* TAG = "TAR_STREAMER";

// State variables for streaming
File rootDir;
File currentFile;
bool isStreaming = false;
bool sendHeader = false;
size_t remainingFileBytes = 0;

size_t tarChunkCallback(uint8_t *buffer, size_t maxLen, size_t index) {
    // Reset Logic - page refreshes starts a fresh download
    if (index == 0) {
        // Close everything, open root
        isStreaming = true;
        if (rootDir) rootDir.close(); // closing the resources if they are not closed properly critical since download intterputs are very common
        if (currentFile) currentFile.close();
        sendHeader = true;
        remainingFileBytes = 0;

        rootDir = SD_MMC.open(Path::ROOT_STAGE);
        if(!rootDir) {
            ESP_LOGE(TAG, "Failed to open root directory");
            return 0;
        }
    }

    if (index > 0 && !rootDir) {
        ESP_LOGD(TAG, "Directory is closed mid stream, streaming stops");
        return 0;
    }

    // intialize bytesWritten
    size_t bytesWritten = 0;

    // Buffer filling
    while (bytesWritten < maxLen) {
        // State: search for a file
        if (!currentFile) {
            currentFile = rootDir.openNextFile();
            if(!currentFile) {
                // can't open files anymore - EOF
                // clean up
                // return the final size
                if (maxLen - bytesWritten >= 1024) {
                    memset(buffer + bytesWritten, 0, 1024); // pad the rest of the bytes with 0 for 1024 bits : TAR EOF

                    //clean up
                    rootDir.close();
                    isStreaming = false;
                    ESP_LOGD(TAG, "Stream Done: Success!");
                    return bytesWritten + 1024; // stop transmission and accoutn for the EOF
                }

                return bytesWritten; // wait for bufferspace to write EOF
            }

            if (currentFile.isDirectory()) {
                currentFile.close();
                continue;
            }

            sendHeader = true; // file is there, prepare header
        }

        // State: Sending header
        if (sendHeader) {
            // check if we have 512 bytes in buffer
            // create header and write to buffer
            if (maxLen - bytesWritten < 512) {
                return bytesWritten; // return with the current data, wait for fresh buffer
            }

            TarStreamer::createHeader(currentFile.name(), currentFile.size(), buffer + bytesWritten); // not an EOF, write the header

            bytesWritten += 512;
            remainingFileBytes = currentFile.size(); // actual file size that's gonna be sent
            sendHeader = false; // skip writing header 
        }

        // State: Sending data
        if (remainingFileBytes > 0) {
            // read min(buffer size, bytes left in file)
            // update 'written' and 'remaining file bytes'
            size_t toRead = min(maxLen - bytesWritten, remainingFileBytes);
            if (toRead == 0) return bytesWritten;

            size_t read = currentFile.read(buffer + bytesWritten, toRead);
            bytesWritten += read;
            remainingFileBytes -= read;
        }

        // State: Finishing file (padding)
        if (remainingFileBytes == 0 && !sendHeader) {
            // calculate padding needed to reach 512 alignment
            // check if we have space in buffer for padding
            // write padding zeros
            // close the file to restart everything
            if (remainingFileBytes == 0 && !sendHeader) {
                size_t paddingNeeded = 512 - (currentFile.size() % 512);
                if (paddingNeeded == 512) paddingNeeded = 0;

                if (paddingNeeded > 0) {
                    if(maxLen - bytesWritten < paddingNeeded){
                        return bytesWritten; // can't pad
                    }

                    memset(buffer + bytesWritten, 0, paddingNeeded);
                    bytesWritten += paddingNeeded;
                }
            }

            // safety cleanup
            currentFile.close();
            currentFile = File(); // reset the file
        }
    }

    return bytesWritten;
}
