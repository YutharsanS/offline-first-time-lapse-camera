#ifndef DISPLAY_CONTROL_H
#define DISPLAY_CONTROL_H

/**
 * @file display_control.h
 * @author Himala Gunathilaka
 * @brief Adafruit Display related operations
 * @version 1.0
 * @date 2026-04-03
 * 
 */


#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr uint8_t SCREEN_ADDRESS = 0x3C;

extern Adafruit_SSD1306 display;
extern JsonDocument doc;

/**
 * @brief Render a label-value pair on the OLED.
 * @param prefix Label text shown before the colon.
 * @param value Value text shown after the colon.
 */
void display_value_text(String prefix, String value);

/**
 * @brief Render a plain message on the OLED.
 * @param text Message text to display.
 */
void display_message(String text);

/**
 * @brief Populate default properties for the custom OLED view.
 */
void init_custom_display_object_properties();

class OLED_custom
{
public:
    /**
     * @brief Add a topic-value property to the display list.
     * @param topic Property name.
     * @param value Property value.
     */
    void add_property_item(const String &topic, const String &value);

    /**
     * @brief Update an existing property or add it if it does not exist.
     * @param topic Property name.
     * @param value New property value.
     */
    void update_property(const String &topic, const String &value);

    /**
     * @brief Remove all properties from the display list.
     */
    void clear_properties();

    /**
     * @brief Render the current property list on the OLED.
     */
    void display_properties();


private:
    std::vector<std::pair<String, String>> propertyDisplay;
};

extern OLED_custom oled_custom;

/**
 * @brief Initialize the OLED display and show the startup banner.
 */
 void initDisplay();

#endif