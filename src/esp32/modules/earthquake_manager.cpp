#include <Arduino.h>

#include "config.h"
#include "earthquake_manager.h"
#include "mqtt_manager.h"

namespace
{
    constexpr unsigned long ALERT_HOLD_DURATION_MS = 5000UL;

    bool quaking = false;
    unsigned long lastVibrationMs = 0;
} // namespace

void initEarthquake()
{
    pinMode(VIBRATION_SENSOR_PIN, INPUT);
    Serial.printf("[Earthquake] Vibration sensor initialized (GPIO=%u)\n", VIBRATION_SENSOR_PIN);
}

void earthquakeLoop()
{
    // SW-420 vibration module outputs HIGH when vibration exceeds threshold
    if (digitalRead(VIBRATION_SENSOR_PIN) == HIGH)
    {
        if (!quaking)
        {
            quaking = true;
            Serial.println("[Earthquake] Vibration detected -> alert ON");
            publishEarthquakeState(true);
        }
        lastVibrationMs = millis();
    }
    else if (quaking && (millis() - lastVibrationMs >= ALERT_HOLD_DURATION_MS))
    {
        quaking = false;
        Serial.println("[Earthquake] Vibration cleared -> alert OFF");
        publishEarthquakeState(false);
    }
}

bool isQuakingState()
{
    return quaking;
}
