#ifndef BTN_CONTROL_H
#define BTN_CONTROL_H

#include <Arduino.h>

#define RESET_PIN 47
#define HOLD_TIME 3000

extern volatile bool buttonPressed;
extern volatile unsigned long lastInterruptTime;


#endif