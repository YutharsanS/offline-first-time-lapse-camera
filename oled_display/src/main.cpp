#include "config.h"
#include "data.cpp"
#include "oled.h"
#include <Arduino.h>

#include <PubSubClient.h>
#include <WiFi.h>
#include <Wire.h>
#include <WiFiClientSecure.h>

// WiFi
const char *ssid = WIFI;
const char *password = PASSWORD;

// AWS Endpoint
const char *aws_endpoint = IOT_ENDPOINT;

// AWS Certificates
const char *AWS_CA = AWS_CERT_CA;
const char *AWS_CRT = AWS_CERT_CRT;
const char *AWS_PRIVATE = AWS_CERT_PRIVATE;

// MQTT Topic
const char *device_name =
    "trough_alpha_01"; // Define the device name through S3 services
char mqtt_topic[64];

WiFiClientSecure net;
PubSubClient client(net);

void messageHandler(char *topic, byte *payload, unsigned int length) {
  if (!topic || !payload) {
    Serial.println("Error: Null topic or payload received.");
    return;
  }

  String temp = "";

  // Convert payload bytes to a readable string
  for (int i = 0; i < length; i++) {
    temp += (char)payload[i];
  }

  Serial.print("Received payload: ");
  Serial.println(temp);

  DeserializationError error = deserializeJson(doc, temp);

  if (error) {
    Serial.print("DeserializeJson() failed: ");
    Serial.println(error.c_str());
    return;
  }

  oled_custom.update_property("compartment_id",
                              doc["compartment_id"].as<String>());
  oled_custom.update_property("status", doc["status"].as<String>());
  oled_custom.update_property("confidence", doc["confidence"].as<String>());

  oled_custom.display_properties();
}

void connectAWS() {
  Serial.println("Setting up AWS certificates...");
  if (!AWS_CA || !AWS_CRT || !AWS_PRIVATE) {
    Serial.println("Error: AWS certificates are not set.");
    return;
  }

  net.setCACert(AWS_CA);
  net.setCertificate(AWS_CRT);
  net.setPrivateKey(AWS_PRIVATE);

  // Construct the MQTT topic using the device name
  snprintf(mqtt_topic, sizeof(mqtt_topic), "tea_factory/troughs/%s/display",
           device_name);

  client.setServer(aws_endpoint, 8883);
  client.setCallback(messageHandler);

  while (!client.connected()) {
    Serial.println("Connecting to AWS...");
    if (client.connect("ESP32Client")) {
      Serial.println("Connected!");
      if (client.subscribe(mqtt_topic)) {
        Serial.println("Subscribed successfully");
        Serial.println(mqtt_topic);
      } else {
        Serial.println("Subscribe failed");
      }

    } else {
      Serial.print("Failed, rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }

  Serial.println("WiFi Connected!");

  Wire.begin(OLED_SDA,OLED_SCL);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)){
    Serial.println(F("SSD1306 initialization failed"));
    while (true);
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
  {
    for (;;)
      ;
  }
  Serial.println("OLED Display Initialized!");

  display.clearDisplay();

  innit_custom_display_object_properties();

  configTime(0, 0, "pool.ntp.org", "time.nist.gov");

  while (time(nullptr) < 100000) {
    delay(100);
  }
  Serial.println("Time synchronized!");

  connectAWS();
}

void loop() {
  if (!client.connected()) {
    connectAWS();
  }

  client.loop();
}