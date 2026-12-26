#include "udp_server.h"
#include "app_constants.h"
#include <esp_log.h>

const static char* TAG = "UDP_SERVER";

AsyncUDP udp;
const int udpPort = 8000;
std::vector<uint8_t> byte_vector;
const char* FILE_SEPARATOR = "<<EOF>>";

#define CHUNK_LENGTH 1436

uint8_t buffer[CHUNK_LENGTH]; 

void initUDPServer() {

    if(udp.listen(udpPort)){
        ESP_LOGI(TAG, "UDP Listening on port %d ...", udpPort);
    
        udp.onPacket([](AsyncUDPPacket packet){
            if(packet.length()){
                ESP_LOGD(TAG, "Image requested");
            }

        File rootDir = SD_MMC.open(Path::ROOT_STAGE);
        if(!rootDir) {
            ESP_LOGE(TAG, "Failed to open root directory");
            return;
        }

        // first file
        File imageFile = rootDir.openNextFile();
        

        if(!imageFile){
            ESP_LOGE(TAG, "Failed to open file for reading");
            rootDir.close();
            return;
        }

        while(imageFile){

            //skip directories
            if (imageFile.isDirectory()){
                imageFile = rootDir.openNextFile();
                continue;
            }

            while (imageFile.available()){
                
                size_t len = imageFile.read(buffer, sizeof(buffer));
    
                packet.write(buffer, len);
    
                delay(20);
            }
            imageFile.close();

            // Separator packet
            packet.write((uint8_t*)FILE_SEPARATOR, strlen(FILE_SEPARATOR)); // packet.write takes up pointer
            // delay for receiver
            delay(20);

            // next file
            imageFile = rootDir.openNextFile();
        }

        rootDir.close();
        
        // all done feedback
        const char* ALL_DONE = "<<DONE>>";
        packet.write((uint8_t*)ALL_DONE, strlen(ALL_DONE));
        ESP_LOGD(TAG, "Images sent");
        });

    }

}