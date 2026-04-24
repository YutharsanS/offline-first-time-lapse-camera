#include "btn_control.h"

volatile bool buttonPressed = false;
volatile unsigned long lastInterruptTime = 0;

void IRAM_ATTR handleButtonPress(){
    unsigned long now = millis();
    if(now-lastInterruptTime > 200){
        buttonPressed = true;
    }
    lastInterruptTime = true;
}

void init_reset_btn(){
    pinMode(RESET_PIN, INPUT_PULLDOWN);
    attachInterrupt(digitalPinToInterrupt(RESET_PIN), handleButtonPress, FALLING);
}