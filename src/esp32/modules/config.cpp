#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#endif

#ifndef WIFI_SSID_VALUE
#define WIFI_SSID_VALUE "YOUR_WIFI_SSID"
#endif

#ifndef WIFI_PASSWORD_VALUE
#define WIFI_PASSWORD_VALUE "YOUR_WIFI_PASSWORD"
#endif

#ifndef MQTT_SERVER_VALUE
#define MQTT_SERVER_VALUE "192.168.1.100"
#endif

#ifndef MQTT_PORT_VALUE
#define MQTT_PORT_VALUE 1883
#endif

const char *WIFI_SSID     = WIFI_SSID_VALUE;
const char *WIFI_PASSWORD = WIFI_PASSWORD_VALUE;

const char *MQTT_SERVER = MQTT_SERVER_VALUE;
const int MQTT_PORT     = MQTT_PORT_VALUE;

// Authorized RFID card UIDs (uppercase HEX bytes separated by spaces)
const char *AUTHORIZED_UIDS[] = {
    "12 34 56 78",
    "AB CD EF 12",
    "70 A6 AC 55",
    "E0 58 58 9B",
};

const int AUTHORIZED_UIDS_COUNT =
    static_cast<int>(sizeof(AUTHORIZED_UIDS) / sizeof(AUTHORIZED_UIDS[0]));
