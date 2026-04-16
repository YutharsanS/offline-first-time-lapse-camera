#include "iotcore.h"
#include "data.cpp"


char mqtt_topic[64];
const char* device_name = "trough_alpha_01"; // Define the device name through S3 services

// AWS Endpoint
const char *aws_endpoint = IOT_ENDPOINT;

// AWS Certificates
const char *AWS_CA = AWS_CERT_CA;
const char *AWS_CRT = AWS_CERT_CRT;

const char *AWS_PRIVATE = AWS_CERT_PRIVATE;

WiFiClientSecure net;
PubSubClient client(net);


void connectAWS()
{
    Serial.println("Setting up AWS certificates...");
    if (!AWS_CA || !AWS_CRT || !AWS_PRIVATE)
    {
        Serial.println("Error: AWS certificates are not set.");
        return;
    }

    net.setCACert(AWS_CA);
    net.setCertificate(AWS_CRT);
    net.setPrivateKey(AWS_PRIVATE);

    // Construct the MQTT topic using the device name
    snprintf(mqtt_topic, sizeof(mqtt_topic), "tea_factory/troughs/%s/display", Device::currentTroughName.c_str());
    client.setServer(aws_endpoint, 8883);
    client.setCallback(messageHandler);
    while (!client.connected())
    {
        Serial.println("Connecting to AWS...");
        if (client.connect("ESP32Client"))
        {
            Serial.println("Connected!");
            if (client.subscribe(mqtt_topic)){
                Serial.println("Subscribed successfully");
                Serial.println(mqtt_topic);
            }
            else
            {
                Serial.println("Subscribe failed");
            }
        }
        else
        {
            Serial.print("Failed, rc=");
            Serial.println(client.state());
            delay(2000);
        }
    }
}

void messageHandler(char *topic, byte *payload, unsigned int length){
    if (!topic || !payload){
        Serial.println("Error: Null topic or payload received.");
        return;
    }

    String temp = "";

    // Convert payload bytes to a readable string
    for (int i = 0; i < length; i++){
        temp += (char)payload[i];
    }

    Serial.print("Received payload: ");
    Serial.println(temp);

    DeserializationError error = deserializeJson(doc, temp);

    if (error){
        Serial.print("DeserializeJson() failed: ");
        Serial.println(error.c_str());
        return;
    }

    oled_custom.update_property("compartment_id", doc["compartment_id"].as<String>());
    oled_custom.update_property("status", doc["status"].as<String>());
    oled_custom.update_property("confidence", doc["confidence"].as<String>());
    oled_custom.display_properties();
}