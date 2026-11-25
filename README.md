# ĐỒ ÁN IOT: HỆ THỐNG BÃI ĐỖ XE MINI THÔNG MINH (KIẾN TRÚC V2)
> **Môn học:** Internet of Things (IoT)  
> **Nhóm thực hiện:** Nhóm 19 - Đề tài 13  
> **Giảng viên hướng dẫn:** ThS. Võ Hoàng Hải  

---

## 📌 1. Tổng Quan Dự Án & Điểm Nâng Cấp Kiến Trúc (v2)

Hệ thống **Bãi Đỗ Xe Mini Thông Minh (Smart Mini Parking System)** được thiết kế theo mô hình kiến trúc chuẩn **4 tầng IoT**, tuân thủ nguyên tắc **Event-Driven (Hướng sự kiện)**, **Per-Entity Topic (Topic phân cấp theo từng thực thể)** và **Scalable N-Slots (Mở rộng N ô đỗ chỉ bằng cấu hình)**.

### Các Đặc Điểm Kiến Trúc Nổi Bật:
- **Chỉ cập nhật đúng ô đỗ thay đổi (Per-Slot Delta Update)**: Mỗi ô đỗ có một topic riêng `.../slot/{id}/state` (Retained, QoS 1) và chỉ truyền tin khi cảm biến tại ô đó đổi trạng thái. Kích thước gói tin cố định (~45 byte) bất kể bãi mở rộng lên hàng trăm ô.
- **Cảm biến là nguồn sự thật duy nhất (Single Source of Truth)**: Trạng thái từng ô đỗ được đọc trực tiếp từ mức logic thật của cảm biến tại ô (có chống dội 300ms). Cổng Barie chỉ kiểm soát lưu lượng vào/ra và theo dõi số xe đang di chuyển vào bãi (`pending`), tuyệt đối không tự bịa trạng thái ô đỗ.
- **Mở rộng N ô đỗ không cần sửa logic**: Quản lý ô bằng mảng `SLOT_SENSOR_PINS[]` trên ESP32 và giao diện `ui_template` tự sinh lưới ô đỗ động qua wildcard `+/slot/+/state` trên Node-RED.
- **Đếm lượt xe theo sự kiện tường minh (`ENTRY` / `EXIT`, QoS 1) có bộ đệm Offline & Khử trùng lặp**: Mỗi sự kiện đều có định danh duy nhất `id = "<bootId>-<seq>"` để Node-RED khử trùng lặp khi QoS 1 gửi lặp, đồng thời ESP32 có **Ring Buffer 16 sự kiện** lưu tạm khi rớt mạng và tự động xả (flush) khi có mạng trở lại.
- **Cơ chế chống kẹp xe tại cổng Barie (Anti-pinch)**: Khi Barie đang mở, nếu cảm biến siêu âm vẫn phát hiện xe nằm dưới thanh chắn (`carAtGate == true`), hệ thống tự động gia hạn thời gian mở cổng, tuyệt đối không hạ Barie xuống đè vào xe.
- **Đa nhiệm 2 nhân FreeRTOS (Zero-blocking Loop)**: Tác vụ mạng Wi-Fi/MQTT (`netWorkerTask`) được ghim riêng sang **Core 0**, trong khi **Core 1** chuyên xử lý cảm biến, siêu âm và Servo Barie $\rightarrow$ việc kết nối lại MQTT hoặc bắt tay TLS không bao giờ làm khựng điều khiển tại chỗ.
- **Điều khiển từ xa có mã định danh `reqId`, khóa `token` & xác nhận `ACK`**: Mọi lệnh từ Dashboard (`ENTRY`, `EXIT`, `CLOSE`) đều đính kèm `reqId` và `token` xác thực (`CMD_AUTH_TOKEN`), kiểm tra chống giả mạo trên ESP32 và trả kết quả (`OK`, `DENIED_FULL`, `BUSY`, `UNAUTHORIZED`) về `/gate/cmd/ack`.
- **Chế độ Demo & Bảo mật TLS (Port 8883)**: Mặc định bản mô phỏng Wokwi đặt `MQTT_USE_TLS = 0` trong `include/secrets.h` (kết nối `broker.hivemq.com:1883` kèm `CMD_AUTH_TOKEN`) để giảng viên có thể chạy thử ngay; khi triển khai thực tế chỉ cần bật `MQTT_USE_TLS = 1` để kết nối TLS 8883.

---

## 🏗️ 2. Kiến Trúc Hệ Thống 4 Tầng IoT

```mermaid
flowchart TD
    subgraph T4["TẦNG 4: ỨNG DỤNG (Application)"]
        UI["Web Dashboard (Node-RED Dashboard)\nhttp://localhost:1880/ui\n- Sơ đồ bãi tự động co giãn theo N ô (Delta render)\n- Gauge chỗ trống khả dụng (tự cập nhật max = total)\n- Điều khiển Barie (CHO XE VÀO / RA / ĐÓNG) có phản hồi ACK\n- Thống kê lượt xe Vào / Ra & Telemetry thiết bị"]
    end

    subgraph T3["TẦNG 3: TRUNG GIAN & DỊCH VỤ (Middleware)"]
        NR["Node-RED Engine (Port 1880)\n- Quản lý bản đồ trạng thái ô đỗ (localfilesystem context)\n- Rule 1: Đếm sự kiện ENTRY/EXIT thật & Ghi logs/parking_events.csv\n- Rule 2: Timer cảnh báo bãi đầy liên tục > 30s\n- Giám sát Heartbeat (Watchdog 30s) & đối chiếu lệnh ACK (Timeout 5s)"]
    end

    subgraph T2["TẦNG 2: MẠNG & TRUYỀN DẪN (Network)"]
        MQTT["MQTT Broker (HiveMQ / Mosquitto - Port 1883 / TLS 8883)\nGốc topic: huit/nhom19/parking/{lotId}\n- /slot/{id}/state (QoS 1, Retained - Chỉ gửi khi ô đổi)\n- /summary (QoS 1, Retained - Tổng quan chỗ trống & pending)\n- /gate/state (QoS 1, Retained - Trạng thái Barie)\n- /event (QoS 1 - Sự kiện ENTRY / EXIT / DENIED_FULL)\n- /gate/cmd & /gate/cmd/ack (QoS 1 - Lệnh & Phản hồi ACK)\n- /heartbeat & /online (Watchdog & LWT)"]
    end

    subgraph T1["TẦNG 1: THIẾT BỊ & CẢM BIẾN (Sensing & Actuators)"]
        ESP32["ESP32 DevKit (PlatformIO / Wokwi Simulator)\n- N Ô đỗ: Cảm biến/Switch (GPIO 12, 14, 27) + LED (GPIO 26, 32, 33)\n- Cổng vào: HC-SR04 đo bằng ngắt (Trig: 5, Echo: 18) + Nút vào (GPIO 23)\n- Cổng ra: Nút ra (GPIO 19)\n- Chấp hành: SG90 Servo Barie (GPIO 15) + Buzzer (GPIO 25)\n- Hiển thị tại chỗ: LCD 16x2 I2C (SDA: 21, SCL: 22)"]
    end

    T1 <-->|WiFi / MQTT QoS 1 JSON| T2
    T2 <-->|Wildcard Sub / Pub| T3
    T3 <-->|Websocket Delta / Snapshot| T4
```

---

## 📁 3. Cấu Trúc Thư Mục Dự Án

```text
iot_SmartParking/
├── include/                      # HEADER KHAI BÁO MODULE (C++ TÁCH BIỆT QUA CALLBACK)
│   ├── config.h                  # Cấu hình mảng chân GPIO N ô đỗ, hằng số thời gian, MQTT topics
│   ├── secrets.example.h         # Mẫu cấu hình MQTT Broker / TLS (sao chép thành secrets.h)
│   ├── slot_manager.h            # Quản lý mảng N cảm biến ô đỗ & LED chỉ thị (Single Source of Truth)
│   ├── gate_controller.h         # Máy trạng thái Barie, siêu âm dùng ngắt, bộ đếm xe đang vào (pending)
│   ├── display.h                 # Cập nhật từng vùng LCD 16x2 (không clear toàn màn hình) & Buzzer
│   └── network_mqtt.h            # Kết nối WiFi, NTP, MQTT QoS 1, LWT, Heartbeat và hàng đợi lệnh ACK
├── src/                          # SOURCE CODE THỰC THI (C++)
│   ├── slot_manager.cpp          # Đọc mức logic thật có debounce 300ms, chỉ báo callback khi ô đổi
│   ├── gate_controller.cpp       # Điều khiển Servo, chống dội nút bấm, ISR đo HC-SR04
│   ├── display.cpp               # Ghi đè từng ký tự ô đỗ trên LCD và còi bíp non-blocking
│   ├── network_mqtt.cpp          # Publish JSON theo sự kiện, khử trùng lặp reqId và gửi ACK
│   └── main.cpp                  # Nơi duy nhất kết nối các module bằng callback
├── nodered/                      # MÃ NGUỒN TẦNG 3 & TẦNG 4 (NODE-RED)
│   ├── flows.json                # Flow xử lý wildcard +/slot/+/state, sự kiện, ACK và Dashboard động
│   ├── package.json              # Khai báo thư viện (node-red-dashboard)
│   └── settings.js               # Cấu hình lưu trữ context bền vững (localfilesystem + memory)
├── logs/                         # DỮ LIỆU SỰ KIỆN GHI TỪ TẦNG 3
│   └── parking_events.csv        # Lịch sử sự kiện ENTRY / EXIT / DENIED_FULL kèm timestamp
├── demo/                         # GIAO DIỆN MÔ PHỎNG 3D MINH HỌA LUỒNG 4 TẦNG
│   ├── demo_3D.html
│   └── demo_animation.html
├── HuongDan_KhacPhuc_KienTruc.md # Tài liệu phân tích và hướng dẫn chi tiết kiến trúc v2
├── diagram.json                  # Sơ đồ mạch mô phỏng Wokwi
├── wokwi.toml                    # Cấu hình liên kết Wokwi & firmware
└── platformio.ini                # Cấu hình PlatformIO (sử dụng thư viện 256dpi/MQTT hỗ trợ QoS 1)
```

---

## 🚀 4. Hướng Dẫn Cài Đặt Và Vận Hành

### Bước 1: Khởi động Tầng 3 & 4 (Node-RED)
1. Mở Terminal tại thư mục gốc dự án:
   ```bash
   node-red -u nodered
   ```
2. Mở trình duyệt Web:
   - **Giao diện Flows:** `http://localhost:1880`
   - **Giao diện Dashboard:** `http://localhost:1880/ui`

### Bước 2: Biên dịch và chạy mô phỏng Firmware (ESP32)
1. Sao chép file mẫu cấu hình bảo mật (nếu chưa có `include/secrets.h`):
   ```bash
   cp include/secrets.example.h include/secrets.h
   ```
2. Biên dịch firmware:
   ```bash
   pio run
   ```
3. Mở file `diagram.json` trên VS Code và bấm **Play (▶)** để khởi chạy Wokwi Simulator.

### Bước 3: Cấu hình Cảnh báo Telegram Bot (Tùy chọn)
1. Mở `http://localhost:1880`, nhấp đúp vào node **"Telegram Bot: Định Dạng & Gửi Cảnh Báo"** ở cuối Flow.
2. Điền `BOT_TOKEN` (tạo từ `@BotFather`) và `CHAT_ID` (lấy từ `@userinfobot`) hoặc đặt biến môi trường `TELEGRAM_BOT_TOKEN` / `TELEGRAM_CHAT_ID`, sau đó bấm **Deploy**.

---

## 🔄 5. Kịch Bản Kiểm Thử Hệ Thống (Theo Kiến Trúc v2)

1. **Kiểm tra không gửi định kỳ cả bãi**:
   - Để hệ thống đứng yên: ESP32 chỉ gửi gói `/heartbeat` mỗi 5 giây, hoàn toàn không spam gói trạng thái toàn bãi mỗi 2 giây.
2. **Cập nhật độc lập từng ô đỗ**:
   - Gạt công tắc ô số 2 trên Wokwi sang vị trí có xe: ESP32 chỉ gửi đúng 1 gói `huit/nhom19/parking/lot1/slot/2/state` và 1 gói `/summary`. Trên Dashboard, chỉ ô số 2 đổi sang màu đỏ.
3. **Quy trình Xe Vào thực tế (Cổng + Cảm biến ô + Chống kẹp Anti-pinch)**:
   - Nhấn nút xanh (`Xe Den` - GPIO 23) hoặc kéo thanh trượt HC-SR04 < 100cm: Barie mở 90°, phát sự kiện `ENTRY` (kèm `id = <bootId>-<seq>`), số xe đang vào `pending = 1`, số chỗ khả dụng giảm 1. Nếu xe còn đứng dưới cổng (`HC-SR04 < 100cm`), Barie tự động giữ mở (Anti-pinch) cho tới khi xe qua khỏi cổng đủ 3 giây.
   - Gạt công tắc 1 ô trống sang có xe (mô phỏng xe đã chạy từ cổng vào đỗ tại ô): Cảm biến ô báo có xe, `pending` giảm về `0`.
4. **Quy trình Xe Ra thực tế**:
   - Gạt công tắc ô đang có xe về vị trí trống (xe rời khỏi ô đỗ) $\rightarrow$ Nhấn nút vàng (`Xe Ra` - GPIO 19): Barie mở 90°, phát sự kiện `EXIT`, tổng lượt xe ra tăng 1.
5. **Điều khiển từ xa có mã xác thực `token`, phản hồi `ACK` & Fail-safe**:
   - Khi cả 3 ô đã có xe (`available = 0`), bấm nút **"Mở cổng vào"** trên Web Dashboard: ESP32 từ chối mở cổng, phát còi bíp cảnh báo, trả gói ACK `DENIED_FULL` kèm thời gian phản hồi (ms) hiển thị ngay trên Dashboard (và gửi cảnh báo về Telegram), không làm sai lệch trạng thái của bất kỳ ô đỗ nào.

