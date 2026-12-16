# Hướng dẫn Hệ thống Cảm biến Nhiệt độ/Độ ẩm (DHT11) & Quạt Làm Mát

Tài liệu này mô tả luồng xử lý của module `dht_manager` trên ESP32: đọc nhiệt độ/độ ẩm từ cảm biến DHT11, publish dữ liệu lên Home Assistant qua MQTT và điều khiển quạt làm mát trực tiếp qua `GPIO 12` theo 2 chế độ **Auto** và **Manual**.

---

## 1. Luồng hoạt động

```mermaid
flowchart TD
    Start(["Đọc DHT11 mỗi 5 giây"]) --> Valid{"Đọc hợp lệ?"}
    Valid -- Không --> Start
    Valid -- Có --> Pub["Publish temperature & humidity lên MQTT"]
    Pub --> Mode{"Chế độ quạt?"}
    Mode -- Auto --> CheckT{"Nhiệt độ T > 30.0°C?"}
    CheckT -- Đúng --> On["Bật quạt GPIO 12 & publish state = ON"]
    CheckT -- Sai --> Off["Tắt quạt GPIO 12 & publish state = OFF"]
    Mode -- Manual --> Manual["Giữ nguyên trạng thái theo lệnh từ Home Assistant"]
```

- **Chế độ Tự động (`auto`):** Khi `T > 30.0°C`, ESP32 bật quạt (`GPIO 12 = HIGH`); khi `T <= 30.0°C`, ESP32 tắt quạt (`GPIO 12 = LOW`).
- **Chế độ Thủ công (`manual`):** Khi người dùng bật/tắt công tắc **Quạt Làm Mát** trên Home Assistant, hệ thống tự động chuyển về `manual` để ưu tiên thao tác thủ công và đồng bộ lại chế độ lên topic `home/esp32/fan/mode/state`.

---

## 2. Đấu nối phần cứng (ESP32)

- **DHT11:** `VCC` → `3.3V`, `GND` → `GND`, `DATA` → `GPIO 15`.
- **Quạt làm mát (qua L298N / Relay / Transistor):** `IN1` → `GPIO 12`, cấp nguồn rời cho mạch công suất và nối chung `GND` với ESP32 (không cấp dòng motor trực tiếp từ chân GPIO).

---

## 3. Topic MQTT liên quan

| Topic | Hướng | Payload |
| :--- | :--- | :--- |
| `home/esp32/sensor/temperature` | ESP32 → HA | Giá trị thực (`°C`) |
| `home/esp32/sensor/humidity` | ESP32 → HA | Giá trị thực (`%`) |
| `home/esp32/fan/mode/set` / `.../state` | 2 chiều | `auto` / `manual` |
| `home/esp32/fan/set` / `.../state` | 2 chiều | `ON` / `OFF` |
