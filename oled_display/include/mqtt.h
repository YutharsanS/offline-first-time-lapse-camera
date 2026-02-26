#ifndef MQTT_H
#define MQTT_H

#include <PubSubClient.h>
#include <WiFiManager.h>

extern WiFiClient espClient;
extern PubSubClient client;

const char MQTT_BROKER[] = "10.222.224.105";
const char TOPIC[] = "tea/data";
constexpr int MQTT_PORT = 1883;

void callback(char *topic, byte *payload, unsigned int length);
void reconnect();

#endif