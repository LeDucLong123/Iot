#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <string.h>
#include <stdio.h>

#include "config.h"
#include "mqtt_manager.h"
#include "wifi_manager.h"
#include "led_controller.h"
#include "rfid_servo_manager.h"
#include "i2c_master_manager.h"
#include "dht_manager.h"
#include "rain_manager.h"
#include "earthquake_manager.h"
#include "gas_manager.h"

namespace
{
    constexpr char MQTT_CLIENT_ID[]              = "ESP32_SmartHome_Master";
    constexpr unsigned long MQTT_RETRY_PERIOD_MS = 5000UL;
    constexpr size_t MAX_PAYLOAD_LEN             = 64;

    // Command topics (Home Assistant -> ESP32)
    constexpr char TOPIC_LED1_SET[]          = "home/esp32/led1/set";
    constexpr char TOPIC_LIVING_LED_SET[]    = "home/esp32/led_phong_khach/set";
    constexpr char TOPIC_KITCHEN_LED_SET[]   = "home/esp32/led_bep/set";
    constexpr char TOPIC_BEDROOM_LED_SET[]   = "home/esp32/led_phong_ngu/set";
    constexpr char TOPIC_BATHROOM_LED_SET[]  = "home/esp32/led_nha_ve_sinh/set";
    constexpr char TOPIC_DOOR_SET[]          = "home/esp32/servo/set";
    constexpr char TOPIC_FAN_MODE_SET[]      = "home/esp32/fan/mode/set";
    constexpr char TOPIC_FAN_SET[]           = "home/esp32/fan/set";
    constexpr char TOPIC_WINDOW_SET[]        = "home/esp32/window/set";

    // Telemetry & state topics (ESP32 -> Home Assistant)
    constexpr char TOPIC_DOOR_STATE[]        = "home/esp32/servo/state";
    constexpr char TOPIC_RFID_LOG[]          = "home/esp32/rfid/log";
    constexpr char TOPIC_TEMP_STATE[]        = "home/esp32/sensor/temperature";
    constexpr char TOPIC_HUM_STATE[]         = "home/esp32/sensor/humidity";
    constexpr char TOPIC_FAN_STATE[]         = "home/esp32/fan/state";
    constexpr char TOPIC_FAN_MODE_STATE[]    = "home/esp32/fan/mode/state";
    constexpr char TOPIC_RAIN_STATE[]        = "home/esp32/sensor/rain";
    constexpr char TOPIC_WINDOW_STATE[]      = "home/esp32/window/state";
    constexpr char TOPIC_BATHROOM_STATE[]    = "home/esp32/led_nha_ve_sinh/state";
    constexpr char TOPIC_EARTHQUAKE_STATE[]  = "home/esp32/sensor/earthquake";
    constexpr char TOPIC_GAS_STATE[]         = "home/esp32/sensor/gas";

    WiFiClient espClient;
    PubSubClient client(espClient);
    unsigned long lastMqttReconnectAttemptMs = 0;

    void mqttCallback(char *topic, byte *payload, unsigned int length)
    {
        char message[MAX_PAYLOAD_LEN];
        const size_t copyLen = (length < (MAX_PAYLOAD_LEN - 1)) ? length : (MAX_PAYLOAD_LEN - 1);
        memcpy(message, payload, copyLen);
        message[copyLen] = '\0';

        Serial.printf("[MQTT] RX topic=%s payload=%s\n", topic, message);

        if (strcmp(topic, TOPIC_LED1_SET) == 0)
        {
            setLed1(strcmp(message, "ON") == 0);
        }
        else if (strcmp(topic, TOPIC_LIVING_LED_SET) == 0)
        {
            sendI2CCommand(I2C_CMD_LIVING_ROOM_LED,
                           strcmp(message, "ON") == 0 ? ACTUATOR_ON : ACTUATOR_OFF);
        }
        else if (strcmp(topic, TOPIC_KITCHEN_LED_SET) == 0)
        {
            sendI2CCommand(I2C_CMD_KITCHEN_LED,
                           strcmp(message, "ON") == 0 ? ACTUATOR_ON : ACTUATOR_OFF);
        }
        else if (strcmp(topic, TOPIC_BEDROOM_LED_SET) == 0)
        {
            sendI2CCommand(I2C_CMD_BEDROOM_LED,
                           strcmp(message, "ON") == 0 ? ACTUATOR_ON : ACTUATOR_OFF);
        }
        else if (strcmp(topic, TOPIC_BATHROOM_LED_SET) == 0)
        {
            const bool turnOn = (strcmp(message, "ON") == 0);
            sendI2CCommand(I2C_CMD_BATHROOM_LED, turnOn ? ACTUATOR_ON : ACTUATOR_OFF);
            publishBathroomLightState(turnOn);
        }
        else if (strcmp(topic, TOPIC_DOOR_SET) == 0)
        {
            if (strcmp(message, "OPEN") == 0)
            {
                openDoor();
            }
            else if (strcmp(message, "CLOSE") == 0)
            {
                closeDoor();
            }
        }
        else if (strcmp(topic, TOPIC_FAN_MODE_SET) == 0)
        {
            setFanAutoMode(strcmp(message, "auto") == 0);
        }
        else if (strcmp(topic, TOPIC_FAN_SET) == 0)
        {
            // Switching the fan manually overrides automatic thermal control
            setFanAutoMode(false);
            setFanState(strcmp(message, "ON") == 0);
        }
        else if (strcmp(topic, TOPIC_WINDOW_SET) == 0)
        {
            setWindowOpenState(strcmp(message, "OPEN") == 0);
        }
    }

    void syncInitialStates()
    {
        client.publish(TOPIC_DOOR_STATE, isDoorOpen() ? "OPEN" : "CLOSE", true);
        client.publish(TOPIC_FAN_MODE_STATE, isFanAutoMode() ? "auto" : "manual", true);
        client.publish(TOPIC_FAN_STATE, getFanState() ? "ON" : "OFF", true);
        client.publish(TOPIC_WINDOW_STATE, getWindowOpenState() ? "OPEN" : "CLOSE", true);
        client.publish(TOPIC_RAIN_STATE, isRaining() ? "ON" : "OFF", true);
        client.publish(TOPIC_EARTHQUAKE_STATE, isQuakingState() ? "ON" : "OFF", true);
        client.publish(TOPIC_GAS_STATE, isGasLeakingState() ? "ON" : "OFF", true);
    }

    void attemptReconnect()
    {
        Serial.println("[MQTT] Connecting to broker...");
        if (client.connect(MQTT_CLIENT_ID))
        {
            Serial.println("[MQTT] Connected");

            client.subscribe(TOPIC_LED1_SET);
            client.subscribe(TOPIC_LIVING_LED_SET);
            client.subscribe(TOPIC_KITCHEN_LED_SET);
            client.subscribe(TOPIC_BEDROOM_LED_SET);
            client.subscribe(TOPIC_BATHROOM_LED_SET);
            client.subscribe(TOPIC_DOOR_SET);
            client.subscribe(TOPIC_FAN_MODE_SET);
            client.subscribe(TOPIC_FAN_SET);
            client.subscribe(TOPIC_WINDOW_SET);

            syncInitialStates();
            Serial.println("[MQTT] Subscribed command topics & synced initial states");
        }
        else
        {
            Serial.printf("[MQTT] Connect failed (rc=%d), retrying in %lu ms\n",
                          client.state(), MQTT_RETRY_PERIOD_MS);
        }
    }
} // namespace

void setupMQTT()
{
    client.setServer(MQTT_SERVER, MQTT_PORT);
    client.setCallback(mqttCallback);
}

void mqttLoop()
{
    if (!isWifiConnected())
    {
        return;
    }

    if (!client.connected())
    {
        const unsigned long now = millis();
        if (lastMqttReconnectAttemptMs == 0 || (now - lastMqttReconnectAttemptMs >= MQTT_RETRY_PERIOD_MS))
        {
            lastMqttReconnectAttemptMs = now;
            attemptReconnect();
        }
        return;
    }

    client.loop();
}

void publishServoState(const char *state)
{
    if (client.connected())
    {
        client.publish(TOPIC_DOOR_STATE, state, true);
    }
}

void publishRfidLog(const char *uid, const char *status)
{
    if (client.connected())
    {
        char jsonPayload[96];
        snprintf(jsonPayload, sizeof(jsonPayload),
                 "{\"uid\":\"%s\",\"status\":\"%s\"}", uid, status);
        client.publish(TOPIC_RFID_LOG, jsonPayload);
    }
}

void publishTemperature(float temp)
{
    if (client.connected())
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f", temp);
        client.publish(TOPIC_TEMP_STATE, buf, true);
    }
}

void publishHumidity(float hum)
{
    if (client.connected())
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "%.1f", hum);
        client.publish(TOPIC_HUM_STATE, buf, true);
    }
}

void publishFanState(const char *state)
{
    if (client.connected())
    {
        client.publish(TOPIC_FAN_STATE, state, true);
    }
}

void publishFanModeState(const char *mode)
{
    if (client.connected())
    {
        client.publish(TOPIC_FAN_MODE_STATE, mode, true);
    }
}

void publishRainState(bool raining)
{
    if (client.connected())
    {
        client.publish(TOPIC_RAIN_STATE, raining ? "ON" : "OFF", true);
    }
}

void publishWindowState(const char *state)
{
    if (client.connected())
    {
        client.publish(TOPIC_WINDOW_STATE, state, true);
    }
}

void publishBathroomLightState(bool state)
{
    if (client.connected())
    {
        client.publish(TOPIC_BATHROOM_STATE, state ? "ON" : "OFF", true);
    }
}

void publishEarthquakeState(bool isQuake)
{
    if (client.connected())
    {
        client.publish(TOPIC_EARTHQUAKE_STATE, isQuake ? "ON" : "OFF", true);
    }
}

void publishGasState(bool isLeaking)
{
    if (client.connected())
    {
        client.publish(TOPIC_GAS_STATE, isLeaking ? "ON" : "OFF", true);
    }
}
