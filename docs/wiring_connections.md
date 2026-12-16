# Hướng dẫn Đấu nối Chân Thiết bị (Wiring Connections Reference)

Tài liệu này tổng hợp toàn bộ kết nối phần cứng giữa ESP32 (Master), Arduino Uno (Slave) và các thiết bị ngoại vi trong hệ thống, đồng bộ 100% với mã nguồn firmware (`config.h` và `i2c_slave_manager.h`).

---

## 1. Giao tiếp I2C giữa ESP32 và Arduino Uno (Không dùng mạch chuyển áp LLC)

- **Đường truyền I2C (bắt buộc nối chung GND):**
  - `SCL`: ESP32 `GPIO 22` ↔ Arduino Uno `A5`
  - `SDA`: ESP32 `GPIO 21` ↔ Arduino Uno `A4`
  - `GND`: ESP32 `GND` ↔ Arduino Uno `GND`
- **Điện trở kéo lên ngoài (2 điện trở `4.7kΩ` hoặc `10kΩ` kéo về `3.3V`):**
  - Điện trở 1: nối giữa đường `SDA` và chân `3.3V` của ESP32.
  - Điện trở 2: nối giữa đường `SCL` và chân `3.3V` của ESP32.
- *Lưu ý:* Firmware Arduino Uno đã chủ động tắt điện trở kéo lên nội `5V` trên `A4`/`A5`. Nên giữ dây I2C ngắn (`< 20 cm`) để tránh nhiễu và suy hao tín hiệu.

---

## 2. Thiết bị kết nối vào ESP32 (Master)

| Thiết bị | Chân thiết bị | Chân ESP32 | Ghi chú |
| :--- | :--- | :--- | :--- |
| **RFID MFRC522 (SPI)** | `VCC` / `GND` | `3.3V` / `GND` | Không cấp `5V` cho MFRC522 |
| | `SDA (SS)` / `RST` | `GPIO 5` / `GPIO 14` | |
| | `SCK` / `MOSI` / `MISO` | `GPIO 18` / `23` / `19` | Bus SPI mặc định của ESP32 |
| **LCD 16x2 I2C (`0x27`)** | `VCC` / `GND` | `5V (VIN)` / `GND` | Cần `5V` để đèn nền rõ |
| | `SDA` / `SCL` | `GPIO 21` / `GPIO 22` | Dùng chung bus I2C với Arduino Uno |
| **DHT11** | `VCC` / `GND` / `DATA` | `3.3V` / `GND` / `GPIO 15` | |
| **Quạt làm mát (L298N / Relay)** | `IN1` | `GPIO 12` | Cấp nguồn rời cho L298N, nối chung `GND` |
| **Cảm biến mưa LM393** | `VCC` / `GND` / `DO` | `3.3V` / `GND` / `GPIO 27` | Tích cực mức `LOW` khi có nước |
| **HC-SR04 (Radar nhà vệ sinh)** | `VCC` / `GND` | `5V (VIN)` / `GND` | |
| | `TRIG` / `ECHO` | `GPIO 25` / `GPIO 26` | |
| **Cảm biến rung SW-420** | `VCC` / `GND` / `DO` | `3.3V` / `GND` / `GPIO 32` | Tích cực mức `HIGH` khi có rung |
| **Cảm biến khí gas MQ-2/MQ-5** | `VCC` / `GND` / `DO` | `5V (VIN)` / `GND` / `GPIO 4` | Tích cực mức `LOW` khi phát hiện gas |
| **Còi báo động chung (Active Buzzer)** | `VCC (+)` / `GND (-)` | `GPIO 33` / `GND` | Kích hoạt khi có gas hoặc rung chấn |
| **LED trạng thái (LED 1)** | Anode (`220Ω`) / Cathode | `GPIO 2` / `GND` | |

---

## 3. Thiết bị kết nối vào Arduino Uno (I2C Slave `0x08`)

| Thiết bị | Chân Arduino Uno | Ghi chú |
| :--- | :--- | :--- |
| **Servo cửa chính (SG90)** | `D12` | Nguồn `5V`, nối chung `GND` |
| **Servo cửa sổ / tấm chắn mưa (SG90)** | `D11` | Nguồn `5V`, nối chung `GND` |
| **Còi báo lỗi quẹt thẻ RFID** | `D10` | Active buzzer (tự tắt sau 1 giây) |
| **LED RFID Đỏ (thẻ không hợp lệ)** | `D9` | Qua điện trở `220Ω` |
| **LED RFID Xanh (thẻ hợp lệ)** | `D8` | Qua điện trở `220Ω` |
| **Đèn phòng khách** | `D7` | Qua điện trở `220Ω` |
| **Đèn bếp** | `D6` | Qua điện trở `220Ω` |
| **Đèn phòng ngủ** | `D5` | Qua điện trở `220Ω` |
| **Đèn nhà vệ sinh** | `D4` | Qua điện trở `220Ω` |
