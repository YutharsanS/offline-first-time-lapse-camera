#ifndef WIFI_CONTROL_H
#define WIFI_CONTROL_H

#include <WiFiManager.h>

// The following macro is conflicting between Webserver.h and ESPAsyncWebServer.h
#ifdef HTTP_ANY
    #undef HTTP_ANY
#endif

extern WiFiManager wm;

// Wifi credentials are passed through .ini files using platform io
void wifiInit();

#endif