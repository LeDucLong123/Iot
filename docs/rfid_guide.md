# Hướng dẫn Hệ thống Khóa cửa RFID & Servo qua I2C (Không dùng LLC)

Tài liệu này mô tả nguyên lý hoạt động, sơ đồ đấu nối I2C trực tiếp giữa ESP32 (`3.3V`) và Arduino Uno (`5V`), cũng như giao thức điều khiển khóa cửa RFID.

---

## 1. Kết nối I2C trực tiếp an toàn (`3.3V` Pull-up)

Để giao tiếp I2C trực tiếp giữa ESP32 (`3.3V`) và Arduino Uno (`5V`) mà không cần mạch chuyển mức logic LLC, sử dụng **2 điện trở kéo lên ngoài (`4.7kΩ` – `10kΩ`) kéo về nguồn `3.3V`** của ESP32 và vô hiệu hóa pull-up nội `5V` trên Arduino Uno trong firmware.

```text
                  +3.3V (ESP32)
                    |
            +-------+-------+
            |               |
          [10k]           [10k]   <-- 2 điện trở kéo lên ngoài (pull-up)
            |               |
SDA: GPIO 21 -------*-------|------------ A4 (Arduino Uno)
                            |
SCL: GPIO 22 ---------------*------------ A5 (Arduino Uno)

GND: GND -------------------------------- GND (Bắt buộc nối chung đất)
```

> **Lưu ý về độ dài dây dẫn:** Giao thức I2C dùng cho khoảng cách ngắn; nên giữ dây `SDA`/`SCL` dưới **20 cm** để tránh điện dung ký sinh gây timeout. Nếu buộc phải dùng dây dài hơn trên breadboard, có thể hạ `I2C_CLOCK_HZ` trong `include/i2c_protocol.h` từ `100000UL` xuống `50000UL`.

---

## 2. Đấu nối phần cứng liên quan

- **ESP32 (Master) – Đầu đọc RFID MFRC522 (SPI):**
  - `VCC` → `3.3V`, `GND` → `GND`
  - `SDA (SS)` → `GPIO 5`, `SCK` → `GPIO 18`, `MOSI` → `GPIO 23`, `MISO` → `GPIO 19`, `RST` → `GPIO 14`
- **Arduino Uno (Slave `0x08`):**
  - Servo cửa chính (SG90): `D12`
  - LED RFID Xanh (thẻ hợp lệ): `D8` (qua `220Ω`)
  - LED RFID Đỏ (thẻ từ chối): `D9` (qua `220Ω`)
  - Còi báo lỗi RFID: `D10`

---

## 3. Giao thức I2C (2 byte `[Command_ID, Data]`)

Định nghĩa thống nhất trong [`include/i2c_protocol.h`](../include/i2c_protocol.h):

- `I2C_CMD_DOOR_SERVO (0x01)`:
  - `[0x01, 90]`: Mở cửa (Servo `D12` quay `90°`, bật LED xanh `D8`).
  - `[0x01, 0]`: Đóng cửa (Servo `D12` quay `0°`, tắt LED xanh `D8`).
- `I2C_CMD_RFID_DENIED (0x02)`:
  - `[0x02, 1]`: Bật LED đỏ `D9` trong 3 giây và kích còi cảnh báo `D10` trong 1 giây.

---

## 4. Vận hành & thêm thẻ mới

1. Quẹt thẻ lên đầu đọc MFRC522 và xem mã UID trên Serial Monitor ESP32 (`115200` baud).
2. Thêm chuỗi UID (HEX in hoa, cách nhau bởi dấu cách) vào mảng `AUTHORIZED_UIDS` trong `src/esp32/modules/config.cpp`.
3. Mọi lượt quẹt thẻ được publish dưới dạng JSON lên topic `home/esp32/rfid/log` và trạng thái cửa đồng bộ qua `home/esp32/servo/state` (`OPEN`/`CLOSE`).
