#ifndef IOTCORE_H
#define IOTCORE_H


#include <WiFiClientSecure.h>
#define MQTT_KEEPALIVE 60
#include <PubSubClient.h>

#include "display_control.h"
#include "config.h"

#include <ArduinoJson.h>

extern PubSubClient client;

void connectAWS();
void messageHandler(char* topic, byte* payload,unsigned int length);

extern std::string mqtt_topic;


#endif