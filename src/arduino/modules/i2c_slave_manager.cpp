#include <Arduino.h>
#include <Wire.h>
#include <Servo.h>

#include "i2c_protocol.h"
#include "i2c_slave_manager.h"

namespace
{
    constexpr uint8_t I2C_QUEUE_CAPACITY            = 16; // Power of 2 for fast ring wrapping
    constexpr unsigned long LED_RED_DURATION_MS     = 3000UL;
    constexpr unsigned long RFID_BUZZER_DURATION_MS = 1000UL;

    struct I2CPacket
    {
        uint8_t cmd;
        uint8_t data;
    };

    // Interrupt-safe single-producer (ISR) / single-consumer (loop) FIFO ring buffer
    volatile I2CPacket rxQueue[I2C_QUEUE_CAPACITY];
    volatile uint8_t rxHead = 0;
    volatile uint8_t rxTail = 0;

    Servo doorServo;
    Servo windowServo;

    bool ledRedActive = false;
    unsigned long ledRedStartMs = 0;

    bool buzzerActive = false;
    unsigned long buzzerStartMs = 0;

    void receiveEvent(int howMany)
    {
        if (howMany >= 2)
        {
            const uint8_t cmd  = static_cast<uint8_t>(Wire.read());
            const uint8_t data = static_cast<uint8_t>(Wire.read());

            const uint8_t nextHead = static_cast<uint8_t>((rxHead + 1U) & (I2C_QUEUE_CAPACITY - 1U));
            if (nextHead != rxTail)
            {
                rxQueue[rxHead].cmd  = cmd;
                rxQueue[rxHead].data = data;
                rxHead = nextHead;
            }
        }

        // Flush any remaining unread bytes on the bus
        while (Wire.available() > 0)
        {
            Wire.read();
        }
    }

    bool dequeueCommand(I2CPacket &outPacket)
    {
        bool hasPacket = false;

        noInterrupts();
        if (rxTail != rxHead)
        {
            outPacket.cmd  = rxQueue[rxTail].cmd;
            outPacket.data = rxQueue[rxTail].data;
            rxTail = static_cast<uint8_t>((rxTail + 1U) & (I2C_QUEUE_CAPACITY - 1U));
            hasPacket = true;
        }
        interrupts();

        return hasPacket;
    }

    void handleCommand(uint8_t cmd, uint8_t data)
    {
        Serial.print(F("[I2C] RX cmd=0x"));
        Serial.print(cmd, HEX);
        Serial.print(F(" data="));
        Serial.println(data);

        switch (cmd)
        {
        case I2C_CMD_DOOR_SERVO:
            if (data == DOOR_ANGLE_OPEN)
            {
                doorServo.write(DOOR_ANGLE_OPEN);
                digitalWrite(PIN_LED_RFID_GREEN, HIGH);
                Serial.println(F("[Door] Open (90 deg), Green LED ON"));
            }
            else if (data == DOOR_ANGLE_CLOSED)
            {
                doorServo.write(DOOR_ANGLE_CLOSED);
                digitalWrite(PIN_LED_RFID_GREEN, LOW);
                Serial.println(F("[Door] Closed (0 deg), Green LED OFF"));
            }
            break;

        case I2C_CMD_RFID_DENIED:
            if (data == ACTUATOR_ON)
            {
                const unsigned long now = millis();
                digitalWrite(PIN_LED_RFID_RED, HIGH);
                ledRedActive = true;
                ledRedStartMs = now;

                digitalWrite(PIN_RFID_BUZZER, HIGH);
                buzzerActive = true;
                buzzerStartMs = now;

                Serial.println(F("[RFID] Unauthorized -> Red LED & Buzzer ON"));
            }
            break;

        case I2C_CMD_LIVING_ROOM_LED:
            digitalWrite(PIN_LED_PHONG_KHACH, data == ACTUATOR_ON ? HIGH : LOW);
            Serial.println(data == ACTUATOR_ON ? F("[LED] Living Room ON") : F("[LED] Living Room OFF"));
            break;

        case I2C_CMD_KITCHEN_LED:
            digitalWrite(PIN_LED_BEP, data == ACTUATOR_ON ? HIGH : LOW);
            Serial.println(data == ACTUATOR_ON ? F("[LED] Kitchen ON") : F("[LED] Kitchen OFF"));
            break;

        case I2C_CMD_BEDROOM_LED:
            digitalWrite(PIN_LED_PHONG_NGU, data == ACTUATOR_ON ? HIGH : LOW);
            Serial.println(data == ACTUATOR_ON ? F("[LED] Bedroom ON") : F("[LED] Bedroom OFF"));
            break;

        case I2C_CMD_BATHROOM_LED:
            digitalWrite(PIN_LED_NHA_VE_SINH, data == ACTUATOR_ON ? HIGH : LOW);
            Serial.println(data == ACTUATOR_ON ? F("[LED] Bathroom ON") : F("[LED] Bathroom OFF"));
            break;

        case I2C_CMD_WINDOW_SERVO:
        {
            const uint8_t angle = (data <= 180U) ? data : 180U;
            windowServo.write(angle);
            Serial.print(F("[Window] Servo -> "));
            Serial.print(angle);
            Serial.println(F(" deg"));
            break;
        }

        default:
            Serial.print(F("[I2C] Unknown cmd=0x"));
            Serial.println(cmd, HEX);
            break;
        }
    }
} // namespace

void initI2CSlave()
{
    const uint8_t outputPins[] = {
        PIN_LED_NHA_VE_SINH,
        PIN_LED_PHONG_NGU,
        PIN_LED_BEP,
        PIN_LED_PHONG_KHACH,
        PIN_LED_RFID_GREEN,
        PIN_LED_RFID_RED,
        PIN_RFID_BUZZER,
    };

    for (uint8_t pin : outputPins)
    {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }

    doorServo.attach(PIN_SERVO_DOOR);
    doorServo.write(DOOR_ANGLE_CLOSED);

    windowServo.attach(PIN_SERVO_WINDOW);
    windowServo.write(WINDOW_ANGLE_SHIELD_ACTIVE);

    Wire.begin(I2C_SLAVE_ADDR);

    // Disable AVR internal 5V pull-ups on A4/A5 so external 3.3V pull-ups match ESP32 safely
#if defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
    pinMode(SDA, INPUT);
    pinMode(SCL, INPUT);
#endif

    Wire.onReceive(receiveEvent);

    Serial.begin(9600);
    Serial.print(F("[I2C] Arduino Uno Slave ready at address 0x0"));
    Serial.println(I2C_SLAVE_ADDR, HEX);
}

void i2cSlaveLoop()
{
    I2CPacket packet;
    while (dequeueCommand(packet))
    {
        handleCommand(packet.cmd, packet.data);
    }

    const unsigned long now = millis();

    if (ledRedActive && (now - ledRedStartMs >= LED_RED_DURATION_MS))
    {
        digitalWrite(PIN_LED_RFID_RED, LOW);
        ledRedActive = false;
        Serial.println(F("[RFID] Red LED auto OFF"));
    }

    if (buzzerActive && (now - buzzerStartMs >= RFID_BUZZER_DURATION_MS))
    {
        digitalWrite(PIN_RFID_BUZZER, LOW);
        buzzerActive = false;
        Serial.println(F("[RFID] Error Buzzer auto OFF"));
    }
}
