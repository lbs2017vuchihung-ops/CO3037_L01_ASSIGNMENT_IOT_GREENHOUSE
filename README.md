# Hệ thống Giám sát và Điều khiển Khí hậu Nhà kính (Greenhouse Climate Monitoring & Control System)

Dự án Bài tập lớn môn học **Internet of Things (CO3037)** – Học kỳ 261 (Năm học 2025–2026)  
**Khoa Khoa học và Kỹ thuật Máy tính – Trường Đại học Bách Khoa, ĐHQG-HCM**  
**Giảng viên hướng dẫn:** TS. Lê Trọng Nhân

---

## 1. Tổng quan hệ thống
Hệ thống giám sát vi khí hậu và tự động hóa tưới tiêu, thông gió dành cho mô hình nhà kính nông nghiệp. Hệ thống kết hợp cảm biến đất chuẩn công nghiệp (**Modbus RS485**), truyền thông không dây nội bộ độ trễ thấp (**ESP-NOW**), **Webserver nhúng** trên mạch **ESP32-S3 (YoloUNO)**, **IoT Gateway trên PC (Python)** tích hợp giao diện điều khiển trực quan (**NiceGUI**) cùng trợ lý **điều khiển – hỏi đáp bằng giọng nói tiếng Việt**, và đồng bộ 2 chiều theo thời gian thực với nền tảng đám mây **CoreIOT**.

### Bảng ánh xạ các yếu tố công nghệ hiện thực
| Mã CN | Yếu tố công nghệ | Thành phần / File đảm nhiệm | Điểm đăng ký |
| :---: | :--- | :--- | :---: |
| **T02** | Cảm biến sử dụng giao tiếp **Modbus RS485** (đo độ ẩm đất & NPK) | `firmware/node_sensor` (ESP32) | 1.0 |
| **T06** | Giao tiếp không dây nội bộ sử dụng **ESP-NOW** | `node_sensor` $\leftrightarrow$ `node_center` | 1.5 |
| **T07** | **Webserver trên thiết bị** (tự hiện thực – hiển thị, điều khiển local qua LAN) | `firmware/node_center` (ESP32-S3 YoloUNO) | 1.0 |
| **T08** | **IoT Gateway hiện thực trên PC**: tổng hợp dữ liệu, gửi lên CoreIOT, nhận lệnh từ CoreIOT và phân phối cho thiết bị local | `gateway/main.py`, `serial_reader.py`, `mqtt_client.py` | 1.0 |
| **T10** | **Giao diện giám sát – điều khiển** trên IoT Gateway local | `gateway/ui/dashboard_ui.py`, `login_ui.py`, `landing_ui.py` | 1.0 |
| **T11** | Sử dụng template để phát triển ứng dụng, thiết kế **Dashboard**, giám sát và điều khiển từ xa | CoreIOT Dashboard (`Smart Greenhouse`) | 1.0 |
| **T12** | Sử dụng **RuleChain** để phát triển tính năng thông minh (tự động bơm/quạt & đồng bộ thuộc tính) | CoreIOT (`Greenhouse_RuleChain`) | 1.0 |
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
├── firmware/                           # Mã nguồn vi điều khiển viết trên PlatformIO (C/C++)
│   ├── node_center/                    # Node Trung tâm & Chấp hành (Mạch ESP32-S3 YoloUNO)
│   │   ├── include/                    # File cấu hình chân GPIO, MAC ESP-NOW, giao diện Web nhúng (T07)
│   │   ├── src/                        # Firmware nhận ESP-NOW, chạy Webserver LAN, điều khiển Relay & Serial
│   │   └── platformio.ini              # Cấu hình biên dịch PlatformIO cho ESP32-S3 YoloUNO
│   └── node_sensor/                    # Node Cảm biến tại luống cây (Mạch ESP32)
│       ├── src/
│       │   └── soil_sensor.cpp         # Đọc cảm biến Modbus RS485 (T02) và gửi gói tin ESP-NOW (T06)
│       └── platformio.ini              # Cấu hình biên dịch PlatformIO cho Node Sensor
├── gateway/                            # Mã nguồn IoT Gateway chạy trên PC (Python)
│   ├── services/                       # Các module xử lý lõi của Gateway
│   │   ├── database.py                 # Lưu trữ lịch sử dữ liệu cảm biến cục bộ (SQLite)
│   │   ├── mqtt_client.py              # Kết nối MQTT 2 chiều với server CoreIOT (T08)
│   │   ├── serial_reader.py            # Giao tiếp UART/Serial với Node Center
│   │   ├── voice_nlu.py                # Bộ phân tích ngôn ngữ tự nhiên tiếng Việt (N02)
│   │   └── ai_detector.py              # Module mở rộng xử lý thị giác máy tính
│   ├── ui/                             # Giao diện Web Dashboard cục bộ trên PC (T10)
│   │   ├── landing_ui.py               # Trang giới thiệu hệ thống
│   │   ├── login_ui.py                 # Trang đăng nhập quản trị trạm Gateway
│   │   └── dashboard_ui.py             # Trang giám sát thông số, biểu đồ, điều khiển & giọng nói
│   ├── config.example.yaml             # File cấu hình mẫu (Cổng COM, MQTT Host, Access Token)
│   ├── main.py                         # Chương trình chính điều phối Gateway
│   └── requirements.txt                # Danh sách thư viện Python cần cài đặt
├── .gitignore                          # Loại trừ file cấu hình bảo mật (config.yaml), .venv, database cục bộ
└── README.md                           # Tài liệu mô tả kiến trúc và hướng dẫn vận hành
```

---

## 3. Hướng dẫn cài đặt, cấu hình và chạy hệ thống

### Bước 1: Nạp Firmware cho vi điều khiển (PlatformIO)
1. Cài đặt **Visual Studio Code** kèm tiện ích mở rộng **PlatformIO IDE**.
2. Mở thư mục `firmware/node_sensor`, kiểm tra cấu hình chân RS485 và địa chỉ MAC của `node_center`, sau đó nhấn **Build** và **Upload** lên mạch ESP32 cảm biến.
3. Mở thư mục `firmware/node_center`, kết nối mạch **ESP32-S3 YoloUNO** qua cáp USB, nhấn **Build** và **Upload**. Ghi nhận cổng **COM** của `node_center` (ví dụ: `COM13`).

### Bước 2: Cài đặt và cấu hình IoT Gateway trên PC
1. Mở Terminal tại thư mục gốc `CO3037_L01_ASSIGNMENT_IOT_GREENHOUSE`, tạo và kích hoạt môi trường ảo Python:
   ```bash
   python -m venv .venv
   # Trên Windows (PowerShell):
   .\.venv\Scripts\Activate.ps1
   ```
2. Cài đặt các thư viện cần thiết:
   ```bash
   pip install -r gateway/requirements.txt
   ```
3. Tạo file cấu hình từ file mẫu:
   ```bash
   copy gateway\config.example.yaml gateway\config.yaml
   ```
4. Mở `gateway/config.yaml` và cập nhật thông số thực tế của hệ thống:
   * `serial.port`: Cổng COM kết nối với `node_center` (ví dụ: `"COM13"`, baudrate `115200`).
   * `coreiot.host`: `"app.coreiot.io"` (cổng `1883`).
   * `coreiot.access_token`: Access Token của thiết bị `Greenhouse_Gateway` trên CoreIOT.

### Bước 3: Thiết lập nền tảng CoreIOT (T11, T12, T13)
1. Trên **`app.coreiot.io`**, tạo thiết bị `Greenhouse_Gateway` và mở Dashboard **`Smart Greenhouse`** với các widget điều khiển sử dụng **Shared Attributes**:
   * Switch `Auto Mode` $\rightarrow$ key `auto_mode`
   * Slider `Temperature Threshold` (`0–50 °C`) $\rightarrow$ key `temp_threshold`
   * Slider `Soil Moisture Threshold` (`0–100 %`) $\rightarrow$ key `soil_threshold`
2. Trong **Rule chains** $\rightarrow$ **`Greenhouse_RuleChain`**, đảm bảo nhánh `Post attributes` từ `Message Type Switch` được nối tới node **Save Attributes** (`Sync_Web_To_Shared`, scope: `Shared attributes`) để đồng bộ tức thì các thay đổi từ Web Dashboard và Giọng nói lên giao diện CoreIOT.

### Bước 4: Khởi chạy hệ thống
1. Chạy chương trình Gateway:
   ```bash
   python gateway/main.py
   ```
2. Mở trình duyệt **Google Chrome** hoặc **Microsoft Edge**, truy cập địa chỉ:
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
| **Bật / Tắt thiết bị** *(chế độ `MANUAL`)* | *"Bật máy bơm"*, *"Tắt máy bơm"*, *"Tưới nước"*, *"Bật quạt"*, *"Tắt quạt thông gió"* | Đóng/ngắt Relay bơm và quạt trên Web, Node Center và CoreIOT. Tự động nhắc tắt `AUTO` nếu hệ thống đang ở chế độ tự động. |
| **Chuyển chế độ hoạt động** | *"Chuyển sang chế độ tự động"*, *"Bật auto"*, *"Chuyển sang thủ công"*, *"Tắt tự động"* | Chuyển đổi `auto_mode`, tự động khóa/mở khóa nút điều khiển tay trên Web và đồng bộ 2 chiều với CoreIOT. |
| **Cài đặt ngưỡng tự động** | *"Đặt ngưỡng nhiệt độ 30 độ"*, *"Chỉnh ngưỡng độ ẩm đất 45 phần trăm"* | Cập nhật `temp_threshold` (`0–50 °C`) hoặc `soil_threshold` (`0–100 %`) đồng bộ 2 chiều giữa Web, CoreIOT và Node Center. |
| **Hỏi đáp thông số cảm biến** | *"Nhiệt độ bao nhiêu?"*, *"Độ ẩm bao nhiêu?"*, *"Độ ẩm đất bao nhiêu?"*, *"Ánh sáng bao nhiêu?"* | Đọc giá trị cảm biến thời gian thực kèm đánh giá mức độ **An toàn**, **Cảnh báo** hoặc **Nguy hiểm** dựa trên ngưỡng hiện hành. |

---

## 5. Tài liệu tham khảo & Nguồn kế thừa
1. **CoreIOT / ThingsBoard Documentation** – *MQTT Device API Reference, Rule Engine & Dashboard Widgets*: https://thingsboard.io/docs/
2. **Espressif Systems** – *ESP-NOW Wireless Communication Protocol & ESP32-S3 Technical Reference Manual*: https://docs.espressif.com/
3. **NiceGUI Framework** – *Python Web-based User Interface Documentation*: https://nicegui.io/documentation
4. **MDN Web Docs** – *Web Speech API (`SpeechRecognition` & `SpeechSynthesis`)*: https://developer.mozilla.org/en-US/docs/Web/API/Web_Speech_API
5. **Tài liệu hướng dẫn thực hành môn IoT (CO3037)** – Bộ môn Kỹ thuật Máy tính, Trường Đại học Bách Khoa – ĐHQG-HCM.