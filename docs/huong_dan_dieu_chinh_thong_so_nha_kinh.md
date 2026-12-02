# Hướng dẫn Tùy chỉnh Ngưỡng Chăm sóc Cây (Nhà kính IoT)

Tài liệu này giúp bạn tự điều chỉnh các thông số ánh sáng, độ ẩm đất và nhiệt độ của hệ thống sao cho phù hợp nhất với loại cây bạn đang trồng, **không cần kiến thức lập trình chuyên sâu**.

---

## Phần 1: Bảng thông số chuẩn theo từng loại cây

Dưới đây là mức môi trường lý tưởng để cây phát triển tốt. Bạn hãy xem mình đang trồng nhóm cây nào để lấy thông số áp dụng vào Phần 2:

| Thông số | Rau ăn lá (Xà lách, Cải, Rau thơm...) | Sen đá / Xương rồng (Succulents) | Cây bụi họ Berry (Dâu tây, Việt quất...) |
| :--- | :--- | :--- | :--- |
| **Ánh sáng tối đa (`LIGHT_MAX_LUX`)** | `5.000 – 15.000` Lux | `15.000 – 30.000` Lux | `20.000 – 40.000` Lux |
| **Độ ẩm đất lý tưởng (`Soil %`)** | `40% – 65%` | `15% – 40%` *(cần khô ráo, dễ úng)* | `45% – 70%` *(cần ẩm đều)* |
| **Nhiệt độ lý tưởng (`DHT20`)** | `20°C – 28°C` | `18°C – 28°C` | `15°C – 25°C` *(ưa mát)* |
| **Độ ẩm không khí** | `60% – 75%` | `40% – 60%` | `60% – 75%` |

---

## Phần 2: Hướng dẫn chi tiết cách chỉnh sửa thông số

Để thay đổi chế độ chăm sóc, bạn chỉ cần mở đúng **2 file** dưới đây trong thư mục dự án, sửa các con số theo hướng dẫn rồi nạp lại vào mạch.

### Bước 1: Chỉnh ngưỡng Ánh sáng (và mốc Cảm biến đất nếu cần)
1. Trong cây thư mục bên trái, mở file: **`include/config.h`**
2. Tìm đến dòng `#define LIGHT_MAX_LUX` và thay đổi con số ở cuối dòng theo loại cây bạn chọn:
   ```cpp
   // Ví dụ: Đang đặt cho Rau ăn lá là 15000. 
   // Nếu trồng Sen đá sửa thành 25000. Nếu trồng Berry sửa thành 30000.
   #define LIGHT_MAX_LUX         15000
   ```
3. *(Tùy chọn - Chỉ chỉnh nếu thấy % độ ẩm đất báo chưa sát thực tế)*: Tìm 2 dòng dưới đây trong cùng file `include/config.h`:
   ```cpp
   #define SOIL_DRY_VALUE        3500  // Mốc 0% (lúc đất khô hoàn toàn)
   #define SOIL_WET_VALUE        1500  // Mốc 100% (lúc đất ướt sũng)
   ```
   * **Lưu ý:** Nếu đất đã khô mà màn hình vẫn báo `20% - 30%`, bạn giảm số `3500` xuống (ví dụ `3200`).

---

### Bước 2: Chỉnh ngưỡng Bật/Tắt Máy bơm và Quạt
1. Trong cây thư mục bên trái, mở file: **`src/actuator.cpp`**
2. Tìm đến đoạn code kiểm tra điều kiện `soil_percent` (độ ẩm đất) và `temp` (nhiệt độ) để điều khiển máy bơm/đèn giao thông và quạt.
3. Bạn chỉ cần **thay đổi các con số phần trăm (`%`) và nhiệt độ (`°C`)** theo đúng nhóm cây của mình:

#### Mẫu 1: Dành cho Rau ăn lá / Cây họ Berry (Ưa ẩm, ưa mát)
* **Máy bơm:**
  * Dưới **`40%`**: Bật bơm mạnh (Đèn Đỏ - `Level:2`).
  * Từ **`40%` đến `55%`**: Bật bơm nhẹ / giữ ẩm (Đèn Vàng - `Level:1`).
  * Trên **`55%`**: Tắt bơm (Đèn Xanh - `Level:0`).
* **Quạt làm mát:**
  * Nên đặt bật quạt khi `temp > 27.0` (đối với Berry) hoặc `temp > 30.0` (đối với Rau ăn lá).

#### Mẫu 2: Dành cho Sen đá / Xương rồng (Sợ úng, cần khô thoáng)
* **Máy bơm:**
  * Dưới **`15%`**: Bật bơm mạnh (Đèn Đỏ - `Level:2`).
  * Từ **`15%` đến `30%`**: Bật bơm nhẹ (Đèn Vàng - `Level:1`).
  * Trên **`30%`**: Tắt bơm hoàn toàn để tránh thối rễ (Đèn Xanh - `Level:0`).
* **Quạt làm mát:**
  * Đặt bật quạt khi `temp > 30.0` để giúp không khí đối lưu, tránh hầm nóng.

---

### Bước 3: Lưu và Nạp lại vào mạch
Sau khi sửa xong các con số ở Bước 1 và Bước 2:
1. Nhấn **`Ctrl + S`** ở cả 2 file vừa sửa để lưu lại.
2. Cắm cáp USB từ máy tính vào bo mạch Yolo UNO.
3. Bấm nút **Upload (biểu tượng mũi tên chỉ sang phải `->`)** ở thanh công cụ dưới cùng của VS Code / PlatformIO và đợi khoảng 15–30 giây cho đến khi báo `SUCCESS`.

Từ lúc này, hệ thống nhà kính sẽ tự động chạy theo đúng ngưỡng mới bạn vừa cài đặt!