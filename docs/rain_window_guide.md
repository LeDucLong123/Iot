# Hướng dẫn Cảm biến Mưa (LM393) & Tự động Đóng/Mở Tấm Chắn Mưa (Servo D11)

Tài liệu này mô tả logic tự động bảo vệ khi trời mưa trong module `rain_manager` trên ESP32 kết hợp điều khiển Servo cửa sổ (`D11`) trên Arduino Uno qua bus I2C.

---

## 1. Luồng hoạt động & Khóa an toàn

```mermaid
flowchart TD
    Start(["Đọc LM393 GPIO 27 mỗi 500ms"]) --> CheckRain{"DO == LOW (Có mưa)?"}
    CheckRain -- Có mưa --> RainAct["Publish sensor/rain = ON<br/>Kích hoạt tấm chắn: I2C [0x05, 0]<br/>Publish window/state = OPEN"]
    CheckRain -- Khô ráo --> DryAct["Publish sensor/rain = OFF<br/>Đếm trễ 5 giây chống nhiễu"]
    DryAct --> Release["Sau 5s khô: nhả tấm chắn I2C [0x05, 90]<br/>Publish window/state = CLOSE"]
```

- **Tự động kích hoạt khi có mưa:** Cảm biến mưa LM393 xuất `LOW` trên chân `DO` khi phát hiện nước; ESP32 lập tức gửi lệnh I2C `[0x05, 0]` để Servo `D11` xoay về góc `0°` (kích hoạt tấm chắn mưa).
- **Khóa an toàn (Safety Interlock):** Trong lúc trời đang mưa, nếu người dùng gửi lệnh tắt tấm chắn từ Home Assistant, ESP32 sẽ từ chối và đồng bộ lại trạng thái `OPEN` lên giao diện.
- **Chống dao động khi tạnh mưa:** Sau khi bề mặt cảm biến khô (`DO == HIGH`), hệ thống chờ `5 giây` ổn định trước khi tự động gửi `[0x05, 90]` để trả servo về trạng thái thoáng (`90°`).

---

## 2. Đấu nối phần cứng

- **Cảm biến mưa LM393 (ESP32):** `VCC` → `3.3V`, `GND` → `GND`, `DO` → `GPIO 27`.
- **Servo cửa sổ / tấm chắn mưa (Arduino Uno):** Tín hiệu → `D11`, `VCC` → `5V`, `GND` → `GND`.

---

## 3. Giao thức I2C & MQTT

- **I2C (`0x08`):** `I2C_CMD_WINDOW_SERVO (0x05)` với `data = 0` (kích hoạt tấm chắn) hoặc `data = 90` (mở thoáng).
- **MQTT:**
  - `home/esp32/sensor/rain` (`ON` / `OFF`)
  - `home/esp32/window/set` & `home/esp32/window/state` (`OPEN` / `CLOSE`)
