#ifndef TAR_STREAMER_H
#define TAR_STREAMER_H

#include <Arduino.h>
#include <FS.h>

struct TarHeader {
    char name[100]; char mode[8]; char uid[8]; char gid[8];
    char size[12]; char mtime[12]; char chksum[8]; char typeflag;
    char linkname[100]; char magic[6]; char version[2];
    char uname[32]; char gname[32]; char devmajor[8]; char devminor[8];
    char prefix[155]; char padding[12];
};

class TarStreamer {
public:
    static void createHeader(const String &filename, size_t fileSize, uint8_t *buffer) {
        memset(buffer, 0, 512);
        TarHeader *h = (TarHeader *)buffer;
        
        // Basic Metadata
        snprintf(h->name, 100, "%s", filename.c_str());
        snprintf(h->mode, 8, "%07o", 0644);      // File permissions
        snprintf(h->size, 12, "%011o", fileSize); // Size in octal
        snprintf(h->magic, 6, "ustar");          // Magic string
        h->typeflag = '0';                       // Normal file

        // Calculate Checksum
        memset(h->chksum, ' ', 8); // Checksum is treated as spaces during calc
        unsigned int sum = 0;
        for (int i = 0; i < 512; i++) sum += buffer[i];
        snprintf(h->chksum, 8, "%06o", sum); // Write actual checksum
    }
};

size_t tarChunkCallback(uint8_t *buffer, size_t maxLen, size_t index);

void stopTarStream();

void producerTask(void *pvParameters);

#endif