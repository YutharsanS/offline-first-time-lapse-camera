#include "oled.h"

// Define the display object
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Define the custom OLED object and JSON document
OLED_custom oled_custom;
JsonDocument doc;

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

void innit_custom_display_object_properties()
{
    Serial.println("Initializing OLED custom display properties...");
    oled_custom.add_property_item("compartment_id", "test");
    oled_custom.add_property_item("status", "test");
    oled_custom.add_property_item("confidence", "test");
    Serial.println("OLED custom display properties initialized.");
}