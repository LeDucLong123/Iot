#pragma once

#include <stdint.h>
#include "i2c_protocol.h"

// ============================================================================
// ESP32 GPIO Pin Map
// ============================================================================

// On-board / status LED
static constexpr uint8_t LED1_PIN = 2;

// I2C Bus (shared between Arduino Uno Slave 0x08 and LCD1602 0x27)
static constexpr uint8_t I2C_SDA_PIN  = 21;
static constexpr uint8_t I2C_SCL_PIN  = 22;
static constexpr uint8_t LCD_I2C_ADDR = 0x27;

// RFID MFRC522 (SPI: SCK=18, MISO=19, MOSI=23)
static constexpr uint8_t RFID_SDA_PIN = 5;
static constexpr uint8_t RFID_RST_PIN = 14;

// Environment & Automation Sensors / Actuators
static constexpr uint8_t DHT_PIN              = 15;
static constexpr uint8_t FAN_PIN              = 12;
static constexpr uint8_t RAIN_SENSOR_PIN      = 27;
static constexpr uint8_t RADAR_TRIG_PIN       = 25;
static constexpr uint8_t RADAR_ECHO_PIN       = 26;
static constexpr uint8_t VIBRATION_SENSOR_PIN = 32;
static constexpr uint8_t GAS_SENSOR_PIN       = 4;
static constexpr uint8_t BUZZER_PIN           = 33;

#define DHT_TYPE DHT11

// ============================================================================
// Network & Access Control Configuration (defined in config.cpp)
// ============================================================================

extern const char *WIFI_SSID;
extern const char *WIFI_PASSWORD;

extern const char *MQTT_SERVER;
extern const int MQTT_PORT;

extern const char *AUTHORIZED_UIDS[];
extern const int AUTHORIZED_UIDS_COUNT;
