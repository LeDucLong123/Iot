#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "rfid_servo_manager.h"
#include "mqtt_manager.h"
#include "i2c_master_manager.h"

namespace
{
    constexpr unsigned long DOOR_AUTO_CLOSE_MS = 3000UL;

    MFRC522 mfrc522(RFID_SDA_PIN, RFID_RST_PIN);
    bool doorOpen = false;
    unsigned long doorOpenTimeMs = 0;

    void formatUid(const MFRC522::Uid &uid, char *outBuf, size_t outSize)
    {
        size_t offset = 0;
        for (byte i = 0; i < uid.size && offset < outSize; i++)
        {
            const int written = snprintf(
                outBuf + offset,
                outSize - offset,
                (i + 1 < uid.size) ? "%02X " : "%02X",
                uid.uidByte[i]);
            if (written < 0)
            {
                break;
            }
            offset += static_cast<size_t>(written);
        }
    }

    bool isAuthorizedUid(const char *uidStr)
    {
        for (int i = 0; i < AUTHORIZED_UIDS_COUNT; i++)
        {
            if (strcmp(uidStr, AUTHORIZED_UIDS[i]) == 0)
            {
                return true;
            }
        }
        return false;
    }
} // namespace

void initRfidServo()
{
    SPI.begin();
    mfrc522.PCD_Init();
    Serial.printf("[RFID] MFRC522 initialized (SS=%u, RST=%u)\n", RFID_SDA_PIN, RFID_RST_PIN);
}

void openDoor()
{
    if (!doorOpen)
    {
        sendI2CCommand(I2C_CMD_DOOR_SERVO, DOOR_ANGLE_OPEN);
        doorOpen = true;
        doorOpenTimeMs = millis();
        Serial.println("[RFID] Door opened");
        publishServoState("OPEN");
    }
}

void closeDoor()
{
    if (doorOpen)
    {
        sendI2CCommand(I2C_CMD_DOOR_SERVO, DOOR_ANGLE_CLOSED);
        doorOpen = false;
        Serial.println("[RFID] Door closed");
        publishServoState("CLOSE");
    }
}

bool isDoorOpen()
{
    return doorOpen;
}

void rfidServoLoop()
{
    if (doorOpen && (millis() - doorOpenTimeMs >= DOOR_AUTO_CLOSE_MS))
    {
        closeDoor();
    }

    if (!mfrc522.PICC_IsNewCardPresent() || !mfrc522.PICC_ReadCardSerial())
    {
        return;
    }

    char uidStr[32] = {0};
    formatUid(mfrc522.uid, uidStr, sizeof(uidStr));
    Serial.printf("[RFID] Card scanned | UID: %s\n", uidStr);

    if (isAuthorizedUid(uidStr))
    {
        Serial.println("[RFID] Access authorized");
        openDoor();
        publishRfidLog(uidStr, "authorized");
    }
    else
    {
        Serial.println("[RFID] Access denied");
        sendI2CCommand(I2C_CMD_RFID_DENIED, ACTUATOR_ON);
        publishRfidLog(uidStr, "unauthorized");
    }

    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
}
