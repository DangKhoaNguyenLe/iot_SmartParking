# 🅿️ Hệ Thống Bãi Đỗ Xe Mini Thông Minh (IoT Smart Parking)

![Platform](https://img.shields.io/badge/Hardware-ESP32%20DevKit%20V1-00979D?style=flat-square&logo=espressif&logoColor=white)
![Framework](https://img.shields.io/badge/Firmware-PlatformIO%20%2F%20Arduino%20FreeRTOS-FF7F00?style=flat-square&logo=platformio&logoColor=white)
![Protocol](https://img.shields.io/badge/Protocol-MQTT%20(HiveMQ%20%2F%20TLS)-660066?style=flat-square&logo=eclipse-mosquitto&logoColor=white)
![Middleware](https://img.shields.io/badge/Middleware-Node--RED%20Dashboard-8F0000?style=flat-square&logo=nodered&logoColor=white)
![Simulator](https://img.shields.io/badge/Simulation-Wokwi-22C55E?style=flat-square)

> **Môn học:** Internet of Things (IoT)  
> **Đề tài:** Đề tài 13 — Hệ thống Bãi đỗ xe mini thông minh theo kiến trúc IoT 4 tầng  
> **Nhóm thực hiện:** Nhóm 19 (Nguyễn Tiến Đạt, Nguyễn Lê Đăng Khoa, Hoàng Đức Tú)  
> **Giảng viên hướng dẫn:** ThS. Võ Hoàng Hải  

---

## 📑 Mục Lục

1. [Tổng Quan & Tính Năng Nổi Bật](#-1-tổng-quan--tính-năng-nổi-bật)
2. [Giao Diện & Mô Phỏng Thực Tế](#-2-giao-diện--mô-phỏng-thực-tế)
3. [Kiến Trúc Hệ Thống 4 Tầng IoT](#-3-kiến-trúc-hệ-thống-4-tầng-iot)
4. [Phần Cứng & Bảng Nối Chân GPIO](#-4-phần-cứng--bảng-nối-chân-gpio)
5. [Thiết Kế Kênh Dữ Liệu MQTT](#-5-thiết-kế-kênh-dữ-liệu-mqtt)
6. [Cấu Trúc Thư Mục Dự Án](#-6-cấu-trúc-thư-mục-dự-án)
7. [Hướng Dẫn Cài Đặt & Vận Hành](#-7-hướng-dẫn-cài-đặt--vận-hành)
8. [Kịch Bản Kiểm Thử Hệ Thống](#-8-kịch-bản-kiểm-thử-hệ-thống)

---

## 📌 1. Tổng Quan & Tính Năng Nổi Bật

**IoT Smart Parking** là hệ thống giám sát và điều khiển bãi đỗ xe mini thông minh được thiết kế chuẩn **kiến trúc 4 tầng IoT**, vận hành theo mô hình **Event-Driven (Hướng sự kiện)**, **Per-Entity Topic (Phân cấp theo từng ô đỗ)** và **Scalable N-Slots (Mở rộng số ô chỉ bằng cấu hình)**.

### Các điểm nổi bật về kỹ thuật
- **Cập nhật đúng ô thay đổi (Per-Slot Delta Update):** Mỗi ô đỗ sở hữu một topic riêng `.../slot/{id}/state` (Retained) và chỉ phát tin khi cảm biến tại ô đó đổi trạng thái. Kích thước gói tin cố định (~45 byte) bất kể mở rộng bao nhiêu ô.
- **4 cảm biến siêu âm HC-SR04 đo bằng ngắt phần cứng (ISR):** 3 cảm biến tại 3 ô đỗ quét luân phiên (60 ms/ô tránh nhiễu chéo sóng âm, hysteresis 10 cm, debounce 100 ms) là nguồn sự thật duy nhất (*Single Source of Truth*), kết hợp 1 cảm biến HC-SR04 tại cổng vào.
- **Chống kẹp xe tại Barie (Anti-Pinch):** Khi Barie đang mở (`90°`), nếu cảm biến siêu âm cổng vẫn phát hiện xe nằm dưới thanh chắn (`< 100 cm`), hệ thống tự động gia hạn thời gian mở và chỉ hạ Barie sau khi xe đã rời khỏi vùng cổng (`> 110 cm`) đủ 1,8 giây.
- **Đa nhiệm 2 nhân FreeRTOS (Zero-Blocking Loop):** Tác vụ Wi-Fi/MQTT (`netWorkerTask`) chạy độc lập trên **Core 0**, trong khi **Core 1** xử lý cảm biến, siêu âm, LCD và Servo Barie $\rightarrow$ mất mạng hoặc kết nối lại MQTT/TLS không bao giờ làm khựng vận hành tại chỗ.
- **Độ tin cậy & Khử trùng lặp sự kiện:** Mỗi sự kiện `ENTRY` / `EXIT` / `DENIED_FULL` mang định danh duy nhất `id = "<bootId>-<ts>-<seq>"` giúp Node-RED khử trùng lặp; ESP32 tích hợp **Ring Buffer 16 sự kiện** lưu tạm khi rớt mạng và tự động xả (flush) khi kết nối lại.
- **Điều khiển từ xa có xác thực & phản hồi ACK:** Mọi lệnh từ Dashboard (`ENTRY`, `EXIT`, `CLOSE`) kèm mã `reqId` và khóa `CMD_AUTH_TOKEN`, trả phản hồi (`OK`, `DENIED_FULL`, `BUSY`, `UNAUTHORIZED`) về `/gate/cmd/ack` kèm độ trễ (ms).
- **Mở rộng N ô không cần sửa logic:** Chỉ cần thêm chân vào mảng `SLOT_TRIG_PINS[]`, `SLOT_ECHO_PINS[]`, `SLOT_LED_PINS[]` trong `include/config.h`; giao diện Dashboard tự động sinh sơ đồ lưới ô đỗ qua wildcard `+/slot/+/state`.

---

## 🖼️ 2. Giao Diện & Mô Phỏng Thực Tế

### 2.1. Mạch Mô Phỏng Phần Cứng Trên Wokwi Simulator (Tầng 1)
> Trạng thái minh họa: **Ô 1** (`40 cm`) và **Ô 3** (`35 cm`) có xe (LED đỏ sáng), **Ô 2** (`150 cm`) trống, màn hình LCD 16×2 hiển thị `Available: 1/3` và `S1:X  S2:-  S3:X`.

![Wokwi Circuit Simulation Demo](assets/wokwi_demo.png)

### 2.2. Web Dashboard Giám Sát & Điều Khiển Trung Tâm (Tầng 4 — Node-RED)
> Giao diện đồng bộ thời gian thực qua MQTT: hiển thị vòng tròn chỗ trống, sơ đồ 3 ô đỗ, trạng thái cổng Barie, nút điều khiển hai chiều có phản hồi ACK, biểu đồ công suất theo thời gian, lượt vào/ra theo giờ và nhật ký hoạt động.

![Node-RED Smart Parking Dashboard](assets/dashboard_demo.png)

---

## 🏗️ 3. Kiến Trúc Hệ Thống 4 Tầng IoT

```mermaid
flowchart TD
    subgraph T4["TẦNG 4: ỨNG DỤNG (Application)"]
        UI["Web Dashboard (Node-RED Dashboard)\nhttp://localhost:1880/ui\n• Sơ đồ bãi tự động co giãn theo N ô (Delta render)\n• KPI chỗ trống, đang đỗ, công suất & biểu đồ thời gian thực\n• Điều khiển Barie (Mở vào / Mở ra / Đóng cổng) có xác thực & ACK\n• Lịch sử sự kiện & cảnh báo bãi đầy / mất kết nối"]
    end

    subgraph T3["TẦNG 3: TRUNG GIAN & DỊCH VỤ (Middleware)"]
        NR["Node-RED Engine (Port 1880)\n• Quản lý bản đồ trạng thái ô đỗ (localfilesystem context)\n• Luật 1: Đếm lượt vào/ra, khử trùng lặp & ghi logs/parking_events.csv\n• Luật 2: Timer cảnh báo bãi đầy liên tục > 30 giây\n• Giám sát Heartbeat (Watchdog 60s), LWT & đối chiếu lệnh ACK (Timeout 5s)"]
    end

    subgraph T2["TẦNG 2: MẠNG & TRUYỀN DẪN (Network)"]
        MQTT["MQTT Broker (HiveMQ / Mosquitto - Port 1883 / TLS 8883)\nGốc topic: huit/nhom19/parking/{lotId}\n• /slot/{id}/state (Retained — Chỉ gửi khi ô đổi trạng thái)\n• /summary & /gate/state (Retained — Tổng quan & trạng thái Barie)\n• /event (Sự kiện ENTRY / EXIT / DENIED_FULL / FORCE_CLOSE)\n• /gate/cmd & /gate/cmd/ack (Lệnh từ xa kèm token & phản hồi ACK)\n• /heartbeat & /online (Watchdog & Last Will and Testament)"]
    end

    subgraph T1["TẦNG 1: THIẾT BỊ & CẢM BIẾN (Sensing & Actuators)"]
        ESP32["ESP32 DevKit V1 (PlatformIO / Wokwi Simulator)\n• 3 Ô đỗ: 3× HC-SR04 (Trig: 13, 14, 27 | Echo: 34, 35, 19) + 3× LED đỏ (26, 32, 33)\n• Cổng vào: 1× HC-SR04 đo bằng ngắt (Trig: 5 | Echo: 18)\n• Chấp hành: Servo SG90 Barie (GPIO 15) + Còi báo Buzzer (GPIO 25)\n• Hiển thị tại chỗ: LCD 16×2 I2C địa chỉ 0x27 (SDA: 21 | SCL: 22)"]
    end

    T1 <-->|Wi-Fi / MQTT JSON| T2
    T2 <-->|Wildcard Sub / Pub| T3
    T3 <-->|WebSocket Delta / Snapshot| T4
```

---

## 🔌 4. Phần Cứng & Bảng Nối Chân GPIO

| Linh kiện | Số lượng | Chân linh kiện | Chân ESP32 | Chức năng & Mức hoạt động |
| :--- | :---: | :--- | :--- | :--- |
| **HC-SR04 Ô đỗ 1, 2, 3** | 3 | `VCC`, `GND`, `TRIG`, `ECHO` | `VIN`, `GND`, `TRIG: 13, 14, 27`, `ECHO: 34, 35, 19` | Quét luân phiên 60 ms; `< 100 cm`: Có xe, `> 110 cm`: Trống |
| **Đèn LED đỏ Ô 1, 2, 3** | 3 | `Anode (+)`, `Cathode (-)` | `GPIO 26, 32, 33` và `GND` | Mức `HIGH` sáng khi ô có xe, `LOW` tắt khi ô trống |
| **HC-SR04 Cổng vào** | 1 | `VCC`, `GND`, `TRIG`, `ECHO` | `VIN`, `GND`, `GPIO 5`, `GPIO 18` | Phát hiện xe đến cổng (`< 100 cm`) & chống kẹp xe |
| **Servo SG90 (Barie)** | 1 | `V+`, `GND`, `PWM` | `VIN`, `GND`, `GPIO 15` | `0°`: Đóng thanh chắn, `90°`: Mở thanh chắn |
| **LCD 16×2 I2C** | 1 | `VCC`, `GND`, `SDA`, `SCL` | `VIN`, `GND`, `GPIO 21`, `GPIO 22` | Địa chỉ `0x27`; ghi đè từng ký tự (không gây nháy) |
| **Còi báo (Buzzer)** | 1 | `Cực dương`, `Cực âm` | `GPIO 25` và `GND` | 1 bíp: Mở cổng; 2 bíp: Bãi vừa đầy; 3 bíp: Từ chối xe |

---

## 📡 5. Thiết Kế Kênh Dữ Liệu MQTT

**Prefix gốc:** `huit/nhom19/parking/lot1` · **Định dạng:** JSON UTF-8

| Topic hậu tố | Hướng | Retained | Payload ví dụ | Thời điểm phát |
| :--- | :---: | :---: | :--- | :--- |
| `/slot/{id}/state` | ESP32 → Broker | Có | `{"id":1,"occupied":true,"ts":1796450002}` | Chỉ khi ô `{id}` đổi trạng thái |
| `/summary` | ESP32 → Broker | Có | `{"total":3,"occupied":2,"pending":0,"available":1,"ts":...}` | Khi số chỗ trống hoặc xe đang vào đổi |
| `/gate/state` | ESP32 → Broker | Có | `{"state":"OPEN","ts":...}` | Khi Barie chuyển `OPEN` / `CLOSED` |
| `/event` | ESP32 → Broker | Không | `{"id":"a1b2-1796450-3","seq":3,"type":"ENTRY","source":"ULTRASONIC","ts":...}` | Mỗi lượt vào, ra, từ chối hoặc đóng cưỡng bức |
| `/gate/cmd` | Node-RED → ESP32 | Không | `{"cmd":"ENTRY","reqId":"cmd-123","token":"..."}` | Khi người vận hành bấm nút trên Dashboard |
| `/gate/cmd/ack` | ESP32 → Node-RED | Không | `{"reqId":"cmd-123","cmd":"ENTRY","result":"OK","ts":...}` | Phản hồi ngay sau khi ESP32 xử lý lệnh |
| `/heartbeat` | ESP32 → Broker | Không | `{"uptime":1842,"rssi":-54,"heap":241800,"ts":...}` | Định kỳ mỗi 5 giây |
| `/online` | ESP32 → Broker | Có | `"online"` / `"offline"` (LWT) | Khi kết nối thành công hoặc mất kết nối đột ngột |

> **Lưu ý về cấu hình mạng & bảo mật:** Bản mô phỏng Wokwi mặc định đặt `MQTT_USE_TLS = 0` trong `include/secrets.h` (kết nối `broker.hivemq.com:1883` kèm khóa `CMD_AUTH_TOKEN`) để dễ dàng chạy thử. Khi triển khai phần cứng thực tế, bật `MQTT_USE_TLS = 1` và cấu hình chứng chỉ CA (Port `8883`) theo mẫu [include/secrets.example.h](include/secrets.example.h).

---

## 📁 6. Cấu Trúc Thư Mục Dự Án

```text
iot_SmartParking/
├── assets/                          # Hình ảnh minh họa Wokwi & Dashboard cho README
│   ├── wokwi_demo.png
│   └── dashboard_demo.png
├── include/                         # Header khai báo module C++ (tách biệt qua callback)
│   ├── config.h                     # Cấu hình mảng chân GPIO N ô đỗ, ngưỡng đo & MQTT topics
│   ├── secrets.example.h            # Mẫu cấu hình MQTT Broker / TLS & CMD_AUTH_TOKEN
│   ├── slot_manager.h               # Quản lý mảng N cảm biến siêu âm HC-SR04 & LED ô đỗ
│   ├── gate_controller.h            # Máy trạng thái Barie, siêu âm cổng & chống kẹp xe
│   ├── display.h                    # Cập nhật từng vùng LCD 16×2 & còi báo non-blocking
│   └── network_mqtt.h               # Wi-Fi, NTP, MQTT, Ring Buffer 16 sự kiện & hàng đợi ACK
├── src/                             # Mã nguồn thực thi Firmware ESP32 (C++)
│   ├── slot_manager.cpp             # Quét luân phiên HC-SR04 bằng ngắt, hysteresis & debounce
│   ├── gate_controller.cpp          # Điều khiển Servo SG90, chống kẹp & khớp lượt xe vào ô
│   ├── display.cpp                  # Ghi đè ký tự ô đỗ không clear màn hình & điều khiển còi
│   ├── network_mqtt.cpp             # Task mạng chạy trên Core 0, khử trùng lặp & gửi ACK
│   └── main.cpp                     # Kết nối các module qua callback (Core 1)
├── nodered/                         # Mã nguồn Tầng 3 & Tầng 4 (Node-RED)
│   ├── flows.json                   # Flow xử lý wildcard, 2 luật tự động, CSV log & Dashboard
│   ├── package.json                 # Khai báo node-red-dashboard
│   └── settings.js                  # Lưu trữ context bền vững (localfilesystem + memory)
├── logs/                            # Dữ liệu nhật ký sự kiện xuất từ Tầng 3
│   └── parking_events.csv           # Lịch sử lượt vào/ra/từ chối kèm dấu thời gian
├── demo/                            # Giao diện web minh họa trực quan luồng 4 tầng
│   ├── demo_3D.html
│   └── demo_animation.html
├── docs/                            # Tài liệu hướng dẫn thiết kế, báo cáo & slide
├── diagram.json                     # Sơ đồ mạch mô phỏng Wokwi (ESP32 + 4× HC-SR04)
├── wokwi.toml                       # Cấu hình liên kết Wokwi với firmware PlatformIO
├── platformio.ini                   # Cấu hình biên dịch & thư viện ESP32
├── Nhom19_DeTai13.pptx              # Slide thuyết trình đồ án
└── README.md
```

---

## 🚀 7. Hướng Dẫn Cài Đặt & Vận Hành

### Yêu cầu môi trường
- **Node.js** (>= 18) & **Node-RED** (`npm install -g --unsafe-perm node-red`)
- **VS Code** cài sẵn tiện ích **PlatformIO IDE** và **Wokwi Simulator**

### Bước 1: Khởi động Tầng 3 & Tầng 4 (Node-RED)
1. Cài đặt gói phụ thuộc trong thư mục `nodered` (nếu chạy lần đầu):
   ```bash
   cd nodered && npm install && cd ..
   ```
2. Khởi động Node-RED từ thư mục gốc dự án:
   ```bash
   node-red -u nodered
   ```
3. Mở trình duyệt:
   - **Node-RED Flows:** `http://localhost:1880`
   - **Web Dashboard:** `http://localhost:1880/ui`

### Bước 2: Biên dịch Firmware & Chạy Mô Phỏng ESP32 (Tầng 1)
1. Sao chép file cấu hình mẫu (nếu chưa có `include/secrets.h`):
   ```bash
   cp include/secrets.example.h include/secrets.h
   ```
   *(Với Wokwi, đặt `MQTT_USE_TLS 0`, `MQTT_HOST "broker.hivemq.com"`, `MQTT_PORT 1883`.)*
2. Biên dịch firmware bằng PlatformIO:
   ```bash
   pio run
   ```
3. Mở file `diagram.json` trong VS Code và bấm **Play (▶)** để khởi chạy mô phỏng Wokwi.

---

## 🔄 8. Kịch Bản Kiểm Thử Hệ Thống

1. **Truyền tin hướng sự kiện (không spam gói trạng thái):**
   - Để hệ thống đứng yên: ESP32 chỉ gửi gói `/heartbeat` mỗi 5 giây, không gửi lặp lại trạng thái toàn bãi.
2. **Phát hiện xe tại từng ô đỗ bằng HC-SR04:**
   - Kéo thanh trượt cảm biến `us_slot1` xuống `< 100 cm`: LED đỏ Ô 1 bật sáng, LCD cập nhật `S1:X` và `Available: 2/3`, ESP32 chỉ gửi đúng topic `.../slot/1/state` và `/summary`. Trên Dashboard, Ô 1 chuyển đỏ tức thời.
3. **Quy trình xe vào qua cổng siêu âm + Chống kẹp xe (Anti-Pinch) + Không đếm trùng:**
   - Kéo `ultrasonic` (cổng vào) xuống `< 100 cm`: Barie mở `90°`, phát sự kiện `ENTRY` (`ULTRASONIC`) và giữ mở liên tục chừng nào xe còn ở dưới cổng.
   - Kéo `ultrasonic` lên `> 110 cm`: Barie tự đóng sau 1,8 giây.
   - Kéo tiếp một ô trống xuống `< 100 cm` (mô phỏng xe vừa qua cổng vào đỗ): hệ thống khớp lượt vào, cập nhật trạng thái ô mà **không đếm trùng `ENTRY`**.
4. **Quy trình xe rời bãi:**
   - Kéo cảm biến ô đang có xe lên `> 110 cm`: LED đỏ tắt, Barie tự mở cho xe ra, phát sự kiện `EXIT`, tổng lượt xe ra tăng thêm 1 và ghi dòng mới vào `logs/parking_events.csv`.
5. **Khóa cổng khi bãi đầy (Fail-Safe) & Điều khiển từ xa có ACK:**
   - Khi cả 3 ô đều `< 100 cm` (`available = 0`), kéo `ultrasonic` `< 100 cm` hoặc bấm **Mở cổng vào** trên Dashboard: ESP32 từ chối mở Barie, phát 3 hồi còi cảnh báo, trả gói ACK `DENIED_FULL` kèm độ trễ (ms) lên Dashboard. Sau 30 giây bãi đầy liên tục, Node-RED kích hoạt cảnh báo Luật 2.
