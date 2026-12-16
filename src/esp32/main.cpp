#include <Arduino.h>

#include "config.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"
#include "led_controller.h"
#include "rfid_servo_manager.h"
#include "i2c_master_manager.h"
#include "dht_manager.h"
#include "rain_manager.h"
#include "lcd_manager.h"
#include "radar_manager.h"
#include "earthquake_manager.h"
#include "gas_manager.h"

namespace
{
    void initBuzzer()
    {
        pinMode(BUZZER_PIN, OUTPUT);
        digitalWrite(BUZZER_PIN, LOW);
    }

    // Shared active buzzer triggers whenever either earthquake OR gas hazard is active
    void updateBuzzer()
    {
        const bool shouldBuzz = isQuakingState() || isGasLeakingState();
        digitalWrite(BUZZER_PIN, shouldBuzz ? HIGH : LOW);
    }
} // namespace

void setup()
{
    Serial.begin(115200);

    initLeds();
    initBuzzer();
    initI2CMaster();
    initRfidServo();
    initDHT();
    initRain();
    initRadar();
    initEarthquake();
    initGas();

    connectWifi();

    // Initialize LCD and configure NTP time sync after WiFi setup
    initLCD();

    setupMQTT();
}

void loop()
{
    wifiLoop();
    mqttLoop();
    rfidServoLoop();
    dhtLoop();
    rainLoop();
    lcdLoop();
    radarLoop();
    earthquakeLoop();
    gasLoop();
    updateBuzzer();
}
