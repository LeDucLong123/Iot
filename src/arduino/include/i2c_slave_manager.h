#pragma once

#include <stdint.h>

// Arduino Uno actuator pin assignments
static constexpr uint8_t PIN_LED_NHA_VE_SINH = 4;
static constexpr uint8_t PIN_LED_PHONG_NGU   = 5;
static constexpr uint8_t PIN_LED_BEP         = 6;
static constexpr uint8_t PIN_LED_PHONG_KHACH = 7;
static constexpr uint8_t PIN_LED_RFID_GREEN  = 8;
static constexpr uint8_t PIN_LED_RFID_RED    = 9;
static constexpr uint8_t PIN_RFID_BUZZER     = 10;
static constexpr uint8_t PIN_SERVO_WINDOW    = 11;
static constexpr uint8_t PIN_SERVO_DOOR      = 12;

void initI2CSlave();
void i2cSlaveLoop();
