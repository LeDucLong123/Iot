#include <Arduino.h>
#include <WiFi.h>

#include "config.h"
#include "wifi_manager.h"

static constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS   = 15000UL;
static constexpr unsigned long WIFI_RECONNECT_INTERVAL_MS = 10000UL;

static unsigned long lastReconnectAttemptMs = 0;

void connectWifi()
{
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("[WiFi] Connecting");
    const unsigned long startMs = millis();

    while (WiFi.status() != WL_CONNECTED && (millis() - startMs < WIFI_CONNECT_TIMEOUT_MS))
    {
        delay(250);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.printf("\n[WiFi] Connected | IP: %s\n", WiFi.localIP().toString().c_str());
    }
    else
    {
        Serial.println("\n[WiFi] Connection timeout; continuing in offline mode and retrying in background.");
    }
}

void wifiLoop()
{
    if (WiFi.status() == WL_CONNECTED)
    {
        return;
    }

    const unsigned long now = millis();
    if (now - lastReconnectAttemptMs >= WIFI_RECONNECT_INTERVAL_MS)
    {
        lastReconnectAttemptMs = now;
        Serial.println("[WiFi] Disconnected; attempting background reconnect...");
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}

bool isWifiConnected()
{
    return WiFi.status() == WL_CONNECTED;
}
