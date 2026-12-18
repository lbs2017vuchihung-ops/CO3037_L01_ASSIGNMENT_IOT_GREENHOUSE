# Hệ thống Giám sát và Điều khiển Khí hậu Nhà kính (Greenhouse Climate Monitoring & Control System)

Dự án Bài tập lớn môn học **Internet of Things (CO3037)** – Học kỳ 261 (Năm học 2025–2026)  
**Khoa Khoa học và Kỹ thuật Máy tính – Trường Đại học Bách Khoa, ĐHQG-HCM**  
**Giảng viên hướng dẫn:** TS. Lê Trọng Nhân  
**Kho mã nguồn:** [https://github.com/lbs2017vuchihung-ops/CO3037_L01_ASSIGNMENT_IOT_GREENHOUSE](https://github.com/lbs2017vuchihung-ops/CO3037_L01_ASSIGNMENT_IOT_GREENHOUSE)

---

## 1. Tổng quan hệ thống
Hệ thống giám sát vi khí hậu và tự động hóa tưới tiêu, thông gió dành cho mô hình nhà kính nông nghiệp theo kiến trúc **IoT lai 4 tầng**:

* **Node Sensor (ESP32):** Đọc 4 nhóm cảm biến (DHT20 nhiệt độ/độ ẩm không khí qua I2C, BH1750 ánh sáng qua I2C, độ ẩm đất điện dung qua ADC và dinh dưỡng đất NPK chuẩn **Modbus RS485**), chạy **FreeRTOS** (`sensor_task` / `control_task` giao tiếp qua hàng đợi Queue), xử lý thuật toán **Hysteresis**, khóa liên động `AUTO/MANUAL`, các cơ chế an toàn tại biên (ngắt bơm quá 10 giây kèm chốt khóa `pump_timeout_latched`, nghỉ tối thiểu 60 giây ở `AUTO`, ngắt an toàn khi mất tín hiệu cảm biến) và điều khiển trực tiếp relay bơm/quạt cùng đèn giao thông cảnh báo độ lệch nhiệt độ.
* **Node Center (ESP32-S3 YoloUNO):** Giao tiếp nhị phân 2 chiều với Node Sensor qua **ESP-NOW**, hiển thị thông số trực tiếp lên màn hình **OLED**, tự hiện thực **Webserver nhúng cục bộ** trong mạng LAN và làm cầu nối USB Serial JSON (`115200 bps`) với PC Gateway.
* **PC IoT Gateway (Python):** Tổng hợp dữ liệu Serial, lưu lịch sử SQLite, cung cấp giao diện giám sát – điều khiển cục bộ (**NiceGUI**), tích hợp trợ lý **điều khiển và hỏi đáp bằng giọng nói tiếng Việt (N02)**, đồng thời làm cầu nối MQTT 2 chiều với **CoreIOT**.
* **CoreIOT Cloud:** Dashboard giám sát và điều khiển từ xa, RuleChain tự động hóa/đồng bộ thuộc tính và cảnh báo Notification.

### Bảng ánh xạ các yếu tố công nghệ hiện thực
| Mã CN | Yếu tố công nghệ | Thành phần / File đảm nhiệm | Điểm đăng ký |
| :---: | :--- | :--- | :---: |
| **T02** | Cảm biến sử dụng giao tiếp **Modbus RS485** (đo dinh dưỡng đất NPK) | `firmware/node_sensor/src/npk_sensor.cpp` | 1.0 |
| **T06** | Giao tiếp không dây nội bộ sử dụng **ESP-NOW** | `firmware/node_sensor` ↔ `firmware/node_center` | 1.5 |
| **T07** | **Webserver trên thiết bị** (tự hiện thực – hiển thị, điều khiển local qua LAN) | `firmware/node_center/src/web_ui.cpp` | 1.0 |
| **T08** | **IoT Gateway hiện thực trên PC**: tổng hợp dữ liệu, gửi lên CoreIOT, nhận lệnh từ CoreIOT và phân phối cho thiết bị local | `gateway/main.py` | 1.0 |
| **T10** | **Giao diện giám sát – điều khiển** trên IoT Gateway local | `gateway/ui/dashboard_ui.py`, `login_ui.py`, `landing_ui.py` | 1.0 |
| **T11** | Sử dụng template để phát triển ứng dụng, thiết kế **Dashboard**, giám sát và điều khiển từ xa | `coreiot/dashboard.json` (`Smart Greenhouse`) | 1.0 |
| **T12** | Sử dụng **RuleChain** để phát triển tính năng thông minh & đồng bộ thuộc tính | `coreiot/rulechain.json` (`Greenhouse_RuleChain`) | 1.0 |
| **T13** | Gửi cảnh báo bằng **Notification** khi dữ liệu vượt ngưỡng | CoreIOT Alarms & Notification Center | 0.5 |
| **Tổng** | **Điểm yếu tố công nghệ cốt lõi (tối đa 8.0 điểm)** | | **8.0 / 8.0** |

### Tính năng nâng cao (Điểm cộng)
| Mã NC | Tính năng nâng cao | Thành phần / File đảm nhiệm | Điểm cộng |
| :---: | :--- | :--- | :---: |
| **N02** | **Giọng nói – Âm thanh**: Điều khiển thiết bị, cài đặt ngưỡng và hỏi đáp trạng thái cảm biến tiếng Việt (STT & TTS) | `gateway/services/voice_nlu.py`, `gateway/ui/dashboard_ui.py` | **1.0** |

---

## 2. Cấu trúc thư mục mã nguồn

```text
CO3037_L01_ASSIGNMENT_IOT_GREENHOUSE/
├── ai/                                 # Dữ liệu, notebook & mô hình mở rộng
│   ├── dataset/
│   ├── models/
│   └── train_model.ipynb
├── coreiot/                            # Cấu hình xuất từ nền tảng CoreIOT (T11, T12, T13)
│   ├── tests/
│   ├── dashboard.json
│   ├── rulechain.json
│   └── README.md
├── docker/                             # Cấu hình Docker tùy chọn triển khai cục bộ
│   ├── .env.example
│   └── docker-compose.yml
├── docs/                               # Tài liệu, hình ảnh và sơ đồ hệ thống
├── firmware/                           # Mã nguồn vi điều khiển PlatformIO (C/C++)
│   ├── node_center/                    # Node Trung tâm (ESP32-S3 YoloUNO)
│   │   ├── include/
│   │   │   ├── config.example.h        # File cấu hình mẫu (Wi-Fi, MAC Node Sensor)
│   │   │   ├── espnow.h
│   │   │   ├── oled_display.h
│   │   │   └── web_ui.h
│   │   ├── src/
│   │   │   ├── espnow.cpp              # Truyền nhận gói tin ESP-NOW (T06)
│   │   │   ├── main.cpp                # Điều phối ESP-NOW, Serial JSON & Webserver
│   │   │   ├── oled_display.cpp        # Hiển thị thông số trên OLED
│   │   │   └── web_ui.cpp              # Webserver nhúng cục bộ qua LAN (T07)
│   │   ├── .gitignore
│   │   └── platformio.ini
│   └── node_sensor/                    # Node Cảm biến & Chấp hành (ESP32)
│       ├── include/
│       │   ├── actuator.h
│       │   ├── config.example.h        # File cấu hình mẫu (chân GPIO, Wi-Fi, MAC Center)
│       │   ├── config.local.h          # Khai báo SSID Wi-Fi 2.4GHz & MAC Node Center
│       │   ├── control_logic.h         # Thuật toán Hysteresis, Timeout 10s, Fail-Safe
│       │   ├── control_manager.h
│       │   ├── dht20_sensor.h
│       │   ├── espnow.h
│       │   ├── fan_driver.h
│       │   ├── light_sensor.h
│       │   ├── npk_sensor.h
│       │   └── soil_sensor.h
│       ├── src/
│       │   ├── actuator.cpp            # Điều khiển Relay bơm & đèn giao thông cảnh báo
│       │   ├── control_manager.cpp     # FreeRTOS control_task & hàng đợi Queue
│       │   ├── dht20_sensor.cpp        # Cảm biến nhiệt độ – độ ẩm không khí (I2C)
│       │   ├── espnow.cpp              # Đồng bộ kênh Wi-Fi & truyền nhận ESP-NOW (T06)
│       │   ├── fan_driver.cpp          # Điều khiển Relay quạt thông gió
│       │   ├── light_sensor.cpp        # Cảm biến ánh sáng BH1750 (I2C)
│       │   ├── main.cpp                # FreeRTOS sensor_task & khởi tạo hệ thống
│       │   ├── npk_sensor.cpp          # Cảm biến NPK Modbus RS485 (T02)
│       │   └── soil_sensor.cpp         # Cảm biến độ ẩm đất điện dung (ADC)
│       ├── .gitignore
│       └── platformio.ini
├── gateway/                            # Mã nguồn IoT Gateway chạy trên PC (Python)
│   ├── services/
│   │   ├── database.py                 # Lưu trữ lịch sử dữ liệu cảm biến cục bộ (SQLite)
│   │   └── voice_nlu.py                # Bộ phân tích ngôn ngữ tự nhiên tiếng Việt (N02)
│   ├── ui/
│   │   ├── dashboard_ui.py             # Dashboard giám sát, biểu đồ, điều khiển & giọng nói (T10)
│   │   ├── landing_ui.py               # Trang giới thiệu hệ thống
│   │   └── login_ui.py                 # Trang đăng nhập quản trị trạm Gateway
│   ├── config.example.yaml             # File cấu hình mẫu (Cổng COM, MQTT Host, Access Token)
│   ├── main.py                         # Chương trình chính điều phối Gateway, Serial & MQTT (T08)
│   └── requirements.txt                # Danh sách thư viện Python cần cài đặt
├── .gitignore                          # Loại trừ config.h, config.yaml, .env, .venv, .pio, *.db
└── README.md                           # Tài liệu mô tả kiến trúc và hướng dẫn vận hành
```

---

## 3. Hướng dẫn cài đặt, cấu hình và chạy hệ thống

### Bước 1: Cấu hình và nạp Firmware (PlatformIO)
1. Cài đặt **Visual Studio Code** kèm tiện ích mở rộng **PlatformIO IDE**.
2. Tạo file cấu hình thực tế từ file mẫu cho cả hai node *(file `config.h` nằm trong `.gitignore`, không đẩy lên GitHub)*:
   ```powershell
   copy firmware\node_sensor\include\config.example.h firmware\node_sensor\include\config.h
   copy firmware\node_center\include\config.example.h firmware\node_center\include\config.h
   ```
3. Cập nhật thông tin Wi-Fi **2.4GHz** (trùng `WIFI_SSID` ở cả 2 node để đồng bộ kênh sóng ESP-NOW), địa chỉ MAC đối tác (`GREENHOUSE_CENTER_MAC_INIT` trong `config.local.h` / `config.h` và `SLAVE_MAC` của `node_center`).
4. Mở `firmware/node_sensor`, nhấn **Build** và **Upload** lên mạch ESP32 cảm biến.
5. Mở `firmware/node_center`, nhấn **Build** và **Upload** lên mạch **ESP32-S3 YoloUNO**. Kiểm tra chính xác cổng **COM** của `node_center` (tránh nhầm với cổng COM của `node_sensor`):
   ```powershell
   [System.IO.Ports.SerialPort]::getportnames()
   ```
   *(Đóng toàn bộ Serial Monitor của `node_center` trước khi khởi chạy Gateway).*

### Bước 2: Cài đặt và cấu hình IoT Gateway trên PC
1. Mở Terminal tại thư mục gốc `CO3037_L01_ASSIGNMENT_IOT_GREENHOUSE`, tạo và kích hoạt môi trường ảo Python:
   ```powershell
   python -m venv .venv
   .\.venv\Scripts\Activate.ps1
   ```
2. Cài đặt các thư viện cần thiết:
   ```powershell
   pip install -r gateway/requirements.txt
   ```
3. Tạo file cấu hình từ file mẫu:
   ```powershell
   copy gateway\config.example.yaml gateway\config.yaml
   ```
4. Mở `gateway/config.yaml` và cập nhật thông số thực tế:
   * `serial.port`: Đúng cổng COM của **`node_center`** (ví dụ: `"COM17"`, baudrate `115200`).
   * `coreiot.host`: `"app.coreiot.io"` (cổng `1883`).
   * `coreiot.access_token`: Access Token của thiết bị `Greenhouse_Gateway` trên CoreIOT.

### Bước 3: Thiết lập nền tảng CoreIOT (T11, T12, T13)
1. Trên **`app.coreiot.io`**, tạo thiết bị `Greenhouse_Gateway` và import cấu hình từ thư mục `coreiot/`:
   * `coreiot/dashboard.json` → Dashboard **`Smart Greenhouse`**.
   * `coreiot/rulechain.json` → RuleChain **`Greenhouse_RuleChain`**.
2. Kiểm tra các widget dùng **Shared Attributes**:
   * Switch `Auto Mode` → key `auto_mode`
   * Slider `Temperature Threshold` (`0–50 °C`) → key `temp_threshold`
   * Slider `Soil Moisture Threshold` (`0–100 %`) → key `soil_threshold`
3. Trong **`Greenhouse_RuleChain`**, đảm bảo nhánh `Post attributes` từ `Message Type Switch` nối tới node **Save Attributes** (`Sync_Web_To_Shared`, scope: `Shared attributes`) để đồng bộ tức thì các thay đổi từ Web Dashboard và Giọng nói lên CoreIOT.

### Bước 4: Khởi chạy hệ thống
1. Cấp nguồn cho `node_sensor` và `node_center` (đợi màn hình OLED hiển thị thông số cảm biến).
2. Chạy chương trình Gateway:
   ```powershell
   python gateway/main.py
   ```
3. Mở trình duyệt **Google Chrome** hoặc **Microsoft Edge**, truy cập:
   ```text
   http://localhost:8080/dashboard
   ```

---

## 4. Điều khiển giọng nói tiếng Việt & Đồng bộ 2 chiều (N02)

Hệ thống tích hợp trợ lý điều khiển và hỏi đáp bằng **giọng nói tiếng Việt** trực tiếp trên Web Dashboard, sử dụng **Web Speech API** (`SpeechRecognition` & `SpeechSynthesis` chuẩn `vi-VN`) kết hợp bộ phân tích ngôn ngữ tự nhiên Python (`gateway/services/voice_nlu.py`).

### Hướng dẫn thao tác
1. Cấp quyền truy cập **Micro** cho `http://localhost:8080` trên trình duyệt Chrome/Edge.
2. Tại khung **Điều Khiển Giọng Nói (Tiếng Việt)**, nhấn nút **`Nói lệnh`** và đọc câu lệnh (hoặc nhập văn bản vào ô thoại và nhấn **Enter**).
3. Gateway tự động phân tích ý định, thực thi lệnh điều khiển, phản hồi bằng giọng nói tiếng Việt qua loa và đồng bộ đồng thời lên **CoreIOT** lẫn **Node Center**.

### Danh sách câu lệnh giọng nói hỗ trợ
| Nhóm chức năng | Ví dụ câu lệnh tiếng Việt | Hành động thực thi & Phản hồi |
| :--- | :--- | :--- |
| **Bật / Tắt thiết bị** *(chế độ `MANUAL`)* | *"Bật máy bơm"*, *"Tắt máy bơm"*, *"Tưới nước"*, *"Bật quạt"*, *"Tắt quạt thông gió"* | Đóng/ngắt Relay bơm và quạt trên Web, Node Sensor và CoreIOT. Tự động nhắc tắt `AUTO` nếu hệ thống đang ở chế độ tự động. |
| **Chuyển chế độ hoạt động** | *"Chuyển sang chế độ tự động"*, *"Bật auto"*, *"Chuyển sang thủ công"*, *"Tắt tự động"* | Chuyển đổi `auto_mode`, tự động khóa/mở khóa nút điều khiển tay trên Web và đồng bộ 2 chiều với CoreIOT. |
| **Cài đặt ngưỡng tự động** | *"Đặt ngưỡng nhiệt độ 30 độ"*, *"Chỉnh ngưỡng độ ẩm đất 45 phần trăm"* | Cập nhật `temp_threshold` (`0–50 °C`) hoặc `soil_threshold` (`0–100 %`) đồng bộ 2 chiều giữa Web, CoreIOT và Node Sensor. |
| **Hỏi đáp thông số cảm biến** | *"Nhiệt độ bao nhiêu?"*, *"Độ ẩm bao nhiêu?"*, *"Độ ẩm đất bao nhiêu?"*, *"Ánh sáng bao nhiêu?"* | Đọc giá trị cảm biến thời gian thực kèm đánh giá mức độ **An toàn**, **Cảnh báo** hoặc **Nguy hiểm** dựa trên ngưỡng hiện hành. |

---

## 5. Cơ chế tự động hóa & an toàn tại biên
* **Vùng trễ (Hysteresis):** Quạt bật khi `T > T_ngưỡng` và chỉ tắt khi `T ≤ T_ngưỡng - 1 °C`; bơm bật khi `Soil < S_ngưỡng` và chỉ tắt khi `Soil ≥ S_ngưỡng + 3%`, tránh đóng/ngắt relay liên tục.
* **Khóa liên động (`AUTO/MANUAL`):** Khi `AUTO` đang bật, mọi lệnh bật/tắt tay từ Web, Voice và CoreIOT RPC đều bị từ chối để tránh xung đột.
* **Chống tràn & chống chạy khô:** Máy bơm tự ngắt sau **10 giây** (`MAX_PUMP_ON_MS`), bật cờ `SAFETY_PUMP_TIMEOUT` (`0x04`) và gài chốt `pump_timeout_latched` ngăn `AUTO` tự bơm lại cho tới khi độ ẩm phục hồi hoặc chuyển chế độ; thời gian nghỉ tối thiểu giữa 2 lần bơm tự động là **60 giây**.
* **Bảo vệ mất tín hiệu cảm biến:** Khi cảm biến nhiệt độ hoặc độ ẩm đất lỗi hoặc quá hạn **15 giây** (`CONTROL_STALE_MS`), hệ thống bật cờ `SAFETY_TEMP_INVALID` / `SAFETY_SOIL_INVALID` và tự ngắt thiết bị phụ thuộc tương ứng.

---

## 6. Tài liệu tham khảo & Nguồn kế thừa
1. **CoreIOT / ThingsBoard Documentation** – *MQTT Device API Reference, Rule Engine & Dashboard Widgets*: [https://thingsboard.io/docs/](https://thingsboard.io/docs/)
2. **Espressif Systems** – *ESP-NOW Wireless Communication Protocol & ESP32-S3 Technical Reference Manual*: [https://docs.espressif.com/](https://docs.espressif.com/)
3. **NiceGUI Framework** – *Python Web-based User Interface Documentation*: [https://nicegui.io/documentation](https://nicegui.io/documentation)
4. **MDN Web Docs** – *Web Speech API (`SpeechRecognition` & `SpeechSynthesis`)*: [https://developer.mozilla.org/en-US/docs/Web/API/Web_Speech_API](https://developer.mozilla.org/en-US/docs/Web/API/Web_Speech_API)
5. **Tài liệu hướng dẫn thực hành môn IoT (CO3037)** – Khoa Khoa học và Kỹ thuật Máy tính, Trường Đại học Bách Khoa – ĐHQG-HCM.