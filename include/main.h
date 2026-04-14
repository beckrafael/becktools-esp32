#ifndef MAIN_H
#define MAIN_H

#include <Arduino.h>

#define LED_PIN 2
#define STEP_PIN 26
#define DIR_PIN 25
#define EN_PIN 27

bool isStaConnected();
bool isApEnabled();

#endif // MAIN_H
