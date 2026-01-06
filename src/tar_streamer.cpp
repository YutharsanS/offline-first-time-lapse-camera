#include <tar_streamer.h>
#include <SD_MMC.h>

// State variables for streaming
File rootDir;
File currentFile;
bool isStreaming;
bool sendHeader;
size_t remainingFileBytes;

size_t tarChunkCallback(uint8_t *buffer, size_t maxLen, size_t index) {
    size_t written = 0;

    // Reset Logic - page refreshes starts a fresh download
    if (index == 0) {
        // Close everything, open root
    }

    // Buffer filling
    while (written < maxLen) {
        // State: search for a file
        if (!currentFile) {
            currentFile = rootDir.openNextFile();
            if(!currentFile) {
                // can't open files anymore - EOF
                // clean up
                // return the final size
            }

            sendHeader = true; // file is there, prepare header
        }

        // State: Sending header
        if (sendHeader) {
            // check if we have 512 bytes in buffer
            // create header and write to buffer
            sendHeader = false;
            continue; //(restart the loop to progress the state machine)
        }

        // State: Sending data
        if (remainingFileBytes > 0) {
            // read min(buffer size, bytes left in file)
            // update 'written' and 'remaining file bytes'
        }

        // State: Finishing file (padding)
        if (remainingFileBytes == 0 && !sendHeader) {
            // calculate padding needed to reach 512 alignment
            // check if we have space in buffer for padding
            // write padding zeros
            // close the file to restart everything
        }
    }

    return written;
}