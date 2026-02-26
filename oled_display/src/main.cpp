#include "oled.h"
#include "mqtt.h"

WiFiManager wm;

void setup()
{
  Serial.begin(115200);
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
  {
    for (;;)
      ;
  }

  display_message("Connecting WiFi...");

  wm.autoConnect("ESP32", "password");

  display_message("WiFi Connected!");

  // Setup MQTT
  client.setServer(MQTT_BROKER, MQTT_PORT);
  client.setCallback(callback);
}

void loop()
{
  if (!client.connected())
  {
    reconnect();
  }
  client.loop();
}