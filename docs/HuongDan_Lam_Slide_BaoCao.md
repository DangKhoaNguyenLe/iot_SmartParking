# HƯỚNG DẪN CHI TIẾT LÀM SLIDE BÁO CÁO ĐỒ ÁN IOT (24 TRANG KÈM DEMO & BẢNG NỐI CHÂN LAB)

> **Đề tài 13:** Hệ thống Bãi đỗ xe mini thông minh (Smart Mini Parking System)  
> **Nhóm thực hiện:** Nhóm N19 (Nguyễn Tiến Đạt – Nguyễn Lê Đăng Khoa – Hoàng Đức Tú)  
> **Giảng viên hướng dẫn:** ThS. Võ Hoàng Hải  
> **Thời lượng thuyết trình dự kiến:** 12 – 15 phút thuyết trình + 5 phút Live Demo + 5 phút Vấn đáp (Q&A)

---

## 🎯 NGUYÊN TẮC THIẾT KẾ SLIDE ĐẠT ĐIỂM TỐI ĐA (THEO RUBRIC 100 ĐIỂM)

1. **Tỷ lệ chữ / hình:** Mỗi slide tối đa **4–6 ý gạch đầu dòng ngắn gọn**, ưu tiên **sơ đồ khối, bảng thông số, ảnh chụp mạch Wokwi và Dashboard thực tế**.
2. **Phân bổ thời gian & người trình bày (3 thành viên cùng nắm rõ cả 4 tầng):**
   - **Thành viên 1 (Slide 1 – 8):** Tổng quan bài toán, Kiến trúc 4 tầng IoT, Thiết kế Tầng 1 (Sensing/Embedded) & Bảng nối chân Lab.
   - **Thành viên 2 (Slide 9 – 15):** Thiết kế Tầng 2 (Network/MQTT Per-Slot) & Tầng 3 (Middleware Node-RED, 2 Automation Rules, Abnormal Scenario, Ghi Log CSV).
   - **Thành viên 3 (Slide 16 – 24):** Thiết kế Tầng 4 (Web Dashboard, Điều khiển Downlink + ACK), Live Demo End-to-End, Kết quả Kiểm thử & Tổng kết.

---

## 📑 CHI TIẾT NỘI DUNG TỪNG TRANG SLIDE (24 SLIDES)

---

### PHẦN 1: MỞ ĐẦU & KIẾN TRÚC TỔNG THỂ (SLIDE 1 – 5)

#### Slide 1: Trang bìa (Title Slide)
* **Tiêu đề chính:** ĐỒ ÁN MÔN HỌC INTERNET OF THINGS (IoT)
* **Tên đề tài:** ĐỀ TÀI 13 – HỆ THỐNG BÃI ĐỖ XE MINI THÔNG MINH THEO KIẾN TRÚC 4 TẦNG
* **Thông tin nhóm (Nhóm N19):**
  1. Nguyễn Tiến Đạt
  2. Nguyễn Lê Đăng Khoa
  3. Hoàng Đức Tú
* **Giảng viên hướng dẫn:** ThS. Võ Hoàng Hải
* **Hình minh họa:** Ảnh chụp giao diện mô phỏng 3D (`demo/demo_3D.html`) hoặc ghép ảnh mạch Wokwi + Web Dashboard.

#### Slide 2: Bối cảnh & Đặt vấn đề (Problem Statement)
* **Thực trạng bãi đỗ xe thủ công / truyền thống:**
  * Tài xế không biết trước bãi còn chỗ hay đã đầy $\rightarrow$ gây ùn tắc ngay tại cổng vào.
  * Kiểm soát thanh chắn Barie thủ công tốn nhân lực, dễ xảy ra sự cố hạ thanh chắn trúng xe (thiếu cơ chế chống kẹp).
  * Không có dữ liệu thống kê lưu lượng xe vào/ra theo thời gian thực để phục vụ quản lý.
* **Hạn chế của các mô hình IoT bãi xe đơn giản (Bản cũ v1):**
  * Gộp toàn bộ trạng thái bãi vào 1 gói JSON gửi liên tục mỗi 2 giây $\rightarrow$ tốn băng thông, tràn bộ đệm khi mở rộng số ô.
  * Cổng tự gán/tự xóa trạng thái ô đỗ trong phần mềm thay vì lấy cảm biến tại ô làm nguồn sự thật.

#### Slide 3: Mục tiêu & Phạm vi đề tài (Objectives & Scope)
* **Mục tiêu cốt lõi:**
  1. **Tự động hóa tại biên (Edge Automation):** Đếm chỗ trống chính xác từ cảm biến từng ô, tự động đóng/mở Barie, chống kẹp xe (Anti-pinch) và khóa cổng khi bãi đầy (Fail-safe).
  2. **Truyền thông hướng sự kiện (Event-Driven MQTT):** Mỗi ô đỗ có topic riêng (`/slot/{id}/state`), chỉ gửi gói tin (~45 byte) khi có thay đổi.
  3. **Khả năng mở rộng (Scalable $N$ ô đỗ):** Mở rộng số lượng ô chỉ bằng cấu hình mảng GPIO, giao diện Dashboard tự sinh động.
  4. **Giám sát & Điều khiển 2 chiều (Uplink / Downlink):** Web Dashboard thời gian thực, điều khiển Barie từ xa có mã xác thực `token` và phản hồi `ACK`.

#### Slide 4: Kiến trúc 4 tầng IoT tổng thể (4-Layer IoT Architecture)
* **Nội dung trình bày (Kèm sơ đồ khối 4 tầng):**
  * **Tầng 1 – Sensing & Actuators (Wokwi / ESP32):** 3 Cảm biến IR ô đỗ + 3 LED chỉ thị + Cảm biến siêu âm `HC-SR04` + Servo Barie `SG90` + `LCD 16x2 I2C` + `Buzzer`.
  * **Tầng 2 – Network & Connectivity:** Wi-Fi + Giao thức MQTT (QoS 1, Retained State, LWT `/online`, Heartbeat, Ring Buffer Offline).
  * **Tầng 3 – Middleware & Automation Engine (Node-RED):** Quản lý trạng thái bằng Wildcard `+/slot/+/state`, thực thi 2 Automation Rules, giám sát Watchdog và ghi nhật ký `logs/parking_events.csv`.
  * **Tầng 4 – Application (Node-RED Web Dashboard):** Sơ đồ bãi xe trực quan, biểu đồ công suất/lưu lượng, cảnh báo Popup/Banner và cụm nút điều khiển cổng từ xa có đối chiếu `ACK`.

#### Slide 5: Luồng dữ liệu 2 chiều (Uplink & Downlink Data Flow)
* **Luồng Uplink (Từ thiết bị lên ứng dụng):**
  * `Cảm biến IR / Siêu âm` $\rightarrow$ `ESP32 (Debounce & ISR)` $\rightarrow$ `MQTT Publish (QoS 1)` $\rightarrow$ `Node-RED Middleware (Rules & CSV Log)` $\rightarrow$ `Web Dashboard UI`.
* **Luồng Downlink (Từ ứng dụng xuống thiết bị):**
  * `Người quản lý bấm nút trên Dashboard (ENTRY / EXIT / CLOSE)` $\rightarrow$ `Node-RED sinh reqId + token` $\rightarrow$ `MQTT /gate/cmd` $\rightarrow$ `ESP32 kiểm tra điều kiện & điều khiển Servo` $\rightarrow$ `Trả kết quả về /gate/cmd/ack`.

---

### PHẦN 2: TẦNG 1 – PHẦN CỨNG, SƠ ĐỒ NỐI CHÂN LAB & FIRMWARE (SLIDE 6 – 10)

#### Slide 6: Danh mục linh kiện & Sơ đồ mạch mô phỏng Wokwi
* **Hình ảnh:** Chụp toàn cảnh sơ đồ mạch trong `diagram.json` đang chạy trên VS Code Wokwi Simulator.
* **Giải thích lựa chọn linh kiện mô phỏng:**
  * Dùng 3 công tắc gạt (`wokwi-slide-switch`) nối `GND` ở chế độ `INPUT_PULLUP` để mô phỏng chính xác tín hiệu số `HIGH/LOW` của module cảm biến hồng ngoại phát hiện vật cản IR (`FC-51` / `TCRT5000` active-low ngoài thực tế).
  * Cảm biến siêu âm `HC-SR04` đặt tại lối vào để phát hiện khoảng cách đầu xe tiến tới cổng.

#### Slide 7: BẢNG ĐẤU NỐI CHÂN PHẦN CỨNG CHI TIẾT (LAB WIRING & PINOUT TABLE)
*(Slide quan trọng phục vụ chấm điểm mạch mô phỏng và đối chiếu lắp mạch thực hành trên phòng Lab)*

| Nhóm thiết bị | Linh kiện (Wokwi / Lab thực tế) | Chân linh kiện | Chân ESP32 (DevKit V1) | Chế độ / Mức logic hoạt động | Ghi chú lắp mạch Lab thực tế |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Cảm biến Ô đỗ 1** | Công tắc `sw_slot1` / Module IR #1 | Chân giữa (`2`) / `OUT`<br>Chân phải (`3`) / `GND`<br>`VCC` (IR thật) | **GPIO 12** (`D12`)<br>**GND**<br>**3.3V** | `INPUT_PULLUP`<br>`LOW (0V)` = **Có xe**<br>`HIGH (3.3V)` = **Trống** | Công tắc gạt sang phải nối `GND` ($\rightarrow$ `LOW`). Khởi động ở bên trái hở mạch ($\rightarrow$ `HIGH`). |
| **Cảm biến Ô đỗ 2** | Công tắc `sw_slot2` / Module IR #2 | Chân giữa (`2`) / `OUT`<br>Chân phải (`3`) / `GND` | **GPIO 14** (`D14`)<br>**GND** | `INPUT_PULLUP`<br>`LOW` = **Có xe** | Chống dội phần mềm `SLOT_DEBOUNCE_MS = 300ms`. |
| **Cảm biến Ô đỗ 3** | Công tắc `sw_slot3` / Module IR #3 | Chân giữa (`2`) / `OUT`<br>Chân phải (`3`) / `GND` | **GPIO 27** (`D27`)<br>**GND** | `INPUT_PULLUP`<br>`LOW` = **Có xe** | Mở rộng ô thứ $N$: chỉ cần thêm chân GPIO vào mảng `SLOT_SENSOR_PINS[]`. |
| **Đèn chỉ thị Ô 1–3** | 3x LED Đỏ (`led_slot1..3`) | Anode (`A` / `+`)<br>Cathode (`C` / `-`) | **GPIO 26, 32, 33**<br>**GND** | `OUTPUT`<br>`HIGH` = **Sáng (Có xe)** | Trên breadboard Lab: mắc nối tiếp điện trở hạn dòng `220Ω – 330Ω` cho mỗi LED. |
| **Cảm biến Cổng vào** | Siêu âm `HC-SR04` | `VCC` / `GND`<br>`TRIG`<br>`ECHO` | **VIN (5V)** / **GND**<br>**GPIO 5** (`D5`)<br>**GPIO 18** (`D18`) | `OUTPUT` (Xung 10µs)<br>`INPUT` (Ngắt `CHANGE`) | Trên mạch thật 5V: chân `ECHO` nên qua cầu phân áp `1kΩ / 2kΩ` xuống `3.3V` vào `GPIO 18`. |
| **Thanh chắn Barie** | Động cơ Servo `SG90` | `V+` (Đỏ) / `GND` (Nâu)<br>`PWM` (Cam) | **VIN (5V)** / **GND**<br>**GPIO 15** (`D15`) | Xung PWM 50Hz<br>`0°` = Đóng, `90°` = Mở | Nếu dùng nhiều Servo trên Lab nên cấp nguồn 5V ngoài chung `GND` với ESP32. |
| **Màn hình tại chỗ** | `LCD 16x2 I2C` (`PCF8574`) | `VCC` / `GND`<br>`SDA`<br>`SCL` | **VIN (5V)** / **GND**<br>**GPIO 21** (`D21`)<br>**GPIO 22** (`D22`) | Giao tiếp I2C<br>Địa chỉ `0x27` | Dòng 1: `Con cho: X/3` hoặc `BAI DA DAY!`<br>Dòng 2: Ký tự `-` (Trống) / `X` (Có xe). |
| **Còi cảnh báo** | Active Buzzer 5V/3.3V | Cực dương (`2` / `+`)<br>Cực âm (`1` / `-`) | **GPIO 25** (`D25`)<br>**GND** | `OUTPUT` (Non-blocking)<br>1 bíp = Mở; 3 bíp = Từ chối | Điều khiển bíp bằng máy trạng thái thời gian `millis()`, không dùng `delay()`. |

#### Slide 8: Kiến trúc phần mềm Firmware ESP32 (Modular & Callback Design)
* **Tách biệt 4 module độc lập trong `src/` và `include/`:**
  1. `slot_manager`: Quét mảng $N$ cảm biến ô đỗ, lọc chống dội `300ms`, điều khiển LED tại chỗ, chỉ phát callback `onSlotChanged(id, occupied)` khi ô thực sự đổi trạng thái.
  2. `gate_controller`: Đo siêu âm bằng **ngắt phần cứng (ISR)** không chặn vòng lặp; điều khiển Servo Barie; chống kẹp xe.
  3. `display`: Cập nhật từng ký tự thay đổi trên LCD 16x2 (không gọi `lcd.clear()` gây nháy màn hình) và điều khiển Buzzer phi chặn.
  4. `network_mqtt`: Chạy trên nhân riêng (**Core 0 – FreeRTOS**), quản lý Outbox và Ring Buffer sự kiện.
* **Ưu điểm:** `slot_manager` và `gate_controller` hoàn toàn không phụ thuộc vào thư viện MQTT; `main.cpp` đóng vai trò cầu nối duy nhất.

#### Slide 9: Thuật toán Lọc nhiễu, Hiệu chuẩn (Calibration) & Chống kẹp xe (Anti-pinch)
* **Bảng thông số Calibration (`include/config.h`):**
  * `SLOT_DEBOUNCE_MS = 300 ms`: Cảm biến IR phải ổn định liên tục 300ms mới xác nhận xe đỗ/rời ô.
  * `THRESHOLD_DIST = 100 cm` + `DIST_HYSTERESIS = 10 cm`: Vùng trễ ngưỡng siêu âm (vào `< 100 cm`, thoát `> 110 cm`) chống hiện tượng Barie đóng/mở liên tục khi xe dừng ngay mép `100 cm`.
  * `BARRIER_OPEN_DURATION = 3000 ms`: Thời gian giữ cổng mở tiêu chuẩn sau khi xe đã đi qua.
* **Cơ chế chống kẹp xe (Anti-pinch) & Đồng bộ 1 chạm:**
  * Chừng nào cảm biến siêu âm còn phát hiện thân xe dưới thanh chắn (`carAtGate == true`), bộ đếm `openedAt = now` liên tục được gia hạn $\rightarrow$ **tuyệt đối không hạ Barie đè lên xe**.
  * Khi cảm biến ô đỗ báo thay đổi trạng thái (xe vào ô hoặc xe rời ô), hệ thống tự động đồng bộ mở Barie và phát sự kiện `ENTRY` / `EXIT`.

#### Slide 10: Đa nhiệm 2 nhân FreeRTOS & Đo siêu âm bằng Ngắt (Zero-Blocking)
* **Vấn đề của cách lập trình tuần tự truyền thống:**
  * Hàm `pulseIn()` chặn CPU tới `30 ms` mỗi lần đo siêu âm; hàm `mqtt.connect()` chặn CPU `2–5 giây` khi mạng chập chờn $\rightarrow$ làm đơ cảm biến và thanh chắn Barie.
* **Giải pháp của Nhóm 19:**
  * **Core 1 (`APP_CPU` - `loop()`):** Chuyên xử lý cảm biến IR, ngắt `onEchoChange` (`IRAM_ATTR`) của siêu âm, màn hình LCD và Servo Barie với thời gian phản hồi tức thì (`< 1 ms`).
  * **Core 0 (`PRO_CPU` - `netWorkerTask`):** Chuyên gánh kết nối Wi-Fi, MQTT, xả hàng đợi `Outbox` và `Event Ring Buffer`, bảo vệ dữ liệu chung bằng `FreeRTOS Mutex` (`netMutex`).

---

### PHẦN 3: TẦNG 2 – GIAO THỨC MQTT & BẢO MẬT (SLIDE 11 – 12)

#### Slide 11: Thiết kế Hợp đồng Dữ liệu MQTT (Per-Slot Topics & QoS 1)
* **Gốc Topic:** `huit/nhom19/parking/lot1` (Hỗ trợ mở rộng nhiều bãi qua wildcard `+`).
* **Bảng quy hoạch Topic chuẩn hóa:**

| Topic (sau gốc) | Hướng | QoS | Retain | Khi nào truyền | Payload JSON mẫu |
| :--- | :---: | :---: | :---: | :--- | :--- |
| `/slot/{id}/state` | ESP32 $\rightarrow$ | 1 | ✅ Có | **Chỉ khi ô `{id}` đổi trạng thái** | `{"id":2,"occupied":true,"ts":1764150000}` |
| `/summary` | ESP32 $\rightarrow$ | 1 | ✅ Có | Khi tổng số chỗ trống thay đổi | `{"total":3,"occupied":1,"pending":0,"available":2,"ts":...}` |
| `/gate/state` | ESP32 $\rightarrow$ | 1 | ✅ Có | Khi Barie đóng / mở | `{"state":"OPEN","ts":...}` |
| `/event` | ESP32 $\rightarrow$ | 1 | ❌ Không | Mỗi sự kiện vào/ra/từ chối | `{"id":"a1b2-1","seq":1,"type":"ENTRY","source":"SLOT_1","ts":...}` |
| `/gate/cmd` | $\rightarrow$ ESP32 | 1 | ❌ Không | Lệnh điều khiển từ Dashboard | `{"cmd":"ENTRY","reqId":"lq2k9x","token":"..."}` |
| `/gate/cmd/ack` | ESP32 $\rightarrow$ | 1 | ❌ Không | Xác nhận kết quả thực thi lệnh | `{"reqId":"lq2k9x","cmd":"ENTRY","result":"OK","ts":...}` |
| `/heartbeat` | ESP32 $\rightarrow$ | 0 | ❌ Không | Định kỳ mỗi 5 giây | `{"uptime":120,"rssi":-55,"heap":214000,"ts":...}` |
| `/online` | ESP32 $\rightarrow$ | 1 | ✅ Có | Kết nối = `online`; LWT = `offline` | `online` / `offline` |

#### Slide 12: Độ tin cậy truyền thông (Ring Buffer Offline, Khử trùng lặp & Xác thực lệnh)
* **Vì sao tách riêng State (Retained) và Event (Non-retained)?**
  * `State` dùng Retained để Dashboard vừa mở lên là thấy ngay trạng thái mới nhất; `Event` và `Cmd` không dùng Retained để tránh đếm trùng lượt xe hoặc tự mở cổng khi ESP32 khởi động lại.
* **Chống mất dữ liệu khi rớt mạng (Ring Buffer 16 sự kiện):**
  * Khi mất kết nối MQTT, các sự kiện `ENTRY`/`EXIT` được lưu vào bộ đệm vòng trên RAM kèm mã định danh duy nhất `id = "<bootId>-<seq>"` và tự động xả bù (flush) khi có mạng lại.
* **An toàn lệnh điều khiển Downlink:**
  * Kiểm tra mã xác thực `CMD_AUTH_TOKEN` và khử trùng lặp `reqId` trước khi mở cổng.

---

### PHẦN 4: TẦNG 3 – MIDDLEWARE NODE-RED & AUTOMATION RULES (SLIDE 13 – 15)

#### Slide 13: Kiến trúc Flow Xử lý Trung tâm trên Node-RED
* **Hình ảnh:** Ảnh chụp toàn bộ sơ đồ Flow Node-RED (`http://localhost:1880`) sau khi đã chuẩn hóa gọn gàng.
* **Các nhánh xử lý chính:**
  1. Nhánh đồng bộ trạng thái từng ô đỗ (`Sub: +/slot/+/state` $\rightarrow$ `Cập Nhật Đúng 1 Ô (Delta)`).
  2. Nhánh tổng hợp KPI & Rule 2 cảnh báo bãi đầy (`Sub: +/summary`).
  3. Nhánh Rule 1 đếm sự kiện thật, khử trùng `id` và ghi file CSV (`Sub: +/event`).
  4. Nhánh giám sát kết nối thiết bị (`Sub: +/heartbeat` + `Sub: +/online (LWT)` + `Watchdog 5s`).
  5. Nhánh điều khiển cổng từ xa và đối chiếu phản hồi `ACK` (`Tạo Lệnh` $\leftrightarrow$ `Đối Chiếu Phản Hồi ACK`).

#### Slide 14: Chi tiết 02 Automation Rules bắt buộc
* **Automation Rule 1 – Kiểm soát lưu lượng, Khử trùng sự kiện & Fail-safe:**
  * Lắng nghe topic `+/event`, kiểm tra mảng `seenEventIds` để loại bỏ gói tin QoS 1 gửi lặp.
  * Tự động phân loại và cộng bộ đếm `Tổng lượt vào (ENTRY)`, `Tổng lượt ra (EXIT)`, thống kê theo từng khung giờ (`hourly`).
  * Khi nhận sự kiện `DENIED_FULL` (xe cố vào khi bãi đã đầy `3/3`), lập tức kích hoạt cảnh báo Fail-safe trên Dashboard và ghi nhật ký thời gian thực vào `logs/parking_events.csv`.
* **Automation Rule 2 – Cảnh báo Bãi đầy kéo dài vượt ngưỡng (> 30 giây):**
  * Khi `available === 0`, khởi động bộ đếm hẹn giờ `THRESHOLD_MS = 30.000 ms`.
  * Nếu trong 30 giây có xe rời bãi (`available > 0`), tự động hủy bộ đếm (`clearTimeout`) để **chống cảnh báo giả / chống spam**.
  * Nếu đầy liên tục vượt quá 30 giây, phát cảnh báo `FULL_ALERT` lên Dashboard và publish ra topic `/alert`.

#### Slide 15: Kịch bản Bất thường (Abnormal Scenarios) & Lưu trữ bền vững
* **Giám sát mất kết nối thiết bị (2 cơ chế kết hợp):**
  1. **Tức thì (MQTT Last Will & Testament):** Khi ESP32 mất điện/ngắt mô phỏng đột ngột, Broker tự phát `/online = offline` $\rightarrow$ Node-RED khóa ngay các nút điều khiển và bật Banner đỏ cảnh báo mất kết nối.
  2. **Định kỳ (Watchdog Timer):** Kiểm tra nhịp tim `/heartbeat` mỗi 5 giây; nếu quá ngưỡng `60 giây` không có tín hiệu sẽ tự động kích hoạt cảnh báo `OFFLINE`.
* **Giám sát lệnh điều khiển quá hạn (Command ACK Timeout 5s):**
  * Mỗi lệnh gửi xuống ESP32 nếu sau `5 giây` không nhận được gói `/gate/cmd/ack` khớp `reqId` sẽ báo lỗi quá hạn ngay trên giao diện.
* **Lưu trữ bền vững (`localfilesystem` context + CSV Log):**
  * Dữ liệu thống kê được lưu vào `nodered/context/` và `logs/parking_events.csv`, không bị mất khi khởi động lại Node-RED.

---

### PHẦN 5: TẦNG 4 – APPLICATION DASHBOARD & KỊCH BẢN DEMO (SLIDE 16 – 20)

#### Slide 16: Giao diện Web Dashboard Trung tâm (Node-RED Dashboard)
* **Hình ảnh:** Ảnh chụp giao diện `http://localhost:1880/ui` (cả chế độ Sáng và chế độ Tối - Dark Mode).
* **Các thành phần trực quan trên Dashboard:**
  * **Header trạng thái:** Huy hiệu `Trực tuyến / Mất kết nối` thời gian thực, đồng hồ hệ thống, nút `🔄 Làm mới dữ liệu` và nút chuyển đổi giao diện `Sáng / Tối`.
  * **Vòng tròn KPI Tổng quan:** Số chỗ trống khả dụng, số xe đang đỗ, tỷ lệ lấp đầy (`%`).
  * **Sơ đồ bãi xe động ($N$ ô) & Mô hình cổng Barie:** Đổi màu Xanh (Trống) / Đỏ (Có xe kèm thời gian đã đỗ) và hiệu ứng nâng/hạ cần Barie trực tiếp.

#### Slide 17: Biểu đồ Phân tích, Nhật ký Hoạt động & Cụm Điều khiển Cổng
* **Biểu đồ thời gian thực:**
  * Biểu đồ đường (Area Line Chart) theo dõi **Công suất bãi xe theo thời gian**.
  * Biểu đồ cột đôi (Bar Chart) thống kê **Lượt xe Vào / Ra theo 12 khung giờ gần nhất**.
* **Cụm Điều khiển Cổng có xác nhận ACK:**
  * 3 nút chức năng: `Mở cổng vào`, `Mở cổng ra`, `Đóng cổng` (có bước bấm xác nhận 2 lần chống bấm nhầm).
  * Thanh trạng thái ACK hiển thị rõ kết quả trả về từ ESP32 kèm **độ trễ vòng lặp tính bằng mili-giây (`ms`)** (ví dụ: `Mở cổng vào: Đã thực hiện (38 ms)`).

#### Slide 18: Mô phỏng Trực quan 3D & Animation 4 Tầng (Điểm cộng sáng tạo)
* **Hình ảnh:** Ảnh chụp màn hình `demo/demo_3D.html` và `demo/demo_animation.html`.
* **Giá trị minh họa:**
  * Mô phỏng trực quan không gian 3D bãi đỗ xe với xe ô tô tự hành, cảm biến siêu âm quét tia, bảng LED ma trận và luồng gói tin JSON chạy qua từng tầng kiến trúc (Tầng 1 $\rightarrow$ Tầng 2 $\rightarrow$ Tầng 3 $\rightarrow$ Tầng 4).

#### Slide 19: Kịch bản Live Demo Nghiệm thu (5 Bước Thực hành Trực tiếp)
*(Slide dùng để dẫn dắt hội đồng trước khi chuyển sang màn hình Live Demo)*
1. **Bước 1 – Khởi động chuẩn:** Bật Wokwi & Dashboard $\rightarrow$ Kiểm chứng cả 3 ô đều **TRỐNG (`3/3`)**, trạng thái **Trực tuyến**, không gửi gói tin rác định kỳ.
2. **Bước 2 – Xe vào đỗ & Chống kẹp (Uplink):**
   * Kéo siêu âm `HC-SR04 < 100 cm` $\rightarrow$ Barie mở và giữ mở chống kẹp; gạt công tắc `sw_slot1`, `sw_slot2` sang phải $\rightarrow$ LED 1, 2 sáng, LCD báo `Con cho: 1/3`, Dashboard chỉ cập nhật đúng Ô 1 và Ô 2 sang màu đỏ.
3. **Bước 3 – Bãi đầy, Fail-safe & Cảnh báo > 30s (Automation Rules 1 & 2):**
   * Gạt tiếp `sw_slot3` sang phải (`0/3` chỗ trống) $\rightarrow$ Thử bấm `Mở cổng vào` trên Dashboard hoặc kéo siêu âm `< 100 cm` $\rightarrow$ ESP32 từ chối mở cổng, còi kêu 3 tiếng bíp, Dashboard hiện `Từ chối (Bãi đã đầy)`. Giữ 30 giây để hiện Banner cảnh báo đỏ.
4. **Bước 4 – Xe rời bãi giải phóng ô (1 chạm):**
   * Gạt `sw_slot2` về bên trái $\rightarrow$ LED 2 tắt, Barie tự mở cho xe ra, Dashboard trả Ô 2 về màu xanh (`Còn 1 chỗ trống`) và tăng lượt Xe Ra.
5. **Bước 5 – Kịch bản bất thường (Abnormal Scenario):**
   * Bấm **Stop** trên Wokwi $\rightarrow$ Broker phát LWT `offline` $\rightarrow$ Dashboard lập tức hiện Banner đỏ **Mất tín hiệu từ thiết bị** và khóa cụm nút điều khiển.

#### Slide 20: Minh chứng Nhật ký Dữ liệu (`logs/parking_events.csv`)
* **Hình ảnh:** Chụp nội dung file `logs/parking_events.csv` mở trong VS Code và bảng Lịch sử hoạt động trên Dashboard.
* **Cấu trúc bản ghi chuẩn:**
  * `Timestamp (ISO 8601), Lot_ID, Event_Type (ENTRY/EXIT/DENIED_FULL), Source (SLOT_1/ULTRASONIC/REMOTE), TongVao, TongRa`
  * Minh chứng Tầng 3 (Middleware) thực sự xử lý nghiệp vụ và lưu vết kiểm toán (Audit Log).

---

### PHẦN 6: KIỂM THỬ, SO SÁNH KIẾN TRÚC & KẾT LUẬN (SLIDE 21 – 24)

#### Slide 21: So sánh hiệu quả Kiến trúc hiện tại (v2) so với Thiết kế truyền thống (v1)

| Tiêu chí kỹ thuật | Thiết kế truyền thống (v1) | Kiến trúc nâng cấp của Nhóm 19 (v2) |
| :--- | :--- | :--- |
| **Cơ chế truyền tin MQTT** | Gửi toàn bộ bãi mỗi 2 giây vào 1 topic `/status` | **Hướng sự kiện (Event-driven)**: Chỉ gửi đúng ô thay đổi (`/slot/{id}/state`, ~45 B) |
| **Khả năng mở rộng ($N$ ô)** | Viết cứng 3 biến; quá 10 ô là tràn buffer 160B | **Cấu hình mảng động**: Mở rộng hàng trăm ô không đổi kích thước gói tin |
| **Nguồn dữ liệu ô đỗ** | Cổng tự gán/tự xóa ô trong RAM (sai lệch với công tắc) | **Single Source of Truth**: Cảm biến IR từng ô quyết định 100% trạng thái |
| **Xử lý vi điều khiển** | `pulseIn()` và `mqtt.connect()` chặn đứng vòng lặp `loop()` | **Ngắt phần cứng (ISR) + Đa nhiệm 2 nhân FreeRTOS** (Zero-blocking) |
| **Điều khiển từ xa** | Gửi chuỗi `OPEN`/`CLOSE` không xác thực, không biết kết quả | **Có mã `reqId`, khóa `CMD_AUTH_TOKEN` và đối chiếu phản hồi `ACK (ms)`** |

#### Slide 22: Kết quả Kiểm thử Hệ thống (System Test Matrix)
* Tóm tắt **8/8 Test Cases đạt 100% (PASS)**:
  * `TC01`: Khởi động hệ thống đồng bộ trạng thái ban đầu `3/3` ô trống (`PASS`).
  * `TC02`: Cảm biến IR từng ô kích hoạt cập nhật Delta & mở Barie (`PASS - Độ trễ < 350ms`).
  * `TC03`: Cảm biến siêu âm phát hiện xe & giữ cổng chống kẹp Anti-pinch (`PASS`).
  * `TC04`: Fail-safe từ chối mở cổng khi bãi đầy cả ở tại chỗ lẫn từ xa (`PASS`).
  * `TC05`: Rule 2 cảnh báo bãi đầy liên tục quá 30 giây & tự hủy khi có xe ra sớm (`PASS`).
  * `TC06`: Điều khiển Downlink từ Dashboard kèm đo thời gian phản hồi ACK (`PASS - ~35–80ms`).
  * `TC07`: Phát hiện mất kết nối thiết bị qua LWT & Watchdog (`PASS`).
  * `TC08`: Lưu đệm Ring Buffer khi rớt mạng tạm thời và xả bù không trùng lặp (`PASS`).

#### Slide 23: Phân công Công việc Nhóm & Đánh giá Mức độ Hoàn thành Rubric
* **Bảng phân công 3 thành viên (10 tuần × 6h = 60h/SV):**
  * **Nguyễn Tiến Đạt (Tầng 1 & Embedded):** Thiết kế mạch Wokwi, lập trình `slot_manager`, `gate_controller`, `display`, hiệu chuẩn cảm biến & chống kẹp.
  * **Nguyễn Lê Đăng Khoa (Tầng 2 & Middleware):** Quy hoạch MQTT Per-Slot, lập trình `network_mqtt` đa nhân FreeRTOS, Ring Buffer, xây dựng Node-RED Flow & CSV Logging.
  * **Hoàng Đức Tú (Tầng 4 & Kiểm thử E2E):** Thiết kế giao diện Web Dashboard, biểu đồ thời gian thực, điều khiển ACK, tích hợp E2E và kiểm thử 8 kịch bản.
* **Đối chiếu Rubric nghiệm thu:** Đạt đầy đủ các tiêu chí Simulation (20đ), Kiến trúc 4 tầng (25đ), Automation Logic (20đ), Application Dashboard (15đ), Demo ổn định (10đ), Báo cáo & Deliverables (10đ).

#### Slide 24: Kết luận, Hướng phát triển & Cảm ơn (Q&A)
* **Kết luận:** Hệ thống vận hành ổn định, giải quyết triệt để bài toán đếm chỗ trống, tự động đóng/mở Barie an toàn và giám sát tập trung qua kiến trúc 4 tầng IoT chuẩn công nghiệp.
* **Hướng phát triển thực tế:**
  * Tích hợp camera `ESP32-CAM` nhận diện biển số xe (ALPR) tại cổng vào/ra.
  * Cho phép đặt trước chỗ đỗ xe (Booking) và thanh toán không dùng tiền mặt qua mã QR trên Web App.
* **Lời cảm ơn & Mời hội đồng đặt câu hỏi (Q&A).**
