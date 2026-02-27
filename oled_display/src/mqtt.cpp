#include "mqtt.h"
#include "oled.h"

// Define the WiFi and MQTT client objects
WiFiClient espClient;
PubSubClient client(espClient);

void reconnect()
{
  // Loop until we're reconnected to MQTT
  while (!client.connected())
  {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect (Client ID, Username, Password)
    // Since allow_anonymous is false in your config, add creds here if needed
    if (client.connect("ESP32_Client"))
    {
      Serial.println("connected");
      client.subscribe(TOPIC);
    }
    else
    {
      delay(5000);
    }
  }
}

void callback(char *topic, byte *payload, unsigned int length)
{
  String temp = "";

  oled_custom.clear_properties();

  // Convert payload bytes to a readable string
  for (int i = 0; i < length; i++)
  {
    temp += (char)payload[i];
  }

  DeserializationError error = deserializeJson(doc, temp);

  if (error)
  {
    Serial.print("DeserializeJson() failed: ");
    Serial.println(error.c_str());
    return;
  }

  oled_custom.update_property("compartment_id", doc["compartment_id"].as<String>());
  oled_custom.update_property("status", doc["status"].as<String>());
  oled_custom.update_property("confidence", doc["confidence"].as<String>());

  oled_custom.display_properties();
}
