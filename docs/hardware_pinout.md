# Thiết kế Phần cứng & Sơ đồ Đấu nối — Node Sensor (Slave)

Tài liệu đặc tả phần cứng, sơ đồ chân (Pinout) và quy tắc cấp nguồn cho cụm **Node Sensor** sử dụng bo mạch **Yolo UNO OhStem (ESP32-S3)** trong hệ thống Giám sát & Điều khiển Nhà kính Thông minh (`CO3037_L01_ASSIGNMENT_IOT_GREENHOUSE`).

---

## 1. Danh sách Linh kiện Phần cứng (BOM)

| STT | Tên thiết bị / Module | Giao tiếp / Tín hiệu | Điện áp hoạt động | Chức năng trong hệ thống |
| :---: | :--- | :--- | :--- | :--- |
| 1 | **Yolo UNO OhStem** (`ESP32-S3-WROOM-1`) | Vi điều khiển trung tâm | `5V` (USB-C) / `3.3V` | Thu thập dữ liệu cảm biến, điều khiển chấp hành & gửi ESP-NOW |
| 2 | **Cảm biến Soil NPK Storage** | RS485 (`Modbus RTU`) | `12V DC` (Nguồn rời) | Đo chỉ số dinh dưỡng đất: Đạm (`N`), Lân (`P`), Kali (`K`) |
| 3 | **Mạch chuyển đổi TTL to RS485 (`XY-K485`)** | UART (`TX/RX`) $\leftrightarrow$ RS485 | `3.3V` | Chuyển đổi mức logic UART sang chuẩn vi sai RS485 (tự động đảo chiều) |
| 4 | **Cảm biến không khí `DHT20`** | I2C (`0x38`) | `3.3V` | Đo nhiệt độ (`°C`) và độ ẩm không khí (`%`) |
| 5 | **Cảm biến ánh sáng `BH1750FVI`** | I2C (`0x23`) | `3.3V` | Đo cường độ ánh sáng (`lux` $\rightarrow$ quy đổi `%`) |
| 6 | **Capacitive Soil Moisture Sensor v1.2** | Analog (`ADC`) | `3.3V` | Đo độ ẩm đất (`0 - 100%`) |
| 7 | **Module Relay 4 kênh** | Digital Output | `5V` / Kích `LOW` | Đóng/cắt nguồn cho máy bơm, quạt thông gió & 2 kênh dự phòng |
| 8 | **Máy bơm mini `R385`** | Tải DC qua Relay K1 | `12V DC` (Nguồn rời) | Tưới nước cho cây theo 3 mức tưới (`Off / Low / High`) |
| 9 | **Quạt tản nhiệt DC `5V`** | Tải DC qua Relay K2 | `5V DC` | Thông gió làm mát khi nhiệt độ không khí vượt ngưỡng |
| 10 | **Module Đèn giao thông (Traffic Light)** | Digital Output (3 LED) | `3.3V` | Hiển thị trực quan trạng thái mức tưới (`Xanh / Vàng / Đỏ`) |

---

## 2. Sơ đồ khối Kết nối Phần cứng

```mermaid
graph LR
    subgraph Power["Hệ thống Nguồn"]
        P12V["Nguồn rời 12V DC"]
        P3V3["Yolo UNO 3V3 / 5V"]
    end

    subgraph Sensors["Cụm Cảm biến"]
        NPK["Soil NPK Storage<br/>(N, P, K)"]
        XY["XY-K485<br/>(TTL <-> RS485)"]
        DHT["DHT20<br/>(Temp & Hum Air)"]
        BH["BH1750FVI<br/>(Light)"]
        SOIL["Soil Moisture v1.2<br/>(Soil Hum)"]
    end

    subgraph MCU["Yolo UNO (ESP32-S3)"]
        UART["UART1<br/>TX: GPIO 43 | RX: GPIO 44"]
        I2C["Bus I2C<br/>SDA: GPIO 11 | SCL: GPIO 12"]
        ADC["ADC1_CH0<br/>A0: GPIO 1"]
        GPIO["Digital Out<br/>D5..D9 (GPIO 8,9,10,17,18)"]
    end

    subgraph Actuators["Cơ cấu Chấp hành & Hiển thị"]
        RL["Module Relay 4 kênh<br/>(IN1: D5 | IN2: D6 | IN3-4: Dự phòng)"]
        PUMP["Máy bơm R385 (12V)"]
        FAN["Quạt tản nhiệt (5V)"]
        LED["Đèn giao thông<br/>Xanh(D7) - Vàng(D8) - Đỏ(D9)"]
    end

    P12V -->|"Nâu (+), Đen (-)"| NPK
    NPK <-->|"Vàng (A+), Xanh (B-)"| XY
    XY <-->|"RXD/TXD"| UART
    DHT <-->|"0x38"| I2C
    BH <-->|"0x23"| I2C
    SOIL -->|"AOUT"| ADC

    GPIO -->|"IN1"| RL -->|"Kênh 1"| PUMP
    GPIO -->|"IN2"| RL -->|"Kênh 2"| FAN
    GPIO --> LED
    P12V -.->|"Chung Mass (GND)"| MCU
```

---

## 3. Bảng Ánh xạ Chân chi tiết (Pinout Mapping)

### 3.1. Kết nối Cảm biến & Mạch giao tiếp
| Thiết bị | Chân trên Module | Chân trên Yolo UNO | GPIO ESP32-S3 | Thông số cấu hình trong `config.h` |
| :--- | :--- | :--- | :---: | :--- |
| **XY-K485** | `RXD` | `TX` | `GPIO 43` | `NPK_TX_PIN = 43` (`9600 bps`, `8N1`) |
| **XY-K485** | `TXD` | `RX` | `GPIO 44` | `NPK_RX_PIN = 44`, Thanh ghi `0x001E` (3 regs) |
| **XY-K485** | `VCC` / `GND` | `3V3` / `GND` | — | Dùng logic `3.3V` an toàn cho ESP32-S3 |
| **Soil NPK Storage** | `Vàng` / `Xanh dương` | `A+` / `B-` (trên XY-K485) | — | Cấp nguồn rời `12V` vào dây `Nâu (+)` & `Đen (-)` |
| **DHT20** | `SDA` / `SCL` | Cổng Grove `I2C` | `GPIO 11` / `12` | `I2C_SDA_PIN = 11`, `I2C_SCL_PIN = 12` |
| **BH1750FVI** | `DAT` / `SCL` | Cổng Grove `I2C` | `GPIO 11` / `12` | Mắc chung bus I2C với DHT20; chân `ADDR` nối `GND` |
| **Soil Moisture v1.2** | `AOUT` | Cổng Grove `A0-A1` (`A0`) | `GPIO 1` | `SOIL_MOISTURE_PIN = 1` (ADC 12-bit) |

### 3.2. Kết nối Cơ cấu Chấp hành (Relay 4 kênh) & Đèn báo
| Thiết bị | Chân trên Module | Chân trên Yolo UNO | GPIO ESP32-S3 | Logic điều khiển |
| :--- | :--- | :--- | :---: | :--- |
| **Relay 4 kênh — Nguồn** | `VCC` / `GND` | `5V` / `GND` | — | Cấp nguồn `5V` để đảm bảo lực hút cuộn relay |
| **Relay Kênh 1 (Bơm R385)** | `IN1` | `D5` | `GPIO 8` | Kích mức thấp (`LOW` = Bật bơm, `HIGH` = Tắt bơm) |
| **Relay Kênh 2 (Quạt 5V)** | `IN2` | `D6` | `GPIO 9` | Kích mức thấp (`LOW` = Bật quạt, `HIGH` = Tắt quạt) |
| **Relay Kênh 3 & 4** | `IN3` / `IN4` | *(Chưa sử dụng)* | — | Dự phòng mở rộng (đèn chiếu sáng / phun sương) |
| **Đèn giao thông OhStem — Chân `A`** | `A` (Grove 4-pin) | Cổng Grove `A3-A2` (`A3`) | `GPIO 4` | Bit cao (MSB): `10` = Xanh, `01` = Vàng, `11` = Đỏ, `00` = Tắt |
| **Đèn giao thông OhStem — Chân `B`** | `B` (Grove 4-pin) | Cổng Grove `A3-A2` (`A2`) | `GPIO 3` | Bit thấp (LSB): Dùng chung nguồn `3V3` và `GND` trên cổng `A3-A2` |

---

## 4. Lưu ý An toàn Phần cứng khi Lắp ráp

1. **Bắt buộc nối chung Mass (`GND`):** Cực âm (`-`) của bộ nguồn rời `12V` (cấp cho cảm biến Soil NPK và máy bơm R385) phải nối chung với bất kỳ chân `GND` nào trên bo mạch Yolo UNO để đảm bảo mức điện áp tham chiếu chuẩn cho truyền thông RS485.
2. **Bảo vệ chống xung ngược cho Relay:** Máy bơm R385 là tải cảm (động cơ DC); cần mắc song song một diode dập xung **`1N4007`** (cực âm vạch trắng nối với cực dương `+12V` của bơm) để tránh xung điện áp ngược làm treo hoặc reset chip ESP32-S3 khi Relay ngắt.
3. **Bảo vệ chống nước đầu dò:** Cảm biến **Soil NPK Storage** chỉ cắm phần 3 đầu kim kim loại xuống đất, tuyệt đối không để nước ngập phần hộp nhựa đen chứa mạch điện tử phía trên.