#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>
#include <stdio.h>

#include "config.h"
#include "lcd_manager.h"
#include "dht_manager.h"

namespace
{
    constexpr uint8_t LCD_COLS                  = 16;
    constexpr uint8_t LCD_ROWS                  = 2;
    constexpr unsigned long LCD_REFRESH_MS      = 1000UL;
    constexpr char NTP_SERVER[]                 = "pool.ntp.org";
    constexpr long GMT_OFFSET_SEC               = 7L * 3600L; // UTC+7 (Vietnam)
    constexpr int DAYLIGHT_OFFSET_SEC           = 0;

    LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);
    unsigned long lastLcdUpdateMs = 0;

    void printPaddedLine(uint8_t row, const char *text)
    {
        lcd.setCursor(0, row);
        size_t i = 0;
        for (; i < LCD_COLS && text[i] != '\0'; i++)
        {
            lcd.print(text[i]);
        }
        for (; i < LCD_COLS; i++)
        {
            lcd.print(' ');
        }
    }
} // namespace

void initLCD()
{
    lcd.init();
    lcd.backlight();
    printPaddedLine(0, "System Booting..");

    configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);
    Serial.printf("[LCD] Initialized (I2C addr=0x%02X) & NTP configured\n", LCD_I2C_ADDR);

    delay(500);
    lcd.clear();
}

void lcdLoop()
{
    const unsigned long now = millis();
    if (now - lastLcdUpdateMs < LCD_REFRESH_MS)
    {
        return;
    }
    lastLcdUpdateMs = now;

    // Row 0: Local Date & Time (DD/MM/YY HH:MM)
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 10))
    {
        char timeBuf[32];
        snprintf(timeBuf, sizeof(timeBuf), "%02u/%02u/%02u %02u:%02u",
                 static_cast<unsigned>(timeinfo.tm_mday % 100),
                 static_cast<unsigned>((timeinfo.tm_mon + 1) % 100),
                 static_cast<unsigned>(timeinfo.tm_year % 100),
                 static_cast<unsigned>(timeinfo.tm_hour % 100),
                 static_cast<unsigned>(timeinfo.tm_min % 100));
        printPaddedLine(0, timeBuf);
    }
    else
    {
        printPaddedLine(0, "Syncing Time...");
    }

    // Row 1: Temperature & Humidity from DHT11
    const float t = getTemperature();
    const float h = getHumidity();
    char sensorBuf[32];

    if (t > 0.0f || h > 0.0f)
    {
        snprintf(sensorBuf, sizeof(sensorBuf), "T:%.1fC H:%.1f%%", t, h);
    }
    else
    {
        snprintf(sensorBuf, sizeof(sensorBuf), "Reading DHT...");
    }

    printPaddedLine(1, sensorBuf);
}
