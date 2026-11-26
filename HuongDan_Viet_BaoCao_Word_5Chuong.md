# HƯỚNG DẪN VIẾT BÁO CÁO ĐỒ ÁN IOT (BẢN WORD 5 CHƯƠNG CHUẨN NGHIỆM THU)

> **Đề tài 13:** Hệ thống Bãi đỗ xe mini thông minh (Smart Mini Parking System)  
> **Nhóm thực hiện:** Nhóm N19 (Nguyễn Tiến Đạt – Nguyễn Lê Đăng Khoa – Hoàng Đức Tú)  
> **Giảng viên hướng dẫn:** ThS. Võ Hoàng Hải  
> **Mục đích tài liệu:** Cung cấp khung sườn chuẩn học thuật kèm **nội dung chi tiết, bảng biểu, sơ đồ, thông số kỹ thuật và mã nguồn thực tế của dự án** để nhóm có thể sao chép, trình bày và chèn ảnh chụp màn hình vào file Word (`.docx`) nộp báo cáo cuối kỳ.

---

## 📐 QUY CHUẨN ĐỊNH DẠNG FILE WORD BẮT BUỘC

1. **Cỡ chữ (Font Size) & Phông chữ:**
   - Nội dung văn bản chính: **Cỡ chữ 13 pt** (Times New Roman).
   - Tiêu đề các chương (CHƯƠNG 1, CHƯƠNG 2, ...): **Cỡ chữ 18 pt**, chữ IN HOA, In đậm (Bold), căn giữa hoặc căn trái đồng bộ.
   - Tiêu đề mục cấp 1 (1.1, 1.2...): **Cỡ chữ 14 pt**, In đậm.
   - Tiêu đề mục cấp 2 (1.1.1, 1.1.2...): **Cỡ chữ 13 pt**, In đậm.
2. **Giãn dòng & Căn lề (Line Spacing & Alignment):**
   - Cách dòng (Line Spacing): **1.5 lines** cho toàn bộ báo cáo.
   - Căn đều 2 bên (**Justify**) cho các đoạn văn bản; căn lề trang A4: Trái `3.0 cm`, Phải `2.0 cm`, Trên `2.0 cm`, Dưới `2.0 cm`.
3. **Quy định về Màu chữ & Kiểu chữ (Bắt buộc):**
   - **Chữ đen hoàn toàn (`#000000`):** Tất cả tiêu đề chương, tiêu đề mục, nội dung, chú thích hình/bảng và mục lục đều phải để màu đen hoàn toàn (không dùng chữ màu xanh hay xám của Heading mặc định trong Word).
   - **KHÔNG sử dụng chữ in nghiêng (No Italic):** Tuyệt đối không dùng định dạng in nghiêng (`Ctrl + I`) ở bất kỳ đâu trong báo cáo (kể cả thuật ngữ tiếng Anh, chú thích hình ảnh hay tên tài liệu tham khảo). Nếu cần nhấn mạnh chỉ sử dụng chữ **In đậm** hoặc đặt trong dấu ngoặc kép `"..."`.
4. **Quy định trích dẫn & Tài liệu tham khảo:**
   - Trích dẫn trong bài và danh mục cuối bài viết theo **chuẩn IEEE** (đánh số thứ tự trong ngoặc vuông `[1]`, `[2]`, `[3]`... theo thứ tự xuất hiện).
5. **Cấu trúc đầu file Word (Trước Chương 1):**
   - Trang bìa chính & Trang bìa phụ (Tên trường, Khoa, Tên đề tài, Danh sách 3 sinh viên Nhóm N19 kèm MSSV, GVHD: ThS. Võ Hoàng Hải).
   - Lời cảm ơn & Cam đoan đóng góp của các thành viên.
   - Mục lục tự động (Table of Contents), Danh mục Hình ảnh, Danh mục Bảng biểu, Danh mục Từ viết tắt (IoT, MQTT, QoS, LWT, ISR, ACK, I2C, PWM).

---

# CHƯƠNG 1: TỔNG QUAN ĐỀ TÀI

### 1.1. Đặt vấn đề và bối cảnh thực tiễn
Trong bối cảnh đô thị hóa nhanh và số lượng phương tiện cá nhân gia tăng, việc tìm kiếm chỗ đỗ xe tại các tòa nhà, khu thương mại và khuôn viên trường học trở thành một bài toán nan giải. Các bãi đỗ xe quy mô nhỏ và vừa vận hành theo phương thức truyền thống thường gặp ba hạn chế lớn:
1. **Thiếu thông tin trạng thái chỗ trống theo thời gian thực:** Người lái xe không biết bãi còn chỗ hay đã đầy trước khi tiến vào cổng, gây ùn tắc cục bộ tại lối vào/ra.
2. **Rủi ro an toàn và phụ thuộc nhân công tại cổng kiểm soát:** Việc đóng/mở thanh chắn (Barie) thủ công hoặc đóng theo bộ hẹn giờ cố định thiếu cảm biến phát hiện vật cản dễ dẫn đến tai nạn hạ thanh chắn đè lên phương tiện (thiếu cơ chế chống kẹp – "Anti-pinch").
3. **Thiếu công cụ giám sát tập trung và lưu trữ lịch sử:** Người quản lý không có số liệu chính xác về tần suất xe vào/ra theo từng khung giờ, công suất khai thác bãi hay cảnh báo tự động khi bãi quá tải kéo dài.

Từ thực tế đó, nhóm lựa chọn thực hiện **Đề tài 13: "Hệ thống Bãi đỗ xe mini thông minh (Smart Mini Parking System)"** ứng dụng kiến trúc Internet of Things (IoT) 4 tầng nhằm tự động hóa hoàn toàn quy trình từ khâu phát hiện phương tiện, kiểm soát thanh chắn Barie đến giám sát, cảnh báo và điều khiển từ xa trên nền tảng Web.

### 1.2. Mục tiêu của đề tài
Đề tài hướng tới hai nhóm mục tiêu chính:
* **Mục tiêu chức năng (Functional Objectives):**
  * Tự động phát hiện trạng thái từng ô đỗ (Có xe / Trống) bằng cảm biến hồng ngoại (IR) tại chỗ, bật/tắt đèn LED chỉ thị tương ứng và hiển thị số chỗ trống lên màn hình LCD 16x2 đặt tại cổng.
  * Tự động mở thanh chắn Servo Barie khi phát hiện phương tiện tiến vào cổng (qua cảm biến siêu âm HC-SR04) hoặc khi xe di chuyển vào/rời khỏi ô đỗ, kết hợp cơ chế **chống kẹp xe (Anti-pinch)** giữ cổng mở chừng nào xe còn nằm dưới vùng cảm biến.
  * Tự động **từ chối mở cổng (Fail-safe)** kèm còi cảnh báo (Buzzer) khi bãi đã hết chỗ trống (`0/3`), đồng thời phát cảnh báo khi bãi đầy liên tục vượt ngưỡng 30 giây.
  * Cung cấp giao diện **Web Dashboard** trực quan hiển thị sơ đồ từng ô đỗ, trạng thái cổng Barie, biểu đồ công suất/lưu lượng theo giờ, nhật ký sự kiện và cho phép điều khiển cổng từ xa có xác nhận kết quả (**ACK**).
* **Mục tiêu kiến trúc kỹ thuật (Architectural Objectives):**
  * Thiết kế chuẩn **4 tầng IoT** (Sensing $\rightarrow$ Network $\rightarrow$ Middleware $\rightarrow$ Application) với luồng dữ liệu hai chiều Uplink và Downlink rõ ràng.
  * Truyền thông **hướng sự kiện theo từng thực thể (Per-Slot Event-Driven MQTT)**: chỉ truyền bản tin của đúng ô đỗ vừa thay đổi trạng thái (`.../slot/{id}/state`), giúp kích thước gói tin luôn cố định (~45 byte) và dễ dàng mở rộng lên $N$ ô đỗ chỉ bằng cấu hình.

### 1.3. Phạm vi và giới hạn của đề tài
* **Phạm vi triển khai:**
  * Mô phỏng hoàn chỉnh Tầng 1 và Tầng 2 trên nền tảng **Wokwi Simulator** tích hợp trong VS Code & PlatformIO với vi điều khiển **ESP32 DevKit V1** và mô hình bãi đỗ tiêu chuẩn gồm 3 ô đỗ (`Slot 1`, `Slot 2`, `Slot 3`) cùng 1 cổng kiểm soát Barie.
  * Triển khai thực tế Tầng 3 và Tầng 4 bằng **MQTT Broker (HiveMQ)** và **Node-RED / Node-RED Dashboard** kết hợp lưu trữ nhật ký sự kiện bền vững ra tập tin `logs/parking_events.csv`.
  * Xây dựng bổ sung bộ giao diện mô phỏng trực quan 3D (`demo/demo_3D.html`) và Animation 4 tầng (`demo/demo_animation.html`) để minh họa sinh động hoạt động của toàn hệ thống.

### 1.4. Phân công nhiệm vụ và kế hoạch thực hiện (10 tuần – 60h/SV)
(Chèn bảng phân công 3 thành viên Nhóm N19 và lộ trình 10 tuần từ M1 đến M4 theo đúng Sheet `Phân công nhóm 2-3 SV` và `Kế hoạch 10 tuần - 60h`):
* **Nguyễn Tiến Đạt (SV1 – Sensing & Embedded Logic):** Thiết kế mạch mô phỏng Wokwi, bảng nối chân Lab, lập trình các module `slot_manager`, `gate_controller`, `display`, thuật toán chống dội và chống kẹp xe.
* **Nguyễn Lê Đăng Khoa (SV2 – Network & Middleware):** Thiết kế cấu trúc MQTT Topic & Payload JSON, lập trình đa nhiệm FreeRTOS trong `network_mqtt`, bộ đệm vòng Ring Buffer và xây dựng luồng xử lý trung tâm trên Node-RED.
* **Hoàng Đức Tú (SV3 – Application & System Testing):** Thiết kế giao diện Web Dashboard (`ui_template`), biểu đồ thống kê, cơ chế điều khiển từ xa có đối chiếu `ACK`, xây dựng bộ kịch bản kiểm thử End-to-End và hoàn thiện tài liệu nghiệm thu.

---

# CHƯƠNG 2: CƠ SỞ LÝ THUYẾT VÀ CÔNG NGHỆ SỬ DỤNG

### 2.1. Kiến trúc hệ thống IoT 4 tầng (4-Layer IoT Reference Model)
Giải thích vai trò của từng tầng trong kiến trúc chuẩn:
1. **Tầng Cảm biến & Chấp hành (Sensing & Physical Layer):** Thu thập dữ liệu vật lý từ môi trường (khoảng cách, trạng thái vật cản tại ô đỗ) và biến đổi thành tín hiệu điện tử; đồng thời thực thi các tác vụ cơ học/hiển thị (quay động cơ Servo, hiển thị LCD, phát âm thanh Buzzer, bật LED).
2. **Tầng Mạng & Kết nối (Network & Connectivity Layer):** Đảm nhận việc đóng gói dữ liệu, đồng bộ thời gian thực (NTP) và truyền tải bản tin hai chiều giữa thiết bị biên (Edge Node) và máy chủ trung gian thông qua mạng Wi-Fi và giao thức MQTT.
3. **Tầng Trung gian & Xử lý nghiệp vụ (Middleware & Automation Layer):** Tiếp nhận luồng dữ liệu từ nhiều thiết bị, khử trùng lặp, lưu trữ trạng thái bền vững, thực thi các luật tự động hóa (Automation Rules), phát hiện kịch bản bất thường (Watchdog/Timeout) và ghi nhật ký kiểm toán (Audit Log).
4. **Tầng Ứng dụng (Application Layer):** Cung cấp giao diện người dùng (Dashboard) để trực quan hóa dữ liệu thời gian thực, hiển thị cảnh báo và gửi lệnh điều khiển từ xa xuống thiết bị.

### 2.2. Vi điều khiển ESP32 và Hệ điều hành thời gian thực FreeRTOS
* **Đặc điểm kỹ thuật của ESP32 DevKit V1:** Vi xử lý lõi kép Xtensa 32-bit LX6 (`PRO_CPU` – Core 0 và `APP_CPU` – Core 1) tốc độ 240 MHz, bộ nhớ SRAM 520 KB, tích hợp sẵn Wi-Fi 802.11 b/g/n, hỗ trợ ngắt ngoài trên mọi chân GPIO, bộ tạo xung PWM phần cứng (LEDC/MCPWM) và giao tiếp chuẩn I2C.
* **Cơ chế đa nhiệm hai nhân (Dual-Core Multitasking) với FreeRTOS:** Phân tích lý do tách riêng tác vụ mạng Wi-Fi/MQTT sang **Core 0** và tác vụ đọc cảm biến/điều khiển Barie ở **Core 1**, sử dụng `Mutex` (`SemaphoreHandle_t`) để đồng bộ hàng đợi bản tin an toàn luồng (Thread-safe), triệt tiêu hoàn toàn độ trễ (Zero-blocking).

### 2.3. Nguyên lý hoạt động của các cảm biến và cơ cấu chấp hành
* **Cảm biến phát hiện xe tại ô đỗ (Hồng ngoại IR / Công tắc mô phỏng):** Nguyên lý phản xạ tia hồng ngoại và xuất mức logic số (`LOW` khi có vật cản/xe đỗ, `HIGH` khi ô trống nhờ điện trở kéo lên `INPUT_PULLUP`). Giải thích hiện tượng dội tiếp điểm cơ khí / nhiễu quang học và thuật toán lọc chống dội (Debounce `300 ms`).
* **Cảm biến siêu âm HC-SR04 và kỹ thuật đo bằng ngắt ngoài (External Interrupt):**
  * Nguyên lý phát xung `TRIG` dài `10 µs` và đo độ rộng xung phản hồi `ECHO` theo công thức:
    $$\text{Khoảng cách (cm)} = \frac{\Delta t_{\text{ECHO}}\ (\mu\text{s})}{58}$$
  * So sánh phương pháp đo bằng **ngắt phần cứng (`attachInterrupt` chế độ `CHANGE`)** (không tốn chu kỳ chờ của CPU) với hàm `pulseIn()` truyền thống (gây treo vòng lặp tới `30 ms`).
* **Động cơ RC Servo SG90 & Giao tiếp màn hình LCD 16x2 I2C:** Nguyên lý điều chế độ rộng xung PWM chu kỳ `20 ms` (`50 Hz`) để điều khiển góc quay thanh chắn từ `0°` (Đóng) đến `90°` (Mở), và giao thức I2C 2 dây (`SDA`, `SCL` ở địa chỉ `0x27`) giúp tiết kiệm chân GPIO.

### 2.4. Giao thức truyền thông MQTT (Message Queuing Telemetry Transport)
* Mô hình **Publish / Subscribe** qua trung gian **MQTT Broker**.
* Ý nghĩa và cách vận dụng các tính năng cốt lõi của MQTT trong đề tài:
  * **Wildcard (`+`):** Giúp Node-RED chỉ cần đăng ký 1 mẫu topic `huit/nhom19/parking/+/slot/+/state` là quản lý được $N$ ô đỗ của nhiều bãi xe khác nhau.
  * **Quality of Service (QoS 0 và QoS 1):** Dùng `QoS 0` cho bản tin nhịp tim (`/heartbeat`) để tối ưu băng thông; dùng `QoS 1` (At least once) cho toàn bộ bản tin trạng thái ô đỗ, sự kiện vào/ra và lệnh điều khiển để đảm bảo không thất lạc dữ liệu.
  * **Retained Message:** Lưu giữ trạng thái mới nhất của từng ô (`/slot/{id}/state`), tổng quan (`/summary`), trạng thái cổng (`/gate/state`) và kết nối (`/online`) trên Broker.
  * **Last Will and Testament (LWT):** Tự động phát thông báo `offline` ngay khi thiết bị mất kết nối đột ngột.

### 2.5. Nền tảng Node-RED và Môi trường mô phỏng Wokwi / PlatformIO
* Giới thiệu công cụ lập trình luồng sự kiện (Flow-based Programming) **Node-RED**, cơ chế lưu trữ trạng thái hai tầng (`localfilesystem` và `memory`) và môi trường biên dịch **PlatformIO** kết hợp trình mô phỏng phần cứng **Wokwi**.

---

# CHƯƠNG 3: PHÂN TÍCH VÀ THIẾT KẾ HỆ THỐNG

### 3.1. Phân tích yêu cầu hệ thống (Functional & Non-Functional Requirements)
* **Yêu cầu chức năng:** Quản lý độc lập trạng thái $N$ ô đỗ; tự động đóng/mở Barie theo cảm biến; hiển thị tại chỗ trên LCD/LED/Buzzer; giám sát, cảnh báo và điều khiển từ xa trên Web Dashboard; ghi nhật ký CSV.
* **Yêu cầu phi chức năng:**
  * **Tính thời gian thực:** Độ trễ từ lúc cảm biến thay đổi đến khi LED/Barie phản hồi `< 350 ms`.
  * **Tính an toàn (Fail-safe & Anti-pinch):** Không mở cổng khi bãi đầy; không hạ thanh chắn khi còn xe ở cổng; từ chối lệnh điều khiển sai mã xác thực `token`.
  * **Khả năng chịu lỗi mạng:** Lưu tạm tối đa 16 sự kiện vào Ring Buffer khi mất mạng và tự động đồng bộ lại khi có mạng.

### 3.2. Thiết kế kiến trúc tổng thể 4 tầng và luồng dữ liệu
(Chèn Sơ đồ kiến trúc 4 tầng từ mục 2 của `README.md` và Sơ đồ tuần tự Sequence Diagram luồng xe vào/ra từ mục 1.3 của `HuongDan_KhacPhuc_KienTruc.md`).

### 3.3. Thiết kế phần cứng Tầng 1 và Sơ đồ đấu nối chân (Pinout & Wiring)
(Chèn ảnh chụp sơ đồ `diagram.json` trên Wokwi và Bảng đấu nối chân chi tiết):
* Trình bày rõ sơ đồ nối dây của 8 cụm linh kiện với ESP32:
  * **3 Cảm biến ô đỗ (`sw_slot1..3`):** Nối chân `GPIO 12, 14, 27` (chân giữa `2` vào GPIO, chân phải `3` xuống `GND`, sử dụng điện trở kéo lên nội `INPUT_PULLUP` để đảm bảo trạng thái khởi động mặc định luôn ở mức `HIGH` – **Trống 3/3**).
  * **3 Đèn LED chỉ thị (`led_slot1..3`):** Nối chân `GPIO 26, 32, 33` xuống `GND`.
  * **Cảm biến siêu âm `HC-SR04`:** `TRIG` $\rightarrow$ `GPIO 5`, `ECHO` $\rightarrow$ `GPIO 18`.
  * **Động cơ Servo Barie `SG90`:** `PWM` $\rightarrow$ `GPIO 15`.
  * **Màn hình `LCD 16x2 I2C`:** `SDA` $\rightarrow$ `GPIO 21`, `SCL` $\rightarrow$ `GPIO 22`.
  * **Còi báo hiệu `Buzzer`:** Cực dương $\rightarrow$ `GPIO 25`.

### 3.4. Thiết kế hợp đồng dữ liệu MQTT (Topic Hierarchy & JSON Payload Schema)
(Chèn Bảng danh sách 8 MQTT Topics từ `README.md` / `HuongDan_KhacPhuc_KienTruc.md` kèm giải thích chi tiết cấu trúc JSON Payload và bảng so sánh băng thông giữa thiết kế Per-Slot ~45 byte so với thiết kế gộp gói tin cũ).

### 3.5. Thiết kế máy trạng thái và lưu đồ thuật toán
Trình bày 3 lưu đồ / máy trạng thái cốt lõi:
1. **Máy trạng thái Quét và Chống dội Cảm biến Ô đỗ (`slot_manager`):**
   * `TRỐNG (occupied = false)` $\xrightarrow{\text{LOW ổn định } \ge 300\text{ms}}$ `CÓ XE (occupied = true)` $\rightarrow$ Bật LED + Cập nhật LCD + Gửi `/slot/{id}/state` + Gọi `gate_notifySlotOccupied(id)`.
   * `CÓ XE (occupied = true)` $\xrightarrow{\text{HIGH ổn định } \ge 300\text{ms}}$ `TRỐNG (occupied = false)` $\rightarrow$ Tắt LED + Cập nhật LCD + Gửi `/slot/{id}/state` + Gọi `gate_notifySlotFreed(id)`.
2. **Máy trạng thái Điều khiển Cổng Barie và Chống kẹp (`gate_controller`):**
   * `CLOSED (0°)` $\xrightarrow{\text{Siêu âm < 100cm / Cảm biến Ô / Lệnh ENTRY (khi available > 0)}}$ `OPEN (90°)`.
   * Khi đang ở `OPEN (90°)`: Nếu `carAtGate == true` (khoảng cách `< 100 cm`), liên tục đặt lại `openedAt = now` (giữ cổng mở chống kẹp). Khi xe đã qua cổng (`> 110 cm`) và đủ `3000 ms`, chuyển về `CLOSED (0°)`.
   * Nếu `available == 0` mà có yêu cầu vào cổng $\rightarrow$ Giữ nguyên `CLOSED (0°)` + Phát 3 tiếng bíp + Bắn sự kiện `DENIED_FULL`.
3. **Thuật toán Xử lý Luật tự động trên Middleware Node-RED:**
   * Lưu đồ Rule 1 (Khử trùng lặp sự kiện theo `id = bootId-seq`, cộng bộ đếm `totalIn`/`totalOut`, cập nhật biểu đồ giờ và ghi file CSV).
   * Lưu đồ Rule 2 (Hẹn giờ 30 giây khi `available == 0`, tự hủy nếu có chỗ trống trước 30 giây, phát cảnh báo `FULL_ALERT` khi vượt ngưỡng).

---

# CHƯƠNG 4: TRIỂN KHAI VÀ XÂY DỰNG HỆ THỐNG

(Gợi ý tên chương đầy đủ: **CHƯƠNG 4: TRIỂN KHAI HỆ THỐNG PHẦN CỨNG MÔ PHỎNG, FIRMWARE VÀ ỨNG DỤNG**)

### 4.1. Tổ chức cấu trúc mã nguồn dự án
Trình bày cây thư mục dự án (`include/`, `src/`, `nodered/`, `logs/`, `demo/`, `diagram.json`, `platformio.ini`, `wokwi.toml`) và nguyên tắc tách module C++ giao tiếp qua con trỏ hàm (Callback) giúp tách biệt hoàn toàn tầng nghiệp vụ phần cứng và tầng truyền thông mạng.

### 4.2. Xây dựng Firmware ESP32 trên PlatformIO (Tầng 1 & Tầng 2)
Trình bày kèm trích dẫn các đoạn mã nguồn tiêu biểu và giải thích:
1. **Cấu hình mở rộng $N$ ô đỗ (`include/config.h`):**
   * Khai báo mảng hằng `SLOT_SENSOR_PINS[] = {12, 14, 27}` và `SLOT_LED_PINS[] = {26, 32, 33}` kèm kiểm tra lúc biên dịch `static_assert`.
2. **Module Quản lý Ô đỗ (`src/slot_manager.cpp`):**
   * Cấu trúc dữ liệu `struct Slot`, hàm đọc mức logic thật `readSensor()` và vòng lặp chống dội `slotManager_update()` chỉ kích hoạt callback cho đúng ô thay đổi.
3. **Module Điều khiển Cổng & Siêu âm Ngắt (`src/gate_controller.cpp`):**
   * Hàm phục vụ ngắt `IRAM_ATTR onEchoChange()`, logic vùng trễ ngưỡng siêu âm (`THRESHOLD_DIST` + `DIST_HYSTERESIS`), logic chống kẹp xe (Anti-pinch) và đồng bộ đóng/mở cổng theo sự kiện cảm biến ô đỗ.
4. **Module Hiển thị Tại chỗ Phi chặn (`src/display.cpp`):**
   * Kỹ thuật ghi đè từng vùng ký tự trên LCD 16x2 bằng `snprintf` và `lcd.setCursor()` thay vì `lcd.clear()`, cùng máy trạng thái điều khiển còi Buzzer không dùng `delay()`.
5. **Module Truyền thông MQTT Đa nhân & Ring Buffer (`src/network_mqtt.cpp`):**
   * Khởi tạo tác vụ `xTaskCreatePinnedToCore(netWorkerTask, ..., 0)` trên Core 0, cơ chế bảo vệ hàng đợi `outbox[16]` và `eventQueue[16]` bằng `netMutex`, kiểm tra khóa `CMD_AUTH_TOKEN` và trả gói tin `ACK`.

### 4.3. Xây dựng Luồng xử lý Middleware trên Node-RED (Tầng 3)
(Chèn ảnh chụp sơ đồ Flow trên `http://localhost:1880` và giải thích cấu hình từng cụm Node):
* Cấu hình lưu trữ bền vững trong `nodered/settings.js` (`contextStorage: default = localfilesystem, memory = memory`).
* Triển khai node `Cập Nhật Đúng 1 Ô (Delta)` và `Cập Nhật KPI Tổng Quan`: cách tách `lotId`, `slotId` từ topic wildcard và tự động đồng bộ số chỗ trống với trạng thái thực tế của các ô đỗ.
* Triển khai node `Rule 1: Đếm Sự Kiện Thật & Ghi Log` nối vào node `Ghi logs/parking_events.csv`.
* Triển khai node `Rule 2: Timer Bãi Đầy > 30s` và node `Kiểm Tra Quá Hạn 60s (Watchdog)` kết hợp `Xử Lý LWT`.
* Triển khai cặp node `Tạo Lệnh (reqId + Timeout 5s)` và `Đối Chiếu Phản Hồi ACK` đo thời gian phản hồi thực tế tính bằng `ms`.

### 4.4. Xây dựng Giao diện Web Dashboard và Mô phỏng 3D (Tầng 4)
(Chèn ảnh chụp giao diện `http://localhost:1880/ui` và `demo/demo_3D.html`):
* Thiết kế giao diện `ui_template` đáp ứng (Responsive), hỗ trợ chuyển đổi chế độ Sáng/Tối (Light/Dark Mode), cập nhật từng phần tử DOM theo thời gian thực qua Websocket mà không cần tải lại trang.
* Trình bày các khu vực chức năng: Thanh trạng thái kết nối, Vòng tròn tiến độ chỗ trống, Sơ đồ bãi xe động kèm mô hình thanh chắn Barie, Biểu đồ công suất & lượt xe theo giờ, Bảng điều khiển cổng từ xa và Danh sách nhật ký sự kiện có bộ lọc (`Tất cả / Vào / Ra / Cảnh báo`).

---

# CHƯƠNG 5: KIỂM THỬ, KẾT QUẢ NGHIỆM THU VÀ ĐÁNH GIÁ

### 5.1. Môi trường và phương pháp kiểm thử
* **Môi trường kiểm thử:**
  * Thiết bị biên (Tầng 1 & 2): Mô phỏng trên VS Code Wokwi Simulator chạy firmware biên dịch từ PlatformIO (`espressif32 @ 7.1.3`).
  * Máy chủ trung gian & Ứng dụng (Tầng 2, 3 & 4): MQTT Broker `broker.hivemq.com:1883`, Node-RED `v5.0.8` trên Node.js `v24.14.0`, trình duyệt Web tại `http://localhost:1880/ui`.
* **Phương pháp kiểm thử:** Kiểm thử hộp đen (Black-box) kết hợp kiểm thử tích hợp hai chiều End-to-End (Uplink & Downlink) trên 8 kịch bản tiêu chuẩn và bất thường.

### 5.2. Kịch bản và Bảng kết quả kiểm thử chi tiết (Test Matrix)
(Chèn bảng kết quả kiểm thử dưới đây kèm ảnh chụp màn hình minh chứng cho từng kịch bản):

| Mã TC | Tên kịch bản kiểm thử | Thao tác thực hiện (Input) | Kết quả kỳ vọng (Expected Output) | Kết quả thực tế & Thông số đo | Đánh giá |
| :---: | :--- | :--- | :--- | :--- | :---: |
| **TC01** | Khởi động & Đồng bộ trạng thái ban đầu | Bật Node-RED và nhấn Start Simulation trên Wokwi (3 công tắc ở vị trí bên trái) | LCD hiện `Con cho: 3/3`, dòng 2 hiện `---`, 3 đèn LED tắt. Dashboard báo `Trực tuyến`, `Còn 3 chỗ trống`, cả 3 ô màu xanh. | Đồng bộ hoàn tất sau ~3.2s kết nối Wi-Fi/MQTT; không có hiện tượng tự báo đầy bãi. | **ĐẠT (PASS)** |
| **TC02** | Xe vào đỗ & Cập nhật Delta từng ô (Uplink) | Gạt công tắc `sw_slot1` rồi `sw_slot2` sang phải | Sau 300ms debounce: LED 1 & 2 sáng, Barie mở 90° trong 3s, ESP32 chỉ gửi gói `/slot/1/state` và `/slot/2/state`. Dashboard đổi đúng Ô 1, Ô 2 sang màu đỏ, `Tổng lượt vào` tăng +2. | Kích thước gói tin `/slot/{id}/state` chỉ ~43 byte; giao diện cập nhật tức thì `< 200ms`. | **ĐẠT (PASS)** |
| **TC03** | Phát hiện xe tại cổng & Chống kẹp (Anti-pinch) | Kéo thanh trượt siêu âm `HC-SR04` xuống `45 cm` (`< 100 cm`) và giữ trong 6 giây | Barie mở 90° ngay khi khoảng cách `< 100 cm` và giữ nguyên trạng thái mở suốt 6 giây (không đóng sau 3s). Khi kéo lên `150 cm`, sau 3s Barie mới đóng. | Barie giữ mở an toàn tuyệt đối suốt thời gian xe đứng dưới cổng, đóng chính xác sau 3.0s khi xe thoát. | **ĐẠT (PASS)** |
| **TC04** | Giải phóng ô đỗ khi xe rời bãi | Gạt công tắc `sw_slot1` từ phải về trái | LED 1 tắt ngay, LCD tăng lên `Con cho: 2/3` (`-X-`), Barie mở 90° cho xe ra, Dashboard chuyển Ô 1 về màu xanh và `Tổng lượt ra` tăng +1. | Ô đỗ giải phóng ngay lập tức, sự kiện `EXIT (Cảm biến IR Ô 1)` được ghi vào `parking_events.csv`. | **ĐẠT (PASS)** |
| **TC05** | Fail-safe từ chối mở cổng khi bãi đầy (Rule 1) | Gạt cả 3 công tắc sang phải (`0/3` chỗ trống), sau đó kéo siêu âm `< 100 cm` hoặc bấm `Mở cổng vào` trên Dashboard | Barie kiên quyết giữ đóng (`0°`), còi Buzzer kêu 3 tiếng bíp, ESP32 phát sự kiện `DENIED_FULL` và trả ACK `Từ chối (Bãi đã đầy)`. | Cả kiểm tra tại biên (ESP32) lẫn từ xa đều từ chối mở cổng, hiện thông báo đỏ trên Dashboard. | **ĐẠT (PASS)** |
| **TC06** | Cảnh báo bãi đầy kéo dài > 30 giây (Rule 2) | Giữ cả 3 ô có xe liên tục trên 30 giây; và thử trường hợp có 1 xe ra ở giây thứ 15 | Nếu xe ra ở giây 15: hủy hẹn giờ, không báo động. Nếu đầy đủ 30 giây: bật Popup & phát bản tin `/alert` cảnh báo bãi đầy quá 30 giây. | Bộ hẹn giờ 30s hoạt động chính xác, chống cảnh báo giả khi xe chỉ đầy thoáng qua. | **ĐẠT (PASS)** |
| **TC07** | Điều khiển cổng từ xa & Đo độ trễ ACK (Downlink) | Khi bãi còn chỗ, bấm nút `Mở cổng vào`, `Mở cổng ra`, `Đóng cổng` trên Web Dashboard | ESP32 xác thực `token`, thực thi quay Servo Barie và trả bản tin `/gate/cmd/ack` khớp `reqId`. Dashboard hiển thị thời gian phản hồi (`ms`). | Thực thi thành công 100%, thời gian phản hồi ACK trung bình đạt `35 ms – 85 ms`. | **ĐẠT (PASS)** |
| **TC08** | Kịch bản bất thường: Mất kết nối thiết bị (Abnormal) | Đang chạy bình thường, bấm nút **Stop** mô phỏng trên Wokwi | Broker phát bản tin LWT `/online = offline`. Dashboard lập tức chuyển sang `Mất kết nối`, hiện Banner cảnh báo đỏ và khóa các nút điều khiển. | Phát hiện mất kết nối ngay lập tức qua LWT và Watchdog, khóa an toàn bảng điều khiển. | **ĐẠT (PASS)** |

### 5.3. Đánh giá hiệu năng và đối chiếu với chuẩn nghiệm thu
* **Đánh giá hiệu năng truyền thông:** Khi không có sự kiện xe vào/ra, lưu lượng mạng gần như bằng 0 (chỉ có gói `/heartbeat` nhẹ mỗi 5 giây), giảm hơn 90% số lượng bản tin dư thừa so với phương pháp gửi định kỳ mỗi 2 giây.
* **Đối chiếu với Bảng kiểm nghiệm thu (Checklist Deliverables & Rubric 100 điểm):** Hệ thống hoàn thành đầy đủ 100% các yêu cầu bắt buộc từ mô phỏng Tầng 1, truyền thông MQTT Tầng 2, 02 Automation Rules + 01 Abnormal Scenario + CSV Logging ở Tầng 3, đến giao diện Web Dashboard & điều khiển Downlink có phản hồi ACK ở Tầng 4.

### 5.4. Kết luận và hướng phát triển
* **Kết luận:** Đồ án đã xây dựng thành công hệ thống Bãi đỗ xe mini thông minh theo kiến trúc 4 tầng IoT hiện đại, giải quyết triệt để bài toán đồng bộ trạng thái thật từ cảm biến, chống kẹp xe tại cổng, chống quá tải gói tin và hỗ trợ mở rộng linh hoạt quy mô bãi đỗ.
* **Hướng phát triển:**
  1. Tích hợp module camera `ESP32-CAM` thực hiện nhận diện biển số tự động (ALPR) kết hợp thẻ từ RFID để định danh chủ xe.
  2. Chuyển đổi cơ sở dữ liệu nhật ký từ CSV sang SQLite/PostgreSQL và xây dựng tính năng đặt chỗ đỗ xe trước (Reservation) kèm thanh toán QR tự động.

---

# TÀI LIỆU THAM KHẢO (CHUẨN IEEE – KHÔNG IN NGHIÊNG)

(Lưu ý khi đưa vào Word: Giữ cỡ chữ 13 pt, giãn dòng 1.5, chữ màu đen hoàn toàn và không in nghiêng tên sách/tạp chí theo đúng quy định định dạng của báo cáo; trong nội dung Chương 1–4 chèn ký hiệu trích dẫn `[1]`, `[2]`... tương ứng).

[1] Espressif Systems, "ESP32 Series Datasheet," Version 4.3, Espressif Systems, Shanghai, China, 2023. [Online]. Available: https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf

[2] A. Banks and R. Gupta, "MQTT Version 3.1.1," OASIS Standard, Oct. 2014. [Online]. Available: http://docs.oasis-open.org/mqtt/mqtt/v3.1.1/os/mqtt-v3.1.1-os.html

[3] A. Al-Fuqaha, M. Guizani, M. Mohammadi, M. Aledhari, and M. Ayyash, "Internet of Things: A Survey on Enabling Technologies, Protocols, and Applications," IEEE Communications Surveys & Tutorials, vol. 17, no. 4, pp. 2347–2376, Fourthquarter 2015, doi: 10.1109/COMST.2015.2444095.

[4] T. Lin, H. Rivano, and F. Le Mouël, "A Survey of Smart Parking Solutions," IEEE Transactions on Intelligent Transportation Systems, vol. 18, no. 12, pp. 3229–3253, Dec. 2017, doi: 10.1109/TITS.2017.2685143.

[5] Amazon Web Services, "Mastering the FreeRTOS Real Time Kernel: A Hands-On Tutorial Guide," FreeRTOS.org, 2023. [Online]. Available: https://www.freertos.org/Documentation/RTOS_book.html

[6] OpenJS Foundation, "Node-RED Documentation: Flow-Based Programming for the Internet of Things," NodeRED.org, 2024. [Online]. Available: https://nodered.org/docs/

[7] CodeMagic Ltd., "Wokwi Documentation: Online Electronics and IoT Simulator for ESP32 and Arduino," Wokwi.com, 2024. [Online]. Available: https://docs.wokwi.com/

[8] B. Blanchon, "ArduinoJson: Efficient JSON Serialization for Embedded C++," Version 7 Documentation, 2024. [Online]. Available: https://arduinojson.org/

---

# PHỤ LỤC GỢI Ý ĐƯA VÀO CUỐI BÁO CÁO WORD

* **Phụ lục A:** Toàn bộ sơ đồ `diagram.json` và cấu hình `platformio.ini`.
* **Phụ lục B:** Mã nguồn các module Firmware ESP32 (`config.h`, `slot_manager.cpp`, `gate_controller.cpp`, `display.cpp`, `network_mqtt.cpp`, `main.cpp`).
* **Phụ lục C:** Sơ đồ và mã JSON của Node-RED Flow (`nodered/flows.json`) cùng trích xuất dữ liệu thực tế từ `logs/parking_events.csv`.
