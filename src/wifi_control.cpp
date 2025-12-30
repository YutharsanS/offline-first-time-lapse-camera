// helper functions signatures
#include <wifi_control.h>

#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClient.h>

#include <iostream>
#include <Arduino.h>

void wifiInit( const char* SSID, const char* PWD){
    WiFi.begin(SSID, PWD);

    while(WiFi.status() != WL_CONNECTED) {
        std::cout << "Reconnecting" << std::endl;
        delay(1000);
    }
}

