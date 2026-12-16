#include <Arduino.h>

#include "config.h"
#include "rain_manager.h"
#include "mqtt_manager.h"
#include "i2c_master_manager.h"

namespace
{
    constexpr unsigned long RAIN_POLL_INTERVAL_MS   = 500UL;
    constexpr unsigned long DRY_AUTO_RELEASE_DELAY  = 5000UL;

    bool raining = false;
    bool shieldActive = false;
    unsigned long lastRainCheckMs = 0;

    bool waitingToReleaseShield = false;
    unsigned long dryStartTimeMs = 0;
} // namespace

void initRain()
{
    pinMode(RAIN_SENSOR_PIN, INPUT);
    // LM393 DO outputs LOW when moisture is detected
    raining = (digitalRead(RAIN_SENSOR_PIN) == LOW);
    Serial.printf("[Rain] Sensor initialized (GPIO=%u, initial=%s)\n",
                  RAIN_SENSOR_PIN, raining ? "RAINING" : "DRY");
}

bool isRaining()
{
    return raining;
}

bool getWindowOpenState()
{
    return shieldActive;
}

void setWindowOpenState(bool active)
{
    // Safety interlock: block deactivating the rain shield while rain is still detected
    if (!active && raining)
    {
        Serial.println("[Rain] Safety lock: cannot deactivate rain shield while raining");
        publishWindowState("OPEN");
        return;
    }

    if (shieldActive != active)
    {
        shieldActive = active;
        const uint8_t targetAngle =
            active ? WINDOW_ANGLE_SHIELD_ACTIVE : WINDOW_ANGLE_SHIELD_INACTIVE;

        Serial.printf("[Rain] Shield state -> %s (servo=%u deg)\n",
                      active ? "ACTIVE" : "INACTIVE", targetAngle);

        sendI2CCommand(I2C_CMD_WINDOW_SERVO, targetAngle);
        publishWindowState(active ? "OPEN" : "CLOSE");
    }
}

void rainLoop()
{
    const unsigned long now = millis();
    if (now - lastRainCheckMs < RAIN_POLL_INTERVAL_MS)
    {
        return;
    }
    lastRainCheckMs = now;

    const bool isNowRaining = (digitalRead(RAIN_SENSOR_PIN) == LOW);

    if (isNowRaining != raining)
    {
        raining = isNowRaining;
        Serial.printf("[Rain] State changed -> %s\n", raining ? "RAINING" : "DRY");
        publishRainState(raining);

        if (raining)
        {
            waitingToReleaseShield = false;
            if (!shieldActive)
            {
                Serial.println("[Rain] Rain detected -> activating rain shield");
                setWindowOpenState(true);
            }
        }
        else
        {
            waitingToReleaseShield = true;
            dryStartTimeMs = now;
            Serial.println("[Rain] Rain stopped -> waiting 5s before releasing shield");
        }
    }

    if (!raining && waitingToReleaseShield && (now - dryStartTimeMs >= DRY_AUTO_RELEASE_DELAY))
    {
        waitingToReleaseShield = false;
        if (shieldActive)
        {
            Serial.println("[Rain] Dry delay elapsed -> releasing shield");
            setWindowOpenState(false);
        }
    }
}
