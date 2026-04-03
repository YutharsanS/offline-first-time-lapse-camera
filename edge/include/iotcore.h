#ifndef IOTCORE_H
#define IOTCORE_H


#include <WiFiClientSecure.h>
#include <PubSubClient.h>

#include "oled.h"
#include "config.h"

#include <ArduinoJson.h>

extern PubSubClient client;

void connectAWS();
void messageHandler(char* topic, byte* payload,unsigned int length);


#endif