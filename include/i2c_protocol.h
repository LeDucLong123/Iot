#pragma once

#include <stdint.h>

// Shared I2C bus configuration between ESP32 (Master) and Arduino Uno (Slave)
static constexpr uint8_t I2C_SLAVE_ADDR = 0x08;
// Standard Mode 100 kHz; lower to 50000UL if using long breadboard jumper wires
static constexpr uint32_t I2C_CLOCK_HZ = 100000UL;

// 2-byte I2C packet format: [I2CCommand, data]
enum I2CCommand : uint8_t
{
    I2C_CMD_DOOR_SERVO      = 0x01, // data: 0 (closed) or 90 (open)
    I2C_CMD_RFID_DENIED     = 0x02, // data: 1 (trigger red LED + error buzzer)
    I2C_CMD_LIVING_ROOM_LED = 0x03, // data: 0 (OFF) or 1 (ON)
    I2C_CMD_WINDOW_SERVO    = 0x05, // data: servo angle in degrees (0..180)
    I2C_CMD_KITCHEN_LED     = 0x06, // data: 0 (OFF) or 1 (ON)
    I2C_CMD_BEDROOM_LED     = 0x07, // data: 0 (OFF) or 1 (ON)
    I2C_CMD_BATHROOM_LED    = 0x08, // data: 0 (OFF) or 1 (ON)
};

// Standardized actuator payload values
static constexpr uint8_t ACTUATOR_OFF = 0;
static constexpr uint8_t ACTUATOR_ON  = 1;

static constexpr uint8_t DOOR_ANGLE_CLOSED = 0;
static constexpr uint8_t DOOR_ANGLE_OPEN   = 90;

static constexpr uint8_t WINDOW_ANGLE_SHIELD_ACTIVE   = 0;
static constexpr uint8_t WINDOW_ANGLE_SHIELD_INACTIVE = 90;
