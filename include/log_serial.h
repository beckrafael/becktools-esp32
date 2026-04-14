#ifndef LOG_SERIAL_H
#define LOG_SERIAL_H

#include <Arduino.h>
#include <WebSerial.h>

#define logf(fmt, ...) do { Serial.printf(fmt, ##__VA_ARGS__); WebSerial.printf(fmt, ##__VA_ARGS__); } while(0)

#endif // LOG_SERIAL_H
