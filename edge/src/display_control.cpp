#include "display_control.h"
#include <esp_log.h>

const char* TAG = "DISPLAY_CONTROL";


// Define the display object
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Define the custom OLED object and JSON document
OLED_custom oled_custom;
JsonDocument doc;

#include <Wire.h>
#include <vector>
#include <array>

void initDisplay() {
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)){
        ESP_LOGE(TAG, "SSD1306 initialization failed");
    } else {
        display.clearDisplay();
        display.setTextSize(1);      // CRITICAL: Set text size
        display.setTextColor(WHITE); // CRITICAL: Set text color
        display.setCursor(0,0);
        display.println("System Starting...");
        display.display();
    }

    init_custom_display_object_properties();

    ESP_LOGI(TAG, "OLED Display Initialized!");
    display.clearDisplay();
}

void display_value_text(String prefix, String value)
{
    display.clearDisplay();
    display.setCursor(0, 0);
    display.print(prefix);
    display.print(":");
    display.println(value);
    display.display();
}

void display_message(String text)
{
    display.clearDisplay();
    display.setTextColor(WHITE);
    display.println(text);
    display.display();
}

void init_custom_display_object_properties()
{
    ESP_LOGD(TAG, "Initializing OLED custom display properties...");
    oled_custom.add_property_item("compartment_id", "test");
    oled_custom.add_property_item("status", "test");
    oled_custom.add_property_item("confidence", "test");
    ESP_LOGD(TAG, "OLED custom display properties initialized.");
}

// Class definitions
void OLED_custom::add_property_item(const String &topic, const String &value)
    {
        propertyDisplay.push_back(std::make_pair(topic, value));
    }

void OLED_custom::update_property(const String &topic, const String &value)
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

void OLED_custom::clear_properties()
{
    propertyDisplay.clear();
}

void OLED_custom::display_properties()
{
    display.clearDisplay();
    Serial.println("Displaying properties:");
    display.setTextSize(1);
    // Display up to 8 lines (64 pixels / 8 pixels per line)
    size_t maxItems = propertyDisplay.size() > 8 ? 8 : propertyDisplay.size();

    ESP_LOGD(TAG, "Max items to display: ");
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
    ESP_LOGD(TAG, "Finished displaying properties.");
    display.display();
}