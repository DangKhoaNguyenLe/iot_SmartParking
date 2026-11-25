# ĐỒ ÁN IOT: HỆ THỐNG BÃI ĐỖ XE MINI THÔNG MINH
> **Môn học:** Internet of Things (IoT)  
> **Nhóm thực hiện:** Nhóm 19 - Đề tài 13  
> **Giảng viên hướng dẫn:** ThS. Võ Hoàng Hải  

---

## 📌 1. Tổng Quan Dự Án

Hệ thống **Bãi Đỗ Xe Mini Thông Minh (Smart Mini Parking System)** là giải pháp tự động hóa quy trình quản lý bãi đỗ xe theo mô hình kiến trúc chuẩn **4 tầng IoT**. Hệ thống giải quyết bài toán kiểm soát xe ra/vào, giám sát tình trạng chỗ trống theo thời gian thực, tự động đóng/mở thanh chắn Barie, cảnh báo bãi đầy và cung cấp giao diện điều khiển, thống kê từ xa qua Internet.

### Các Tính Năng Nổi Bật:
- **Tự động nhận diện xe vào bãi**: Cảm biến siêu âm phát hiện khoảng cách xe tới cổng và nút nhấn 1-click để mở Barie vào.
- **Quy trình rời bãi 1-click**: Nút nhấn rời bãi mở Barie và tự động giải phóng ô đỗ tương ứng.
- **Giám sát từng ô đỗ thời gian thực**: Mô phỏng 3 ô đỗ xe với đèn LED báo hiệu trạng thái (Đỏ: Có xe / Tắt: Trống) và màn hình LCD 16x2 hiển thị tại chỗ.
- **Giao tiếp hai chiều qua MQTT**: Dữ liệu cảm biến được đóng gói JSON gửi lên Cloud Broker và nhận lệnh điều khiển Barie từ xa.
- **Trung gian xử lý sự kiện (Node-RED Middleware)**:
  - Tự động thống kê số lượt xe vào / xe ra và lưu trữ vào file lịch sử CSV.
  - Cảnh báo bãi đầy quá thời gian quy định (Rule: bãi đầy > 30s).
  - Giám sát tín hiệu sống (Heartbeat / Watchdog) của thiết bị.
- **Web Dashboard trực quan**: Giao diện người dùng thời gian thực (Gauge đo chỗ trống, đèn báo từng ô, nút bấm mở cổng khẩn cấp, thẻ thống kê).

---

## 🏗️ 2. Kiến Trúc Hệ Thống 4 Tầng IoT

```mermaid
flowchart TD
    subgraph T4["TẦNG 4: ỨNG DỤNG (Application)"]
        UI["Web Dashboard (Node-RED Dashboard)\nhttp://localhost:1880/ui\n- Gauge chỗ trống, LED ô đỗ\n- Nút điều khiển Barie khẩn cấp\n- Thẻ đếm lượt xe Vào / Ra"]
    end

    subgraph T3["TẦNG 3: TRUNG GIAN & DỊCH VỤ (Middleware)"]
        NR["Node-RED Engine (Port 1880)\n- Quy tắc 1: Đếm xe & Ghi logs/parking_log.csv\n- Quy tắc 2: Cảnh báo bãi đầy > 30s\n- Giám sát Heartbeat (Mất kết nối > 10s)\n- Xác thực lệnh điều khiển 2 lớp (Fail-safe)"]
    end

    subgraph T2["TẦNG 2: MẠNG & TRUYỀN DẪN (Network)"]
        MQTT["MQTT Broker: broker.hivemq.com (Port 1883)\nTopics:\n- huit/nhom19/parking/status (Telemetry)\n- huit/nhom19/parking/gate/status (Trạng thái Barie)\n- huit/nhom19/parking/gate/command (Lệnh điều khiển)\n- huit/nhom19/parking/online (LWT & Heartbeat)"]
    end

    subgraph T1["TẦNG 1: THIẾT BỊ & CẢM BIẾN (Sensing & Actuators)"]
        ESP32["ESP32 DevKit (PlatformIO / Wokwi Simulator)\n- 3 Ô đỗ: Slide Switch (GPIO 12, 14, 27) + LED đỏ (GPIO 26, 32, 33)\n- Cổng vào: HC-SR04 (Trig: 5, Echo: 18) + Nút xe vào (GPIO 23)\n- Cổng ra: Nút xe ra (GPIO 19)\n- Chấp hành: SG90 Servo Barie (GPIO 15) + Buzzer còi (GPIO 25)\n- Hiển thị tại chỗ: LCD 16x2 I2C (SDA: 21, SCL: 22)"]
    end

    T1 <-->|WiFi / MQTT JSON| T2
    T2 <-->|MQTT In / MQTT Out| T3
    T3 <-->|Websocket / Angular Material| T4
```

---

## 📁 3. Cấu Trúc Thư Mục Dự Án

```text
iot_SmartParking/
├── .pio/                         # Thư mục build tự động của PlatformIO
├── .vscode/                      # Cấu hình IDE VS Code & tiện ích Wokwi
│   └── settings.json
├── include/                      # CÁC FILE HEADER KHAI BÁO MODULE (C++)
│   ├── config.h                  # Khai báo cấu hình chân GPIO, hằng số thời gian, thông số WiFi/MQTT
│   ├── gate_controller.h         # Khai báo hàm điều khiển Barie, cảm biến siêu âm, nút Vào / Ra
│   ├── network_mqtt.h            # Khai báo hàm kết nối WiFi, MQTT và xử lý gửi/nhận gói tin
│   └── parking_manager.h         # Khai báo quản lý 3 ô đỗ xe, màn hình LCD 16x2 và còi Buzzer
├── src/                          # CÁC FILE SOURCE CODE THỰC THI (C++)
│   ├── gate_controller.cpp       # Logic đóng/mở Barie (Servo FSM non-blocking), chống dội nút bấm
│   ├── network_mqtt.cpp          # Xử lý Publish JSON telemetry, Reconnect và Subscribe lệnh
│   ├── parking_manager.cpp       # Đọc trạng thái switch/nút, cập nhật LED ô xe, điều khiển LCD
│   └── main.cpp                  # Điểm khởi động hệ thống (setup & loop nhẹ nhàng, không delay)
├── nodered/                      # TOÀN BỘ MÃ NGUỒN TẦNG 3 & TẦNG 4 (NODE-RED)
│   ├── flows.json                # Nơi chứa toàn bộ Flow logic, quy tắc xử lý và giao diện Dashboard
│   ├── package.json              # Khai báo thư viện cài đặt thêm (node-red-dashboard, node-red-contrib-ui-led)
│   └── settings.js               # File cấu hình máy chủ Node-RED (port 1880, thư mục logs, bảo mật)
├── logs/                         # DỮ LIỆU ĐƯỢC GHI TỪ TẦNG 3
│   └── parking_log.csv           # File CSV ghi lịch sử từng lượt xe vào/ra kèm mốc thời gian
├── diagram.json                  # Sơ đồ đấu nối dây và linh kiện mô phỏng Wokwi
├── wokwi.toml                    # File liên kết giữa mô phỏng Wokwi và firmware ESP32
├── platformio.ini                # Cấu hình nạp chip ESP32 và khai báo thư viện Arduino
├── README.md                     # Tài liệu hướng dẫn và tổng quan đồ án
└── HuongDan_ThucHien_BaiDoXeMini.md # Hướng dẫn chi tiết các bước thực hiện
```

---

## ⚙️ 4. Bảng Phân Bổ Chân Phần Cứng (ESP32 Pinout)

| Linh Kiện | Chân ESP32 | Chức Năng |
| :--- | :--- | :--- |
| **HC-SR04** | `GPIO 5` (TRIG), `GPIO 18` (ECHO) | Đo khoảng cách phát hiện xe đến cổng |
| **Nút bấm Xe Vào** | `GPIO 23` | Nhấn nút để kích hoạt xe vào bãi (Mở Barie) |
| **Nút bấm Xe Ra** | `GPIO 19` | Nhấn nút để kích hoạt xe ra bãi (Mở Barie + Nhả ô đỗ) |
| **Servo SG90** | `GPIO 15` (PWM) | Thanh chắn Barie (0°: Đóng, 90°: Mở) |
| **Buzzer** | `GPIO 25` | Phát còi cảnh báo khi bãi đầy hoặc xác nhận thao tác |
| **LCD 16x2 I2C** | `GPIO 21` (SDA), `GPIO 22` (SCL) | Hiển thị số chỗ trống và thông báo tại chỗ |
| **Ô đỗ số 1** | Switch: `GPIO 12` \| LED: `GPIO 26` | Cảm biến vị trí ô 1 & Đèn trạng thái |
| **Ô đỗ số 2** | Switch: `GPIO 14` \| LED: `GPIO 32` | Cảm biến vị trí ô 2 & Đèn trạng thái |
| **Ô đỗ số 3** | Switch: `GPIO 27` \| LED: `GPIO 33` | Cảm biến vị trí ô 3 & Đèn trạng thái |

---

## 🚀 5. Hướng Dẫn Cài Đặt Và Vận Hành

### Bước 1: Khởi động Tầng 3 & 4 (Node-RED)
1. Mở Terminal tại thư mục gốc dự án:
   ```bash
   node-red -u nodered
   ```
2. Mở trình duyệt Web:
   - **Giao diện lập trình (Flows):** [http://localhost:1880](http://localhost:1880)
   - **Giao diện Dashboard giám sát:** [http://localhost:1880/ui](http://localhost:1880/ui)

### Bước 2: Biên dịch và chạy mô phỏng Firmware (ESP32)
1. Cài đặt tiện ích mở rộng **Wokwi Simulator** và **PlatformIO IDE** trên VS Code.
2. Biên dịch firmware:
   ```bash
   pio run
   ```
3. Mở file [diagram.json](file:///D:/IOT/DoAn/iot_SmartParking/diagram.json) và bấm nút **Play (▶)** (hoặc phím tắt `F1` $\rightarrow$ gõ `Wokwi: Start Simulator`).

---

## 🔄 6. Kịch Bản Kiểm Thử Hệ Thống (Testing Demo)

1. **Quy trình Xe Vào**:
   - Nhấn nút xanh lá (`btn_car` - GPIO 23) hoặc đưa khoảng cách siêu âm < 10cm.
   - **Kết quả:** Còi kêu bíp, Barie mở 90°, LCD báo *"XIN MOI VAO"*, sau 3 giây Barie tự đóng lại. Trên Dashboard, số chỗ trống giảm đi, thẻ *Lượt xe vào* tăng 1.
2. **Quy trình Xe Ra**:
   - Nhấn nút vàng (`btn_exit` - GPIO 19).
   - **Kết quả:** Barie mở 90°, 1 ô đỗ đang có xe sẽ tự động tắt đèn LED và giải phóng chỗ đỗ. Trên Dashboard, số ô trống tăng lên, thẻ *Lượt xe ra* tăng 1 và một dòng lịch sử mới được ghi vào [logs/parking_log.csv](file:///D:/IOT/DoAn/iot_SmartParking/logs/parking_log.csv).
3. **Quy trình Bãi Xe Đầy**:
   - Khi cả 3 ô đều có xe (`free = 0`): Màn hình LCD báo *"BAI XE DA DAY"*.
   - Nhấn nút xe vào: Còi kêu cảnh báo liên tục, Barie từ chối mở.
   - Nếu bãi đầy liên tục quá 30 giây: Node-RED kích hoạt cảnh báo Toast màu đỏ trên Dashboard và gửi thông điệp cảnh báo lên hệ thống.
4. **Điều Khiển Khẩn Cấp Từ Xa**:
   - Nhấp nút "MỞ BARIE TỪ XA" trên Web Dashboard. Barie trên mô phỏng ESP32 lập tức mở ra theo thời gian thực.
