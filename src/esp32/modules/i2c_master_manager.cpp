#include <Arduino.h>
#include <Wire.h>

#include "config.h"
#include "i2c_master_manager.h"

void initI2CMaster()
{
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.setClock(I2C_CLOCK_HZ);
    Serial.printf("[I2C] Master initialized (SDA=%u, SCL=%u, clock=%lu Hz)\n",
                  I2C_SDA_PIN, I2C_SCL_PIN, static_cast<unsigned long>(I2C_CLOCK_HZ));
}

bool sendI2CCommand(uint8_t cmd, uint8_t data)
{
    Wire.beginTransmission(I2C_SLAVE_ADDR);
    Wire.write(cmd);
    Wire.write(data);
    const uint8_t status = Wire.endTransmission();

    if (status == 0)
    {
        Serial.printf("[I2C] TX addr=0x%02X cmd=0x%02X data=%u OK\n", I2C_SLAVE_ADDR, cmd, data);
        return true;
    }

    Serial.printf("[I2C] TX addr=0x%02X cmd=0x%02X failed (Wire error=%u)\n",
                  I2C_SLAVE_ADDR, cmd, status);
    return false;
}
