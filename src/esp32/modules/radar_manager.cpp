#include <Arduino.h>

#include "config.h"
#include "radar_manager.h"
#include "i2c_master_manager.h"
#include "mqtt_manager.h"

namespace
{
    constexpr unsigned long RADAR_POLL_INTERVAL_MS   = 500UL;
    constexpr unsigned long LIGHT_AUTO_OFF_DELAY_MS  = 5000UL;
    constexpr unsigned long ECHO_TIMEOUT_US          = 30000UL; // ~5 m max range
    constexpr float PRESENCE_THRESHOLD_CM            = 10.0f;
    constexpr float SOUND_SPEED_CM_PER_US            = 0.0343f;

    unsigned long lastRadarCheckMs = 0;
    bool bathroomOccupied = false;
    unsigned long unoccupiedStartMs = 0;
} // namespace

void initRadar()
{
    pinMode(RADAR_TRIG_PIN, OUTPUT);
    pinMode(RADAR_ECHO_PIN, INPUT);
    digitalWrite(RADAR_TRIG_PIN, LOW);
    Serial.printf("[Radar] HC-SR04 initialized (TRIG=%u, ECHO=%u)\n",
                  RADAR_TRIG_PIN, RADAR_ECHO_PIN);
}

void radarLoop()
{
    const unsigned long now = millis();
    if (now - lastRadarCheckMs < RADAR_POLL_INTERVAL_MS)
    {
        return;
    }
    lastRadarCheckMs = now;

    // Emit 10 us ultrasonic trigger pulse
    digitalWrite(RADAR_TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(RADAR_TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(RADAR_TRIG_PIN, LOW);

    const unsigned long durationUs = pulseIn(RADAR_ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
    const float distanceCm = (static_cast<float>(durationUs) * 0.5f) * SOUND_SPEED_CM_PER_US;
    const bool personDetected = (durationUs > 0 && distanceCm < PRESENCE_THRESHOLD_CM);

    if (personDetected)
    {
        if (!bathroomOccupied)
        {
            bathroomOccupied = true;
            Serial.printf("[Radar] Presence detected (%.1f cm) -> bathroom light ON\n", distanceCm);
            sendI2CCommand(I2C_CMD_BATHROOM_LED, ACTUATOR_ON);
            publishBathroomLightState(true);
        }
        unoccupiedStartMs = 0;
    }
    else if (bathroomOccupied)
    {
        if (unoccupiedStartMs == 0)
        {
            unoccupiedStartMs = now;
        }
        else if (now - unoccupiedStartMs >= LIGHT_AUTO_OFF_DELAY_MS)
        {
            bathroomOccupied = false;
            unoccupiedStartMs = 0;
            Serial.println("[Radar] No presence for 5s -> bathroom light OFF");
            sendI2CCommand(I2C_CMD_BATHROOM_LED, ACTUATOR_OFF);
            publishBathroomLightState(false);
        }
    }
}
