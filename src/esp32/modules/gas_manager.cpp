#include <Arduino.h>

#include "config.h"
#include "gas_manager.h"
#include "mqtt_manager.h"

namespace
{
    bool gasLeaking = false;
} // namespace

void initGas()
{
    pinMode(GAS_SENSOR_PIN, INPUT);
    Serial.printf("[Gas] MQ sensor initialized (GPIO=%u)\n", GAS_SENSOR_PIN);
}

void gasLoop()
{
    // MQ-2 / MQ-5 digital output triggers LOW when gas concentration exceeds threshold
    const bool gasDetected = (digitalRead(GAS_SENSOR_PIN) == LOW);

    if (gasDetected && !gasLeaking)
    {
        gasLeaking = true;
        Serial.println("[Gas] Gas leak detected -> DANGER");
        publishGasState(true);
    }
    else if (!gasDetected && gasLeaking)
    {
        gasLeaking = false;
        Serial.println("[Gas] Gas level normalized -> SAFE");
        publishGasState(false);
    }
}

bool isGasLeakingState()
{
    return gasLeaking;
}
