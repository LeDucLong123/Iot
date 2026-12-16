#include <Arduino.h>
#include <DHT.h>

#include "config.h"
#include "dht_manager.h"
#include "mqtt_manager.h"

namespace
{
    constexpr unsigned long DHT_POLL_INTERVAL_MS = 5000UL;
    constexpr float TEMP_AUTO_THRESHOLD_C        = 30.0f;

    DHT dht(DHT_PIN, DHT_TYPE);

    bool fanAutoMode = false;
    bool fanState = false;
    float temperature = 0.0f;
    float humidity = 0.0f;
    unsigned long lastDhtReadMs = 0;
} // namespace

void initDHT()
{
    pinMode(FAN_PIN, OUTPUT);
    digitalWrite(FAN_PIN, LOW);
    dht.begin();
    Serial.printf("[DHT] Initialized (DHT=%u, FAN=%u)\n", DHT_PIN, FAN_PIN);
}

float getTemperature()
{
    return temperature;
}

float getHumidity()
{
    return humidity;
}

bool isFanAutoMode()
{
    return fanAutoMode;
}

void setFanAutoMode(bool autoMode)
{
    if (fanAutoMode != autoMode)
    {
        fanAutoMode = autoMode;
        Serial.printf("[Fan] Mode changed -> %s\n", autoMode ? "AUTO" : "MANUAL");
        publishFanModeState(autoMode ? "auto" : "manual");
    }
}

bool getFanState()
{
    return fanState;
}

void setFanState(bool state)
{
    if (fanState != state)
    {
        fanState = state;
        digitalWrite(FAN_PIN, state ? HIGH : LOW);
        Serial.printf("[Fan] State changed -> %s\n", state ? "ON" : "OFF");
        publishFanState(state ? "ON" : "OFF");
    }
}

void dhtLoop()
{
    const unsigned long now = millis();
    if (now - lastDhtReadMs < DHT_POLL_INTERVAL_MS)
    {
        return;
    }
    lastDhtReadMs = now;

    const float t = dht.readTemperature();
    const float h = dht.readHumidity();

    if (isnan(t) || isnan(h))
    {
        Serial.println("[DHT] Failed to read from sensor");
        return;
    }

    temperature = t;
    humidity = h;

    Serial.printf("[DHT] Temp=%.1f C | Humidity=%.1f %%\n", t, h);
    publishTemperature(t);
    publishHumidity(h);

    if (fanAutoMode)
    {
        if (t > TEMP_AUTO_THRESHOLD_C && !fanState)
        {
            Serial.println("[Fan] Auto mode: temperature exceeded threshold -> ON");
            setFanState(true);
        }
        else if (t <= TEMP_AUTO_THRESHOLD_C && fanState)
        {
            Serial.println("[Fan] Auto mode: temperature normalized -> OFF");
            setFanState(false);
        }
    }
}
