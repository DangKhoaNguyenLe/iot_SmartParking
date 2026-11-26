# Hướng dẫn thực hiện Đề tài 13 – Bãi đỗ xe mini thông minh (IoT 4 tầng) trên VS Code

> Mục tiêu: làm **đủ yêu cầu Pass + điểm tối đa phần mô phỏng**, theo đúng kiến trúc 4 tầng, 2 automation rule bắt buộc, 1 kịch bản bất thường, luồng uplink + downlink.
> Phần cứng thật là **tùy chọn** (xem mục 9).

---

## 0. Tổng quan: cái gì chạy ở đâu

```
[TẦNG 1 – Sensing]          [TẦNG 2 – Network]        [TẦNG 3 – Middleware]          [TẦNG 4 – Application]
Wokwi (trong VS Code)       Wi-Fi + MQTT              Broker + Node-RED (máy bạn)    Node-RED Dashboard / Telegram
ESP32 + 3 IR + HC-SR04  ──►  publish  ──────────────►  MQTT Broker  ──► Node-RED  ──►  Gauge / LED / nút / cảnh báo
Servo barie + LCD       ◄──  subscribe ◄─────────────  (gate/command)  ◄─ rules   ◄──  nút "Mở/Đóng barie"
```

**Ai quyết định cái gì (giữ nhất quán với slide 13, 16, 17):**

| Việc | Nơi xử lý |
|---|---|
| Đọc IR, đo khoảng cách, đếm chỗ trống, mở barie khi *có xe + còn chỗ*, tự đóng | **ESP32** (edge, an toàn cả khi mất mạng) |
| Nhận lệnh thủ công, **từ chối OPEN khi bãi đầy** (fail-safe) | ESP32 *và* Node-RED (kiểm tra 2 lớp) |
| Rule 1: đếm lượt vào/ra, ghi log, validate lệnh điều khiển | **Node-RED** |
| Rule 2: bãi đầy kéo dài quá ngưỡng → cảnh báo | **Node-RED** |
| Abnormal: ESP32 mất tín hiệu → báo "mất kết nối" | **Node-RED** (heartbeat) + MQTT Last Will |

### Bảng MQTT topics (thống nhất cho code, báo cáo, slide)

`ROOT` = `huit/nhom19/parking` (tiền tố riêng để không đụng nhóm khác khi dùng broker công cộng; trong báo cáo có thể ghi rút gọn `parking/...` kèm chú thích tiền tố).

| Topic | Hướng | Payload mẫu | Retain | Ý nghĩa |
|---|---|---|---|---|
| `ROOT/status` | ESP32 → Broker | `{"slot1":0,"slot2":1,"slot3":0,"free":2,"gate":"CLOSED","dist":35}` | không | Telemetry mỗi 2 s + khi có thay đổi (**uplink**) |
| `ROOT/gate/status` | ESP32 → Broker | `OPEN` / `CLOSED` | **có** | Trạng thái barie |
| `ROOT/gate/command` | Node-RED → ESP32 | `OPEN` / `CLOSE` | **không** | Lệnh điều khiển (**downlink**) |
| `ROOT/event` | ESP32 → Broker | `OPEN_DENIED_FULL`, `CLOSE_BLOCKED_CAR` | không | Sự kiện từ chối (fail-safe) |
| `ROOT/online` | ESP32 → Broker | `online` / `offline` (Last Will) | **có** | Trạng thái kết nối thiết bị |
| `ROOT/alert` | Node-RED → Broker/Dashboard | `Bãi xe đã đầy quá 30 giây` | không | Cảnh báo Rule 2 / abnormal |

> Quy tắc: lệnh điều khiển **không retain**, nếu không broker sẽ phát lại lệnh cũ mỗi lần ESP32 kết nối lại.

---

## 1. Chuẩn bị môi trường VS Code

### 1.1 Cài đặt phần mềm
| Công cụ | Dùng cho | Ghi chú |
|---|---|---|
| VS Code | IDE chính | |
| Extension **PlatformIO IDE** | build firmware ESP32 | khởi động lại VS Code sau khi cài |
| Extension **Wokwi Simulator** | chạy mô phỏng trong VS Code | cần license (xem 1.2) |
| Node.js **LTS (≥ 18)** | chạy Node-RED | kiểm tra: `node -v` |
| Mosquitto (tùy chọn) | broker cục bộ (xem 4.1) | |
| MQTTX hoặc MQTT Explorer | soi/gửi thử MQTT | giúp tách lỗi tầng 2 và tầng 3 |
| Extension *Draw.io Integration* (tùy chọn) | vẽ sơ đồ kiến trúc 4 tầng ngay trong VS Code | deliverable số 2 |

### 1.2 License Wokwi cho VS Code
1. `F1` → **Wokwi: Request a New License** → *Get your license* → xác nhận ở trình duyệt và VS Code.
2. Tài liệu hiện nêu extension là sản phẩm thương mại có **thời gian dùng thử/miễn phí có điều kiện**, và một số hướng dẫn ghi license tự hết hạn sau ~30 ngày. **Hãy kiểm tra lại điều kiện tại docs.wokwi.com ở thời điểm làm bài** và xin license sớm (Tuần 2) kẻo kẹt đúng lúc demo.
3. **Phương án dự phòng:** Wokwi bản web (wokwi.com) vẫn mô phỏng được cùng `diagram.json` + `main.cpp`; dùng link project đó làm deliverable "link Wokwi" (checklist mục 7). Làm theo VS Code là chính, web là backup.

### 1.3 Cấu trúc repo (3 thành viên dùng chung 1 Git repo)
```
parking-iot/
├─ firmware/                 # PlatformIO + Wokwi  (Tầng 1–2)
│  ├─ src/main.cpp
│  ├─ platformio.ini
│  ├─ diagram.json
│  └─ wokwi.toml
├─ nodered/                  # userDir của Node-RED (Tầng 3–4)
│  ├─ flows.json
│  └─ settings.js
├─ broker/mosquitto.conf     # nếu dùng broker cục bộ
├─ docs/                     # sơ đồ, ảnh chụp, video, báo cáo
├─ test/test-matrix.md       # bảng kiểm thử (mục 7)
└─ .gitignore
```

`.gitignore` (**quan trọng – không đẩy token Telegram lên Git**):
```
firmware/.pio/
nodered/node_modules/
nodered/*_cred.json
nodered/.config*.json
nodered/.npm/
```

**Quy ước Git:** mỗi người một nhánh theo tầng (`sv1-sensing`, `sv2-middleware`, `sv3-app`), merge vào `main` sau mỗi milestone (W2/W4/W6/W8); commit nhỏ, ghi rõ tuần (`W3: debounce IR`). Mỗi người cần có commit riêng làm **bằng chứng đóng góp cá nhân**.

---

## 2. TẦNG 1 – SENSING / PHYSICAL (Tuần 2–3)

### 2.1 Tạo project PlatformIO
1. PlatformIO Home → **New Project**: Board *Espressif ESP32 Dev Module*, Framework *Arduino*, đặt thư mục `firmware/`.
2. `platformio.ini`:
```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    knolleary/PubSubClient
    madhephaestus/ESP32Servo
    marcoschwartz/LiquidCrystal_I2C
    bblanchon/ArduinoJson@^7
```
> Sau khi build thành công, **ghim phiên bản** (ví dụ `knolleary/PubSubClient@^2.8`) để cả nhóm build giống nhau.

3. `wokwi.toml` (đường dẫn phải khớp tên env `esp32dev`):
```toml
[wokwi]
version = 1
firmware = '.pio/build/esp32dev/firmware.bin'
elf = '.pio/build/esp32dev/firmware.elf'
```

### 2.2 Sơ đồ đấu nối trong Wokwi

| Linh kiện (part Wokwi) | Chân linh kiện | Nối tới ESP32 |
|---|---|---|
| Slide switch #1 (giả lập IR ô 1) | chân giữa (common) | GPIO **34** |
| Slide switch #2 (IR ô 2) | common | GPIO **35** |
| Slide switch #3 (IR ô 3) | common | GPIO **32** |
| Cả 3 switch | 2 chân ngoài | một chân → **3V3**, một chân → **GND** |
| HC-SR04 (`wokwi-hc-sr04`) | VCC / GND | 5V / GND |
| | TRIG / ECHO | GPIO **26** / GPIO **27** |
| Servo (`wokwi-servo`) | PWM / V+ / GND | GPIO **25** / 5V / GND |
| LCD 16x2 I2C (`wokwi-lcd1602`, thuộc tính `pins: i2c`) | SDA / SCL / VCC / GND | GPIO **21** / **22** / 5V / GND |

**Vì sao dùng slide switch cho IR?** Thư viện Wokwi không có sẵn module cảm biến vật cản IR giống ngoài đời (theo hiểu biết của mình; hãy kiểm tra lại danh sách part). Module IR thật xuất ra mức số HIGH/LOW, nên công tắc gạt cấp đúng mức số đó là mô phỏng hợp lệ — **ghi rõ điều này trong báo cáo**.

**Vì sao nối công tắc giữa 3V3 và GND (không dùng `INPUT_PULLUP`)?** GPIO 34 và 35 của ESP32 là chân **chỉ-input, không có pull-up nội**. Nối cố định 3V3/GND thì chân luôn có mức xác định.

Cách tạo diagram nhanh: mở `diagram.json` trong VS Code (extension Wokwi hiển thị sơ đồ), nhấn **+** thêm part, kéo dây theo bảng. Bản khởi đầu (tên chân có thể cần chỉnh theo tooltip khi di chuột lên chân — nếu Wokwi báo lỗi pin thì sửa tên chân đó):
```json
{
  "version": 1,
  "author": "Nhom19",
  "editor": "wokwi",
  "parts": [
    { "type": "board-esp32-devkit-c-v4", "id": "esp", "top": 0, "left": 0, "attrs": {} },
    { "type": "wokwi-slide-switch", "id": "sw1", "top": -60, "left": -120, "attrs": {} },
    { "type": "wokwi-slide-switch", "id": "sw2", "top": -20, "left": -120, "attrs": {} },
    { "type": "wokwi-slide-switch", "id": "sw3", "top": 20,  "left": -120, "attrs": {} },
    { "type": "wokwi-hc-sr04", "id": "ultra", "top": -120, "left": 150, "attrs": {} },
    { "type": "wokwi-servo", "id": "servo", "top": -120, "left": 300, "attrs": {} },
    { "type": "wokwi-lcd1602", "id": "lcd", "top": 120, "left": 250, "attrs": { "pins": "i2c" } }
  ],
  "connections": [
    ["esp:TX", "$serialMonitor:RX", "", []],
    ["esp:RX", "$serialMonitor:TX", "", []],
    ["sw1:2", "esp:34", "green", []], ["sw1:1", "esp:3V3", "red", []],   ["sw1:3", "esp:GND.1", "black", []],
    ["sw2:2", "esp:35", "green", []], ["sw2:1", "esp:3V3", "red", []],   ["sw2:3", "esp:GND.1", "black", []],
    ["sw3:2", "esp:32", "green", []], ["sw3:1", "esp:3V3", "red", []],   ["sw3:3", "esp:GND.1", "black", []],
    ["ultra:VCC", "esp:5V", "red", []], ["ultra:GND", "esp:GND.2", "black", []],
    ["ultra:TRIG", "esp:26", "green", []], ["ultra:ECHO", "esp:27", "green", []],
    ["servo:V+", "esp:5V", "red", []], ["servo:GND", "esp:GND.2", "black", []], ["servo:PWM", "esp:25", "green", []],
    ["lcd:VCC", "esp:5V", "red", []], ["lcd:GND", "esp:GND.3", "black", []],
    ["lcd:SDA", "esp:21", "green", []], ["lcd:SCL", "esp:22", "green", []]
  ]
}
```
Nếu gạt công tắc mà giá trị đảo ngược so với mong đợi, đổi hằng `IR_OCCUPIED` trong code (không cần đi dây lại).

### 2.3 Làm theo thứ tự (đừng viết hết một lần)
1. **Sketch test từng sensor** (Tuần 2): in `digitalRead` của 3 switch ra Serial; in khoảng cách HC-SR04 (click vào sensor trên Wokwi để đổi khoảng cách); servo quay 0↔90; LCD in 2 dòng. Chụp màn hình/quay video đây là deliverable M1.
2. **Ghép logic** (Tuần 3): debounce IR → đếm chỗ → điều kiện barie → LCD. Chạy được **không cần mạng**.
3. **Calibration (Tuần 3):** ngưỡng `CAR_DIST_CM = 10`, thời gian mở `4 s`, debounce `200 ms` — ghi lại giá trị và lý do trong báo cáo (rubric chấm "firmware không hard-code 1 trường hợp").

---

## 3. TẦNG 2 – NETWORK / CONNECTIVITY (Tuần 4)

### 3.1 Wi-Fi trong Wokwi
Mạng ảo có sẵn: SSID `Wokwi-GUEST`, mật khẩu rỗng, kênh 6: `WiFi.begin("Wokwi-GUEST", "", 6);`. Extension VS Code có WiFi gateway cho phép ESP32 ảo ra Internet.

### 3.2 Chọn broker – hai phương án
| | A. Broker công cộng (`broker.hivemq.com:1883`) | B. Mosquitto cục bộ |
|---|---|---|
| Cài đặt | Không cần | Cần cài + cấu hình + mở firewall |
| Độ ổn định khi demo | Phụ thuộc Internet | Chủ động hơn |
| Kiểm thử "tắt broker" (slide 19, TC4) | Không tắt được → thay bằng *Stop/Start simulation* và ghi rõ trong báo cáo | **Làm đúng kịch bản** |
| Bảo mật | Ai cũng đọc được topic → **bắt buộc dùng `ROOT` riêng**, không gửi dữ liệu nhạy cảm | Tốt hơn |

**Khuyến nghị:** làm **A trước** để Tuần 4 đạt M2 nhanh; sang **B** ở Tuần 7–8 nếu muốn làm đúng TC4.

**Phương án B – cấu hình:**
`broker/mosquitto.conf` (Mosquitto 2.x mặc định *không* nhận kết nối từ ngoài localhost nếu thiếu `listener`):
```
listener 1883
allow_anonymous true
```
Chạy: `mosquitto -c broker/mosquitto.conf -v` (cho phép Mosquitto qua Windows Firewall). Từ ESP32 ảo, địa chỉ máy chủ **theo tài liệu Wokwi gateway là `host.wokwi.internal`** — hãy xác nhận trong docs.wokwi.com (mục WiFi/Gateway) rồi đổi `MQTT_HOST`. Nếu không kết nối được, quay về phương án A.

### 3.3 Firmware hoàn chỉnh (`firmware/src/main.cpp`)

Điểm đáng chú ý: kết nối lại MQTT **không chặn** vòng lặp; có **Last Will** (`online/offline`); **debounce** IR; barie **không đóng khi xe còn dưới cảm biến**; lệnh OPEN **bị từ chối khi bãi đầy**.

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

// ================= CẤU HÌNH =================
#define WIFI_SSID  "Wokwi-GUEST"
#define WIFI_PASS  ""
#define WIFI_CH    6
#define MQTT_HOST  "broker.hivemq.com"      // hoặc "host.wokwi.internal" (phương án B)
#define MQTT_PORT  1883
#define ROOT       "huit/nhom19/parking"    // đổi cho duy nhất

#define T_STATUS   ROOT "/status"
#define T_GATE_ST  ROOT "/gate/status"
#define T_GATE_CMD ROOT "/gate/command"
#define T_EVENT    ROOT "/event"
#define T_ONLINE   ROOT "/online"

const uint8_t IR_PIN[3] = {34, 35, 32};
const int      IR_OCCUPIED = LOW;           // module IR thật: LOW = có vật cản
const uint8_t  TRIG_PIN = 26, ECHO_PIN = 27, SERVO_PIN = 25;

const int GATE_OPEN_ANGLE = 90, GATE_CLOSED_ANGLE = 0;
const int CAR_DIST_CM = 10;                  // < 10 cm = có xe chờ ở cổng
const unsigned long GATE_OPEN_MS = 4000;     // giữ mở tối thiểu
const unsigned long DEBOUNCE_MS  = 200;
const unsigned long SENSE_MS     = 100;
const unsigned long PUBLISH_MS   = 2000;

// ================= ĐỐI TƯỢNG & TRẠNG THÁI =================
WiFiClient net;
PubSubClient mqtt(net);
Servo gate;
LiquidCrystal_I2C lcd(0x27, 16, 2);

bool occupied[3] = {false, false, false};
bool rawLast[3];
unsigned long rawChangedAt[3] = {0, 0, 0};
int  freeSlots = 3;
long distCm = 999;
bool gateOpen = false;
unsigned long gateOpenedAt = 0, lastSense = 0, lastPublish = 0, lastMqttTry = 0;
bool dirty = true;                           // có thay đổi cần publish/hiển thị

// ================= TIỆN ÍCH =================
void pub(const char* topic, const char* payload, bool retain = false) {
  if (mqtt.connected()) mqtt.publish(topic, payload, retain);
}

long readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 30000UL);   // timeout 30 ms
  if (us == 0) return 999;                               // không thấy vật
  return (long)(us * 0.0343 / 2.0);
}

void updateLcd() {
  lcd.setCursor(0, 0);
  lcd.print(freeSlots == 0 ? "BAI XE: DAY CHO " : "BAI XE MINI     ");
  lcd.setCursor(0, 1);
  lcd.print("Cho trong: "); lcd.print(freeSlots); lcd.print("/3  ");
}

void publishStatus() {
  JsonDocument doc;
  doc["slot1"] = occupied[0] ? 1 : 0;
  doc["slot2"] = occupied[1] ? 1 : 0;
  doc["slot3"] = occupied[2] ? 1 : 0;
  doc["free"]  = freeSlots;
  doc["gate"]  = gateOpen ? "OPEN" : "CLOSED";
  doc["dist"]  = distCm;
  char buf[160];
  size_t n = serializeJson(doc, buf, sizeof(buf));
  if (mqtt.connected()) mqtt.publish(T_STATUS, (const uint8_t*)buf, n, false);
}

void openGate() {
  gate.write(GATE_OPEN_ANGLE);
  gateOpen = true; gateOpenedAt = millis(); dirty = true;
  pub(T_GATE_ST, "OPEN", true);
}
void closeGate() {
  gate.write(GATE_CLOSED_ANGLE);
  gateOpen = false; dirty = true;
  pub(T_GATE_ST, "CLOSED", true);
}

// ================= NHẬN LỆNH (DOWNLINK) =================
void onMessage(char* topic, byte* payload, unsigned int len) {
  String cmd; for (unsigned int i = 0; i < len; i++) cmd += (char)payload[i];
  cmd.trim(); cmd.toUpperCase();
  if (String(topic) != T_GATE_CMD) return;

  if (cmd == "OPEN") {
    if (freeSlots > 0) openGate();
    else pub(T_EVENT, "OPEN_DENIED_FULL");          // fail-safe: bãi đầy không mở
  } else if (cmd == "CLOSE") {
    if (distCm >= CAR_DIST_CM) closeGate();
    else pub(T_EVENT, "CLOSE_BLOCKED_CAR");         // có xe dưới barie không đóng
  }
}

// ================= KẾT NỐI (KHÔNG CHẶN) =================
void mqttEnsure() {
  if (mqtt.connected() || millis() - lastMqttTry < 3000) return;
  lastMqttTry = millis();
  String id = "esp32-nhom19-" + String((uint32_t)esp_random(), HEX);
  // Last Will: nếu ESP32 rớt mạng đột ngột, broker tự phát "offline"
  if (mqtt.connect(id.c_str(), nullptr, nullptr, T_ONLINE, 0, true, "offline")) {
    mqtt.publish(T_ONLINE, "online", true);
    mqtt.subscribe(T_GATE_CMD);
    dirty = true;
    Serial.println("MQTT connected");
  } else {
    Serial.printf("MQTT failed rc=%d\n", mqtt.state());
  }
}

// ================= ĐỌC CẢM BIẾN =================
void readSlots() {
  unsigned long now = millis();
  for (int i = 0; i < 3; i++) {
    bool raw = (digitalRead(IR_PIN[i]) == IR_OCCUPIED);
    if (raw != rawLast[i]) { rawLast[i] = raw; rawChangedAt[i] = now; }
    if (now - rawChangedAt[i] >= DEBOUNCE_MS && occupied[i] != raw) {
      occupied[i] = raw; dirty = true;
    }
  }
  int f = 0; for (int i = 0; i < 3; i++) if (!occupied[i]) f++;
  if (f != freeSlots) { freeSlots = f; dirty = true; }
}

void setup() {
  Serial.begin(115200);
  for (int i = 0; i < 3; i++) { pinMode(IR_PIN[i], INPUT); rawLast[i] = (digitalRead(IR_PIN[i]) == IR_OCCUPIED); occupied[i] = rawLast[i]; }
  pinMode(TRIG_PIN, OUTPUT); pinMode(ECHO_PIN, INPUT);

  ESP32PWM::allocateTimer(0);
  gate.setPeriodHertz(50);
  gate.attach(SERVO_PIN, 500, 2400);
  gate.write(GATE_CLOSED_ANGLE);

  lcd.init(); lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("Dang ket noi... ");

  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CH);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) { delay(250); Serial.print("."); }
  Serial.println(WiFi.status() == WL_CONNECTED ? "\nWiFi OK" : "\nWiFi FAIL (chay offline)");

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(512);
  mqtt.setKeepAlive(15);
  readSlots(); updateLcd();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) { mqttEnsure(); mqtt.loop(); }

  unsigned long now = millis();
  if (now - lastSense >= SENSE_MS) {
    lastSense = now;
    readSlots();
    distCm = readDistanceCm();

    // Rule tại thiết bị (slide 16 – bước 4, 5)
    if (!gateOpen && distCm < CAR_DIST_CM && freeSlots > 0) openGate();
    if (gateOpen && now - gateOpenedAt >= GATE_OPEN_MS && distCm >= CAR_DIST_CM) closeGate();
  }

  if (dirty || now - lastPublish >= PUBLISH_MS) {
    if (dirty) updateLcd();
    publishStatus();
    lastPublish = now; dirty = false;
  }
}
```

### 3.4 Build & chạy mô phỏng
1. PlatformIO: **Build** (dấu ✓ ở thanh dưới) → phải tạo `.pio/build/esp32dev/firmware.bin/.elf`.
2. `F1` → **Wokwi: Start Simulator**. Mở Serial Monitor trong cửa sổ Wokwi: thấy `WiFi OK`, `MQTT connected`.
3. **Mỗi lần sửa code phải Build lại** rồi mới Start Simulator (Wokwi đọc file `.bin/.elf`).

### 3.5 Kiểm chứng Tầng 2 *trước khi* làm Node-RED
Dùng MQTTX/MQTT Explorer: kết nối cùng broker, subscribe `huit/nhom19/parking/#`.
- Thấy `status` mỗi 2 s, đổi khi gạt công tắc → **uplink OK**.
- Publish `OPEN` vào `.../gate/command` (retain **tắt**) → servo quay → **downlink OK**.
- Lưu lại ảnh chụp: đây là **log Publish + Subscribe** của mốc **M2 (Tuần 4)**.

---

## 4. TẦNG 3 – MIDDLEWARE (Tuần 5, 7)

### 4.1 Cài & chạy Node-RED với userDir nằm trong repo
```bash
npm install -g --unsafe-perm node-red
cd parking-iot
node-red -u nodered            # mở http://localhost:1880
```
Cài palette (Menu → Manage palette → Install, hoặc chạy trong `nodered/`):
```bash
cd nodered
npm install node-red-dashboard node-red-contrib-ui-led
# tùy chọn: npm install node-red-contrib-telegrambot
```
> Nếu `node-red-dashboard` lỗi tương thích với bản Node-RED mới, dùng Dashboard 2.0 (`@flowfuse/node-red-dashboard`); khái niệm giống nhau, đổi tên widget.
> Soạn code các *Function node* trong VS Code (dễ đọc diff), rồi dán vào node; **Export flows** về `nodered/flows.json` cuối mỗi buổi để commit (deliverable "Node-RED flow").

### 4.2 Cấu hình broker trong Node-RED
Thêm node **mqtt in**, bấm bút chì cấu hình *Server*: `broker.hivemq.com` (hoặc `localhost`), port `1883`, Client ID **khác** client ID của ESP32, Keep-alive 30 s.

### 4.3 Các node & flow

**Luồng A – nhận telemetry (uplink)**
`mqtt in (ROOT/status, output: parsed JSON)` → `function: Xử lý trạng thái` → các widget Tầng 4 + nhánh Rule 1/Rule 2.

*Function "Xử lý trạng thái"* (6 outputs):
```js
const s = msg.payload;                 // {slot1,slot2,slot3,free,gate,dist}
flow.set('lastSeen', Date.now());      // dùng cho heartbeat
flow.set('free', s.free);              // dùng cho validate lệnh
return [
  { payload: s.free },                 // 1 → gauge
  { payload: s.slot1 === 0 },          // 2 → LED ô 1 (true = trống = xanh)
  { payload: s.slot2 === 0 },          // 3 → LED ô 2
  { payload: s.slot3 === 0 },          // 4 → LED ô 3
  { payload: s.gate },                 // 5 → text barie
  { payload: s },                      // 6 → Rule 1 (log) & Rule 2 (đầy lâu)
];
```

**Rule 1 – Đếm lượt vào/ra & ghi log (lịch sử sự kiện)**
`output 6` → `function: Log vào/ra` → `file (append: ./logs/parking_log.csv)`
```js
const prev = context.get('prev');
const cur  = msg.payload.free;
context.set('prev', cur);
if (prev === undefined || prev === cur) return null;       // không đổi → bỏ
const ev = cur < prev ? 'VAO' : 'RA';
const total = (context.get('totalIn') || 0) + (ev === 'VAO' ? 1 : 0);
context.set('totalIn', total);
msg.payload = new Date().toISOString() + ',' + ev + ',free=' + cur + ',tongluotvao=' + total + '\n';
return msg;
```
*Rule 1 (phía điều khiển):* **validate lệnh từ Dashboard** — xem Luồng C.

**Rule 2 – Bãi đầy kéo dài → cảnh báo (bắt buộc)**
`output 6` → `function: Rule 2` (2 outputs: cảnh báo / bỏ)
```js
const THRESHOLD_MS = 30 * 1000;                 // demo 30 s; thực tế vài phút
const free = msg.payload.free;
let fullSince = context.get('fullSince') || null;
let alerted   = context.get('alerted')   || false;

if (free === 0) {
  if (!fullSince) { fullSince = Date.now(); context.set('fullSince', fullSince); }
  if (!alerted && Date.now() - fullSince >= THRESHOLD_MS) {
    context.set('alerted', true);
    return { payload: 'Bãi xe đã đầy chỗ quá 30 giây', topic: 'FULL' };
  }
} else {
  context.set('fullSince', null);
  if (alerted) {
    context.set('alerted', false);
    return { payload: 'Bãi xe đã có chỗ trống trở lại', topic: 'CLEARED' };
  }
}
return null;
```
Output → `ui_toast` (hiện thông báo) + `mqtt out (ROOT/alert)` + (tùy chọn) `telegram sender` + `debug`.

**Luồng B – Heartbeat & trạng thái thiết bị (abnormal scenario)**
- `mqtt in (ROOT/online)` → `ui_text "Kết nối thiết bị"` (nhận `online/offline` nhờ Last Will).
- `inject (lặp 5 s)` → `function: Heartbeat` → `ui_text` + `ui_toast`:
```js
const last = flow.get('lastSeen') || 0;
const offline = Date.now() - last > 10000;      // >10 s không có telemetry
const was = context.get('offline') || false;
context.set('offline', offline);
const status = { payload: offline ? 'MẤT KẾT NỐI THIẾT BỊ' : 'Thiết bị hoạt động' };
if (offline && !was) return [status, { payload: 'ESP32 mất tín hiệu > 10 giây', topic: 'OFFLINE' }];
return [status, null];
```
Hai lớp phát hiện (heartbeat + Last Will) giúp ăn điểm "xử lý tình huống bất thường".

**Luồng C – Điều khiển từ xa (downlink) có validate**
`ui_button "Mở barie" (payload OPEN)` và `ui_button "Đóng barie" (payload CLOSE)` → `function: Validate lệnh` → `mqtt out (ROOT/gate/command, QoS 0, **retain = false**)`
```js
const free = flow.get('free');
if (msg.payload === 'OPEN' && free === 0) {
  return [null, { payload: 'Từ chối: bãi đầy, không mở barie', topic: 'DENIED' }];
}
return [msg, null];                              // output 2 → ui_toast
```
Cộng thêm `mqtt in (ROOT/event)` → `ui_toast` để hiện các sự kiện `OPEN_DENIED_FULL`, `CLOSE_BLOCKED_CAR` do ESP32 báo.

---

## 5. TẦNG 4 – APPLICATION / PLATFORM (Tuần 6)

### 5.1 Bố cục Dashboard (`http://localhost:1880/ui`)
Tab **Bãi xe**, 3 group:

| Group | Widget | Nối từ |
|---|---|---|
| Tổng quan | `ui_gauge` "Chỗ trống" (min 0, max 3; vùng đỏ 0–0, vàng 1, xanh 2–3) | output 1 |
| | `ui_text` "Barie" | output 5 |
| | `ui_text` "Kết nối thiết bị" | luồng B |
| Từng ô | `ui_led` "Ô 1", "Ô 2", "Ô 3" (true = xanh *Trống*, false = đỏ *Có xe*) | output 2, 3, 4 |
| Điều khiển | `ui_button` "Mở barie", "Đóng barie" | luồng C |
| Cảnh báo | `ui_toast` (hiện thông báo, đặt hết hạn ~8 s) | Rule 2, heartbeat, validate |

Đối chiếu slide 17: Gauge + LED xanh/đỏ + nút barie khẩn cấp từ xa — đã đủ.

### 5.2 Telegram (tùy chọn – kênh gửi của Rule 2)
1. Chat với **@BotFather** → `/newbot` → lấy **token**; nhắn tin cho bot rồi lấy `chat_id`.
2. Node `telegram sender`: dán token vào cấu hình (Node-RED lưu vào file `*_cred.json` → **đã nằm trong `.gitignore`**).
3. Nối output cảnh báo của Rule 2 tới node Telegram, `msg.payload = {chatId: <id>, type:'message', content: msg.payload}` qua một node function nhỏ.
> Slide/báo cáo: Rule 2 là **bắt buộc** (cảnh báo trên Dashboard), Telegram chỉ là kênh gửi thêm.

---

## 6. Tích hợp end-to-end (Tuần 8)

Chạy cùng lúc: (1) Wokwi, (2) broker (nếu cục bộ), (3) Node-RED, (4) mở trang Dashboard. Kiểm tra theo bảng ở mục 7. Quay **video demo** liền mạch: bình thường → bãi đầy + cảnh báo → mất kết nối.

Mẹo khi tích hợp: nếu Dashboard không đổi, tách lỗi theo thứ tự **Wokwi Serial → MQTTX (có thấy `status`?) → debug node trong Node-RED → widget**. Nhờ bước 3.5 bạn luôn biết lỗi nằm ở tầng nào.

---

## 7. Kiểm thử – khớp 6 kịch bản ở slide 19

| TC | Thao tác trên Wokwi | Kết quả mong đợi | Bằng chứng |
|---|---|---|---|
| 1 | Gạt công tắc ô 1 sang "có xe" | LCD & Gauge giảm 1, LED ô 1 đỏ; file log có dòng `VAO` | ảnh LCD + Dashboard, log CSV |
| 2 | Click HC-SR04, đặt khoảng cách **8 cm** (còn chỗ) | Servo mở; ~4 s sau khi xe đi (dist ≥ 10) thì đóng | video |
| 3 | Gạt cả 3 công tắc "có xe", đặt HC-SR04 8 cm | Barie **không mở**; LCD "DAY CHO"; Dashboard Gauge = 0 | video |
| 3b | Giữ đầy > 30 s (Rule 2) | Toast "Bãi đầy quá 30 giây" (+ Telegram nếu bật) | ảnh + log |
| 3c | Bấm "Mở barie" khi đầy | Toast "Từ chối: bãi đầy" | ảnh |
| 4 | Phương án B: tắt Mosquitto rồi bật lại. Phương án A: Stop → Start simulation | ESP32 tự kết nối lại, telemetry tiếp tục; Dashboard báo mất rồi phục hồi kết nối | log Serial `MQTT connected` |
| 5 | Gạt công tắc ô 1 về "trống" | Gauge tăng 1, log `RA`, barie mở lại được | ảnh |
| 6 | Mở project Wokwi và chạy trước GVHD, không cần phần cứng | Toàn bộ luồng 4 tầng chạy trên simulator | link/video |

Ghi bảng kết quả (Đạt/Không đạt + ngày + người test) vào `test/test-matrix.md`; mỗi người **test chéo phần của người khác** (yêu cầu Tuần 7–10).

---

## 8. Kế hoạch theo tuần & phân công (khớp kế hoạch 10 tuần)

| Tuần | Việc chính trong hướng dẫn này | Ai chính |
|---|---|---|
| W1 | Chốt scope, vẽ sơ đồ 4 tầng V1 (Draw.io), cài môi trường mục 1 | cả nhóm |
| W2 | Mục 2.1–2.3 bước 1: circuit + sketch test → **M1** | SV1 |
| W3 | Firmware logic offline, debounce, calibration | SV1 |
| W4 | Mục 3: MQTT, Last Will, kiểm bằng MQTTX → **M2** | SV1 + SV2 |
| W5 | Mục 4: Node-RED, Rule 1, log | SV2 |
| W6 | Mục 5: Dashboard, remote command → **M3** (đủ 4 tầng) | SV3 |
| W7 | Rule 2, heartbeat/abnormal, (bắt đầu Hardware Bonus nếu có) | SV3 + SV2 |
| W8 | Mục 6–7: end-to-end, test chéo → **M4** | cả nhóm |
| W9 | Sửa lỗi, hoàn thiện báo cáo/video/sơ đồ | cả nhóm |
| W10 | Chạy lại toàn bộ, live demo, Q&A (mỗi người giải thích được cả 4 tầng) | cả nhóm |

**Checklist 12 deliverable → lấy từ đâu:** (1) `firmware/src/main.cpp` · (2) sơ đồ Draw.io · (3) `diagram.json` + ảnh wiring · (4) `nodered/flows.json` · (5) bảng topics mục 0 · (6) ảnh/video Dashboard · (7) link/project Wokwi + video · (8) video demo · (9) báo cáo · (10) slide · (11–12) hardware + minh chứng (nếu làm).

---

## 9. Hardware Bonus (tùy chọn, +5 điểm) – chỉ làm sau khi mô phỏng ổn định

- **HC-SR04 thật xuất ECHO 5 V** trong khi GPIO ESP32 chịu 3,3 V → thêm **cầu phân áp** (ví dụ 1 kΩ + 2 kΩ) ở chân ECHO, hoặc dùng module level shifter; không làm vậy có thể hỏng GPIO 27.
- IR thật: module có đầu ra số chủ động nên nối thẳng GPIO 34/35/32 được; chỉnh biến trở độ nhạy; tránh ánh sáng mạnh gây báo sai.
- Servo cấp nguồn 5 V riêng nếu bị reset ESP32 khi servo chạy; **nối chung GND**.
- Bỏ công tắc giả lập, dùng lại đúng `IR_OCCUPIED`; code giữ nguyên, chỉ đổi `MQTT_HOST` sang IP máy chạy broker và `WIFI_SSID/PASS` thật.

---

## 10. Xử lý lỗi thường gặp

| Hiện tượng | Nguyên nhân hay gặp | Cách xử lý |
|---|---|---|
| Wokwi báo không tìm thấy firmware | Chưa build / sai đường dẫn trong `wokwi.toml` | Build lại; tên env phải đúng (`esp32dev`) |
| Lỗi license Wokwi | Hết hạn / chưa kích hoạt | `F1` → *Wokwi: Request a New License*; hoặc dùng Wokwi web |
| `WiFi FAIL` | Sai SSID/kênh | Dùng đúng `Wokwi-GUEST`, mật khẩu rỗng, kênh 6 |
| `MQTT failed rc=-2` | Không tới được broker | Kiểm tra `MQTT_HOST`, Internet; với broker cục bộ kiểm tra firewall/`listener 1883` |
| Dashboard nhận lệnh cũ sau khi reconnect | Lệnh publish với **retain = true** | Tắt retain ở node `mqtt out` |
| Thấy dữ liệu của nhóm khác lẫn vào | Dùng chung topic trên broker công cộng | Đổi `ROOT` duy nhất, dùng Client ID khác nhau |
| LED/Gauge đảo ngược | `IR_OCCUPIED` ngược với cách đấu công tắc | Đổi `LOW`↔`HIGH` |
| JSON không parse trong Node-RED | `mqtt in` để *string* | Chọn output *a parsed JSON object* hoặc thêm node `json` |
| LCD trống | Sai địa chỉ I2C | Thử `0x27` ↔ `0x3F` (trên Wokwi thường là `0x27`) |
