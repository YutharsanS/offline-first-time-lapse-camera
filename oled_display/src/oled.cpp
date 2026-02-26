#include "oled.h"

// Define the display object
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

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