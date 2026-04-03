#ifndef OLED_H
#define OLED_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <vector>
#include <array>
#include <ArduinoJson.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SCREEN_ADDRESS 0x3C

extern Adafruit_SSD1306 display;
extern JsonDocument doc;

void display_value_text(String prefix, String value);
void display_message(String text);
void innit_custom_display_object_properties();

class OLED_custom
{
public:
    void add_property_item(const String &topic, const String &value)
    {
        propertyDisplay.push_back(std::make_pair(topic, value));
    }

    void update_property(const String &topic, const String &value)
    {
        for (size_t i = 0; i < propertyDisplay.size(); i++)
        {
            if (propertyDisplay[i].first == topic)
            {
                propertyDisplay[i].second = value;
                return;
            }
        }
        // If not found, add it
        add_property_item(topic, value);
    }

    void clear_properties()
    {
        propertyDisplay.clear();
    }

    void display_properties()
    {
        display.clearDisplay();
        Serial.println("Displaying properties:");
        display.setTextSize(1);
        // Display up to 8 lines (64 pixels / 8 pixels per line)
        size_t maxItems = propertyDisplay.size() > 8 ? 8 : propertyDisplay.size();

        Serial.print("Max items to display: ");
        for (size_t i = 0; i < maxItems; i++)
        {
            display.setCursor(0, i * 8);
            display.setTextColor(WHITE);
            display.print(propertyDisplay[i].first);
            display.print(":");
            display.setTextColor(BLACK, WHITE);
            display.println(propertyDisplay[i].second);
            display.println();
        }
        Serial.println("Finished displaying properties.");
        display.display();
    }

private:
    std::vector<std::pair<String, String>> propertyDisplay;
};

extern OLED_custom oled_custom;

#endif