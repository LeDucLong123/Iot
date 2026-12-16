# Smart Home IoT System (ESP32 + Arduino Uno + MQTT + Home Assistant)

A modular multi-microcontroller Smart Home IoT firmware and local infrastructure stack built with **ESP32** (Master controller), **Arduino Uno** (ATmega328P I2C I/O expander / Slave actuator node), **Eclipse Mosquitto** (MQTT broker), and **Home Assistant** via **Docker Compose**.

---

## System Architecture

```mermaid
flowchart LR
    HA["Home Assistant<br/>(Dashboard :8123)"] <-->|"MQTT Pub/Sub"| BROKER["Eclipse Mosquitto<br/>(Broker :1883)"]
    BROKER <-->|"Wi-Fi / TCP"| ESP["ESP32 DevKit<br/>(Master Controller)"]
    ESP <-->|"I2C Bus 0x08 (SDA=21, SCL=22)<br/>2-byte Command Frames"| UNO["Arduino Uno<br/>(I2C Slave Actuator Node)"]

    subgraph ESP_IO["ESP32 Direct Peripherals"]
        RFID["MFRC522 RFID (SPI)"]
        DHT["DHT11 Temp/Humidity"]
        RAIN["LM393 Rain Sensor"]
        RADAR["HC-SR04 Ultrasonic"]
        SAFETY["SW-420 Vibration & MQ Gas"]
        LCD["LCD 16x2 (I2C 0x27)"]
        FAN["Cooling Fan / L298N (GPIO 12)"]
        ALARM["Shared Alarm Buzzer (GPIO 33)"]
    end

    subgraph UNO_IO["Arduino Uno Actuators"]
        DOOR["Main Door Servo SG90 (D12)"]
        WINDOW["Window / Rain Shield Servo (D11)"]
        ROOMS["Room LEDs (D4–D7)"]
        RFID_IND["RFID Green/Red LEDs (D8, D9)<br/>& Error Buzzer (D10)"]
    end

    ESP_IO <--> ESP
    UNO --> UNO_IO
```

### Key Engineering Highlights

- **Dual-MCU Master/Slave Architecture:** ESP32 handles Wi-Fi, MQTT, NTP time sync, sensor fusion, and automation logic; Arduino Uno acts as a dedicated I2C slave (`0x08`) offloading PWM servo control and multi-room digital outputs.
- **Shared Binary I2C Protocol & ISR FIFO Queue:** Both MCUs share [`include/i2c_protocol.h`](include/i2c_protocol.h). The Arduino Uno slave buffers incoming 2-byte I2C frames in an interrupt-safe 16-entry circular FIFO ring buffer so rapid burst commands (e.g., Home Assistant *All Lights* group toggles) are never dropped.
- **Offline-Resilient Non-Blocking Super-Loop:** All sensor polling, auto-timers, Wi-Fi recovery, and MQTT reconnects are driven by `millis()` without blocking `delay()` loops, ensuring local safety mechanisms (gas/vibration alarm, rain shield, RFID door lock, bathroom presence lighting) keep running even if Wi-Fi or the MQTT broker goes offline.
- **Safe 3.3V/5V Direct I2C Interfacing:** AVR internal 5V pull-ups on `A4`/`A5` are disabled in firmware and external `4.7kΩ–10kΩ` pull-ups tie `SDA`/`SCL` to ESP32 `3.3V`.
- **Containerized Local IoT Backend:** One-command local deployment of Mosquitto and Home Assistant via `docker compose up -d` with zero cloud dependency.

---

## Features

| Subsystem | Sensor / Input | Actuator / Output | Automation & Safety Behavior |
| :--- | :--- | :--- | :--- |
| **RFID Door Lock** | MFRC522 (SPI) / Home Assistant | Main Door Servo (`D12`), Green/Red LEDs (`D8`/`D9`), Buzzer (`D10`) | Validates UID against allowlist, unlocks for 3s then auto-locks, logs JSON access events to MQTT; unauthorized cards trigger red LED (3s) + error buzzer (1s). |
| **Thermal Fan Control** | DHT11 (`GPIO 15`) | Fan / L298N (`GPIO 12`) | Polls every 5s; in **Auto** mode activates fan above `30.0 °C`; manual override switches seamlessly to **Manual** mode. |
| **Rain Shield / Window** | LM393 Rain Sensor (`GPIO 27`) | Window Servo (`D11`) | Automatically engages rain shield on `LOW` detection, interlocks against manual deactivation while raining, and releases 5s after drying. |
| **Presence Lighting** | HC-SR04 Ultrasonic (`GPIO 25/26`) | Bathroom LED (`D4`) | Turns light ON when distance `< 10 cm` and automatically turns OFF 5s after vacancy; synced bi-directionally with Home Assistant. |
| **Hazard Alarm** | SW-420 Vibration (`GPIO 32`) & MQ-2/MQ-5 Gas (`GPIO 4`) | Shared Active Buzzer (`GPIO 33`) | Triggers immediate local buzzer and Home Assistant binary alerts on vibration (5s latch) or gas leak. |
| **Local Display** | NTP (`pool.ntp.org`, UTC+7) + DHT11 | LCD1602 I2C (`0x27`) | Refreshes date/time (`DD/MM/YY HH:MM`) and live temperature/humidity every 1s. |
| **Room Lighting** | Home Assistant MQTT switches | ESP32 Status LED (`GPIO 2`), Living/Kitchen/Bedroom/Bathroom LEDs (`D7`/`D6`/`D5`/`D4`) | Supports individual toggles and Home Assistant *All Lights* group switch. |

---

## Repository Structure

```text
.
├── include/
│   └── i2c_protocol.h              # Shared I2C slave address, clock & 2-byte command definitions
├── src/
│   ├── esp32/
│   │   ├── main.cpp                # ESP32 master entry point & non-blocking super-loop
│   │   ├── include/                # Module headers, pin map (config.h), secrets.h.example
│   │   └── modules/                # WiFi, MQTT, I2C master, RFID, DHT, Rain, Radar, Gas, Quake, LCD
│   └── arduino/
│       ├── main.cpp                # Arduino Uno slave entry point
│       ├── include/                # Pin assignments & slave interface
│       └── modules/                # Interrupt-safe FIFO I2C slave & actuator controller
├── homeassistant/
│   └── config/configuration.yaml   # Home Assistant MQTT entity definitions
├── mosquitto/
│   └── config/mosquitto.conf       # Mosquitto broker configuration
├── docs/                           # Detailed Vietnamese wiring & module guides
│   ├── wiring_connections.md
│   ├── rfid_guide.md
│   ├── sensor_fan_guide.md
│   └── rain_window_guide.md
├── docker-compose.yml              # Local Mosquitto + Home Assistant stack
└── platformio.ini                  # Multi-target PlatformIO build ([env:esp32], [env:uno])
```

---

## I2C Command Protocol (ESP32 Master → Arduino Uno Slave `0x08`)

Every transaction sends a 2-byte packet: `[Command_ID, Data]`.

| Command ID | Symbol | Data Values | Action on Arduino Uno |
| :--- | :--- | :--- | :--- |
| `0x01` | `I2C_CMD_DOOR_SERVO` | `90` / `0` | Open door servo (`D12`) + Green LED ON / Close door + Green LED OFF |
| `0x02` | `I2C_CMD_RFID_DENIED` | `1` | Activate Red LED (`D9`, 3s) + RFID error buzzer (`D10`, 1s) |
| `0x03` | `I2C_CMD_LIVING_ROOM_LED` | `1` / `0` | Living room LED (`D7`) ON / OFF |
| `0x05` | `I2C_CMD_WINDOW_SERVO` | `0..180` | Move window / rain shield servo (`D11`) to angle (`0°` active, `90°` inactive) |
| `0x06` | `I2C_CMD_KITCHEN_LED` | `1` / `0` | Kitchen LED (`D6`) ON / OFF |
| `0x07` | `I2C_CMD_BEDROOM_LED` | `1` / `0` | Bedroom LED (`D5`) ON / OFF |
| `0x08` | `I2C_CMD_BATHROOM_LED` | `1` / `0` | Bathroom LED (`D4`) ON / OFF |

---

## MQTT Topic Map

### Command Topics (Home Assistant → ESP32)

| Topic | Payload | Description |
| :--- | :--- | :--- |
| `home/esp32/led1/set` | `ON` / `OFF` | ESP32 on-board status LED (`GPIO 2`) |
| `home/esp32/led_phong_khach/set` | `ON` / `OFF` | Living room LED |
| `home/esp32/led_bep/set` | `ON` / `OFF` | Kitchen LED |
| `home/esp32/led_phong_ngu/set` | `ON` / `OFF` | Bedroom LED |
| `home/esp32/led_nha_ve_sinh/set` | `ON` / `OFF` | Bathroom LED (manual override) |
| `home/esp32/servo/set` | `OPEN` / `CLOSE` | Main door lock servo |
| `home/esp32/fan/mode/set` | `auto` / `manual` | Fan control mode |
| `home/esp32/fan/set` | `ON` / `OFF` | Manual fan control (switches mode to `manual`) |
| `home/esp32/window/set` | `OPEN` / `CLOSE` | Rain shield / window servo (locked while raining) |

### Telemetry & State Topics (ESP32 → Home Assistant)

| Topic | Payload | Description |
| :--- | :--- | :--- |
| `home/esp32/sensor/temperature` | Float (`°C`) | DHT11 temperature |
| `home/esp32/sensor/humidity` | Float (`%`) | DHT11 relative humidity |
| `home/esp32/sensor/rain` | `ON` / `OFF` | Rain detection status |
| `home/esp32/sensor/earthquake` | `ON` / `OFF` | Vibration / earthquake alert |
| `home/esp32/sensor/gas` | `ON` / `OFF` | Gas leak alert |
| `home/esp32/servo/state` | `OPEN` / `CLOSE` | Main door state |
| `home/esp32/window/state` | `OPEN` / `CLOSE` | Rain shield / window state |
| `home/esp32/fan/state` | `ON` / `OFF` | Cooling fan state |
| `home/esp32/fan/mode/state` | `auto` / `manual` | Cooling fan mode |
| `home/esp32/led_nha_ve_sinh/state` | `ON` / `OFF` | Bathroom light state |
| `home/esp32/rfid/log` | JSON | `{"uid":"XX XX XX XX","status":"authorized\|unauthorized"}` |

---

## Hardware Pinout Summary

Full wiring instructions and safety notes (pull-up resistors, shared GND, 3.3V/5V rails) are documented in [`docs/wiring_connections.md`](docs/wiring_connections.md).

<details>
<summary><strong>ESP32 DevKit (Master) Pinout</strong></summary>

| Peripheral | Signal | ESP32 GPIO |
| :--- | :--- | :--- |
| I2C Bus (Arduino Uno + LCD1602) | `SDA` / `SCL` | `GPIO 21` / `GPIO 22` |
| RFID MFRC522 (SPI) | `SS` / `SCK` / `MOSI` / `MISO` / `RST` | `GPIO 5` / `18` / `23` / `19` / `14` |
| DHT11 | `DATA` | `GPIO 15` |
| Cooling Fan (via L298N / Relay) | `IN1` | `GPIO 12` |
| LM393 Rain Sensor | `DO` (active `LOW`) | `GPIO 27` |
| HC-SR04 Ultrasonic | `TRIG` / `ECHO` | `GPIO 25` / `GPIO 26` |
| SW-420 Vibration Sensor | `DO` (active `HIGH`) | `GPIO 32` |
| MQ-2 / MQ-5 Gas Sensor | `DO` (active `LOW`) | `GPIO 4` |
| Shared Alarm Buzzer | `VCC (+)` | `GPIO 33` |
| Status LED | Anode (`220Ω`) | `GPIO 2` |

</details>

<details>
<summary><strong>Arduino Uno (I2C Slave 0x08) Pinout</strong></summary>

| Peripheral | Arduino Pin |
| :--- | :--- |
| I2C Bus (`SDA` / `SCL`) | `A4` / `A5` (external `4.7kΩ–10kΩ` pull-ups to ESP32 `3.3V`) |
| Main Door Servo (SG90) | `D12` |
| Window / Rain Shield Servo (SG90) | `D11` |
| RFID Error Buzzer | `D10` |
| RFID Red LED (Denied) | `D9` |
| RFID Green LED (Authorized) | `D8` |
| Living Room LED | `D7` |
| Kitchen LED | `D6` |
| Bedroom LED | `D5` |
| Bathroom LED | `D4` |

</details>

---

## Quick Start

### 1. Start Local Mosquitto & Home Assistant Stack

```bash
docker compose up -d
```

- **Mosquitto MQTT Broker:** `localhost:1883`
- **Home Assistant Dashboard:** `http://localhost:8123`

### 2. Configure Wi-Fi & MQTT Credentials

Copy the template secrets file and update your LAN Wi-Fi and broker IP (ignored by Git):

```bash
cp src/esp32/include/secrets.h.example src/esp32/include/secrets.h
```

Edit `src/esp32/include/secrets.h`:

```cpp
#define WIFI_SSID_VALUE     "YOUR_WIFI_SSID"
#define WIFI_PASSWORD_VALUE "YOUR_WIFI_PASSWORD"
#define MQTT_SERVER_VALUE   "192.168.1.100"
#define MQTT_PORT_VALUE     1883
```

### 3. Build & Flash Firmware with PlatformIO

```bash
# ESP32 Master
pio run -e esp32
pio run -e esp32 -t upload
pio device monitor -e esp32

# Arduino Uno Slave
pio run -e uno
pio run -e uno -t upload
pio device monitor -e uno
```

---

## Documentation

- [Wiring Connections Reference](docs/wiring_connections.md)
- [RFID Door Lock & I2C Direct Wiring Guide](docs/rfid_guide.md)
- [DHT11 & Cooling Fan Automation Guide](docs/sensor_fan_guide.md)
- [LM393 Rain Sensor & Window Servo Guide](docs/rain_window_guide.md)
