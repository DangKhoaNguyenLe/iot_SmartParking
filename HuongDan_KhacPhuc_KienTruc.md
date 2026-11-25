# HƯỚNG DẪN KHẮC PHỤC KIẾN TRÚC – BÃI ĐỖ XE MINI THÔNG MINH (NHÓM 19)

> **Mục tiêu:** Sửa các điểm sai kiến trúc IoT mà giảng viên nhận xét và các lỗi phát hiện thêm, để hệ thống:
> 1. Chỉ truyền và cập nhật **đúng ô đỗ thay đổi**, không gửi lại cả bãi.
> 2. **Mở rộng được N ô đỗ** chỉ bằng cách sửa cấu hình, không sửa logic.
> 3. Lấy **cảm biến làm nguồn sự thật**, truyền **sự kiện tường minh**, lệnh điều khiển **có xác nhận (ACK)**, kênh truyền **được bảo mật**.

---

## 0. Tổng quan: vấn đề → giải pháp → bước thực hiện

| # | Vấn đề hiện tại | Giải pháp | Bước |
|---|---|---|---|
| 1 | Gửi gói JSON chứa cả bãi (`slot1..3, free, gate, dist`) lên 1 topic, cứ 2 giây một lần | Mỗi ô một topic `.../slot/{id}/state` (retained), **chỉ gửi khi đổi** | B1, B2 |
| 2 | Số ô viết cứng (`slot1_occupied`..., 3 widget, gauge max = 3), buffer 160 byte nên khoảng hơn 10 ô là JSON bị cắt | Dùng mảng `Slot[]` + `TOTAL_SLOTS` cấu hình được; dashboard tự sinh theo số ô | B1, B2 |
| 3 | Trạng thái ô bị "bịa": cổng tự gán xe vào ô, xe ra thì tự giải phóng ô 3→1; switch đọc kiểu đảo trạng thái | Đọc **mức logic thật** của cảm biến từng ô; cổng chỉ đếm lượt + điều khiển barie | B1 |
| 4 | Node-RED đoán VÀO/RA bằng cách so sánh `free` giữa 2 gói tin | Thiết bị phát **sự kiện** `ENTRY`/`EXIT` qua topic `/event` (QoS 1) | B1, B2 |
| 5 | Lệnh `OPEN` từ xa gọi `parkCar()` (đánh dấu ô có xe dù không có xe), không có ACK | Lệnh `ENTRY`/`EXIT`/`CLOSE` có `reqId`, thiết bị trả kết quả qua `/gate/cmd/ack` | B1, B2 |
| 6 | Broker công cộng, không TLS, không mật khẩu: ai cũng mở được barie | Broker riêng có TLS + user/password (+ ACL) | B3 |
| 7 | Log ghi CSV, bộ đếm nằm trên RAM nên mất khi khởi động lại | SQLite + context lưu ra file | B4 |
| 8 | Code giả lập (tự sinh xe mỗi 8 giây) nằm trong firmware; `pulseIn` chặn vòng lặp; không có timestamp | Bỏ code giả lập, đo siêu âm bằng ngắt, đồng bộ NTP | B1 |

**Thứ tự làm:** B0 (sao lưu) → **chốt hợp đồng topic (mục 1)** → B1 Firmware → B2 Node-RED → B3 Bảo mật → B4 Lưu trữ → B5 Kiểm thử → B6 Demo mở rộng.

---

## B0. Sao lưu trạng thái hiện tại

Hiện phần lớn mã nguồn **chưa được commit** (`git status` cho thấy `src/*.cpp`, `include/*.h`, `nodered/` đều đang untracked). Hãy chốt một mốc trước khi sửa:

```powershell
git add -A
git commit -m "Ban truoc refactor kien truc"
git tag v1-truoc-refactor
git checkout -b refactor-kien-truc
```

---

## 1. Hợp đồng dữ liệu (topic & payload) – PHẢI CHỐT TRƯỚC

### 1.1 Kiến trúc mới

```mermaid
flowchart LR
    subgraph T1["Tầng 1 - ESP32"]
        SM["slot_manager<br/>(N cảm biến ô)"]
        GC["gate_controller<br/>(barie, nút, siêu âm)"]
        DP["display<br/>(LCD, buzzer)"]
        NET["network_mqtt"]
        SM -- "onSlotChanged(id)" --> NET
        GC -- "onGateEvent / onGateState" --> NET
    end
    subgraph T2["Tầng 2 - Broker (TLS 8883, có xác thực)"]
        B[("MQTT Broker")]
    end
    subgraph T3["Tầng 3 - Node-RED"]
        R1["Slot state map"]
        R2["Rule đếm lượt + SQLite"]
        R3["Rule bãi đầy > 30s"]
        R4["Lệnh + chờ ACK"]
    end
    subgraph T4["Tầng 4 - Dashboard"]
        UI["Sơ đồ N ô (sinh tự động)"]
    end
    NET <--> B
    B <--> R1 & R2 & R3 & R4
    R1 --> UI
```

### 1.2 Danh sách topic

Gốc: `huit/nhom19/parking/{lotId}`, với `lotId = lot1`. Có `lotId` thì sau này thêm bãi thứ hai mà không phải sửa Node-RED (Node-RED subscribe bằng wildcard `+`).

| Topic (sau gốc) | Chiều | QoS | Retain | Khi nào gửi | Payload |
|---|---|---|---|---|---|
| `/slot/{id}/state` | ESP → | 1 | ✅ | **Chỉ khi ô `{id}` đổi trạng thái** + 1 lần lúc (re)connect | `{"id":2,"occupied":true,"ts":1764052800}` |
| `/summary` | ESP → | 1 | ✅ | Khi số chỗ trống / số xe đang vào thay đổi | `{"total":3,"occupied":1,"pending":1,"available":1,"ts":...}` |
| `/gate/state` | ESP → | 1 | ✅ | Khi barie đổi trạng thái | `{"state":"OPEN","ts":...}` |
| `/event` | ESP → | 1 | ❌ | Mỗi sự kiện ở cổng | `{"type":"ENTRY","source":"BUTTON","ts":...}` |
| `/gate/cmd` | → ESP | 1 | ❌ | Dashboard gửi lệnh | `{"cmd":"ENTRY","reqId":"lq2k9x1a"}` |
| `/gate/cmd/ack` | ESP → | 1 | ❌ | Sau khi xử lý lệnh | `{"reqId":"lq2k9x1a","cmd":"ENTRY","result":"OK","ts":...}` |
| `/heartbeat` | ESP → | 0 | ❌ | Mỗi 10 giây | `{"uptime":360,"rssi":-58,"heap":210000,"ts":...}` |
| `/online` | ESP → | 1 | ✅ | Khi kết nối = `online`; LWT = `offline` | chuỗi `online` / `offline` |

**Giá trị chuẩn:**
- `event.type`: `ENTRY`, `EXIT`, `DENIED_FULL`, `FORCE_CLOSE`, `PENDING_EXPIRED`
- `cmd`: `ENTRY` (cho 1 xe vào), `EXIT` (cho 1 xe ra), `CLOSE` (đóng barie)
- `ack.result`: `OK`, `DENIED_FULL`, `BUSY`, `INVALID`
- `ts`: Unix epoch (giây), lấy từ NTP. Bằng `0` nghĩa là chưa đồng bộ giờ, khi đó Node-RED dùng giờ lúc nhận.

**Vì sao thiết kế như vậy?**
- **State dùng retained, event không retained.** Ai subscribe vào là nhận ngay trạng thái mới nhất của từng ô. Event mà retained thì mỗi lần Node-RED kết nối lại sẽ đếm trùng.
- **`gate/cmd` tuyệt đối không retained.** Nếu retained, ESP32 khởi động lại sẽ nhận lại lệnh cũ và tự mở barie.
- **Kích thước mỗi gói tin cố định (~45 byte) dù bãi có bao nhiêu ô.**

| Số ô | Kiểu cũ: kích thước 1 gói `/status` | Kiểu cũ: lưu lượng (gửi 2s/lần) | Kiểu mới: 1 ô đổi |
|---|---|---|---|
| 3 | ~70 B | 35 B/s liên tục | ~45 B, chỉ khi có thay đổi |
| 20 | ~260 B → **vượt buffer 160 B, JSON hỏng** | 130 B/s | ~45 B |
| 200 | ~2.2 KB → vượt giới hạn gói tin của PubSubClient | 1.1 KB/s, dashboard vẽ lại 200 widget mỗi 2s | ~45 B, dashboard chỉ vẽ lại 1 ô |

### 1.3 Luồng xe vào (sequence)

```mermaid
sequenceDiagram
    participant BTN as Nút / Siêu âm
    participant GC as gate_controller
    participant SM as slot_manager (cảm biến ô)
    participant NET as network_mqtt
    participant NR as Node-RED
    BTN->>GC: requestEntry("BUTTON")
    GC->>GC: available = free - pending > 0 ?
    GC->>NET: event ENTRY, gate/state OPEN
    NET->>NR: /event, /gate/state, /summary (pending=1)
    Note over SM: Xe chạy vào và đỗ ở ô 2
    SM->>NET: onSlotChanged(2, true)
    SM->>GC: notifySlotOccupied() → pending=0
    NET->>NR: /slot/2/state  ← CHỈ Ô 2
    NR->>NR: cập nhật slots[2], đẩy delta lên UI
```

> **`pending` (xe đã qua cổng nhưng chưa đỗ vào ô) là gì?** Cổng không được tự gán ô cho xe, nhưng nếu chỉ tính chỗ trống theo cảm biến thì xe A vừa qua cổng (chưa vào ô) và xe B đến ngay sau sẽ thấy vẫn còn chỗ. Vì vậy `available = số ô trống theo cảm biến − số xe đang vào`. Lượt chờ tự hủy sau 60 giây nếu không có ô nào chuyển sang có xe (ví dụ xe quay đầu).

---

## B1. Firmware ESP32

### 1.1 Cấu trúc file mới

```text
include/
  config.h            (SỬA)   cấu hình chân dạng mảng, topic
  secrets.h           (MỚI, KHÔNG commit)  thông tin broker
  secrets.example.h   (MỚI)   mẫu để commit
  slot_manager.h      (MỚI)   thay cho parking_manager.h
  display.h           (MỚI)   LCD + buzzer
  gate_controller.h   (VIẾT LẠI)
  network_mqtt.h      (VIẾT LẠI)
src/
  main.cpp            (VIẾT LẠI) nối các module bằng callback
  slot_manager.cpp    (MỚI)
  display.cpp         (MỚI)
  gate_controller.cpp (VIẾT LẠI)
  network_mqtt.cpp    (VIẾT LẠI)
XÓA: include/parking_manager.h, src/parking_manager.cpp
```

**Nguyên tắc tách module:** `slot_manager` và `gate_controller` **không biết MQTT tồn tại**, chỉ gọi callback. `network_mqtt` **không biết barie**, chỉ chuyển lệnh qua callback. `main.cpp` là nơi duy nhất nối chúng lại với nhau, nên đổi giao thức (ví dụ sang HTTP/CoAP) không phải sửa logic nghiệp vụ.

### 1.2 `platformio.ini`

PubSubClient **chỉ publish được QoS 0**. Đổi sang thư viện `256dpi/MQTT` (arduino-mqtt) để publish QoS 1:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    madhephaestus/ESP32Servo @ ^3.0.5
    marcoschwartz/LiquidCrystal_I2C @ ^1.1.4
    256dpi/MQTT @ ^2.5.2
    bblanchon/ArduinoJson @ ^7.0.0
```

### 1.3 `include/config.h`

```cpp
#pragma once
#include <Arduino.h>

// ===================== Ô ĐỖ (mở rộng: chỉ cần thêm phần tử vào 2 mảng) =====================
// Cảm biến ô: INPUT_PULLUP, mức LOW = CÓ XE (switch gạt nối GND / IR sensor active-low)
constexpr uint8_t SLOT_SENSOR_PINS[] = {12, 14, 27};
constexpr uint8_t SLOT_LED_PINS[]    = {26, 32, 33};
constexpr uint8_t TOTAL_SLOTS = sizeof(SLOT_SENSOR_PINS) / sizeof(SLOT_SENSOR_PINS[0]);
static_assert(sizeof(SLOT_LED_PINS) == sizeof(SLOT_SENSOR_PINS), "So LED phai bang so cam bien o");

// ===================== CỔNG =====================
#define PIN_TRIG        5
#define PIN_ECHO        18
#define PIN_SERVO       15
#define PIN_BUZZER      25
#define PIN_BTN_ENTRY   23
#define PIN_BTN_EXIT    19

// ===================== LCD =====================
#define LCD_I2C_ADDR    0x27
#define LCD_COLS        16
#define LCD_ROWS        2

// ===================== THỜI GIAN =====================
#define SLOT_DEBOUNCE_MS        300     // cảm biến ô phải ổn định 300ms mới ghi nhận
#define BUTTON_DEBOUNCE_MS      50
#define BARRIER_OPEN_DURATION   3000
#define PING_INTERVAL           100
#define THRESHOLD_DIST          100     // cm
#define DIST_HYSTERESIS         10      // cm, tránh nhấp nháy quanh ngưỡng
#define PENDING_ENTRY_TIMEOUT   60000   // xe qua cổng mà 60s không đỗ thì hủy lượt chờ
#define HEARTBEAT_INTERVAL      10000
#define MQTT_RETRY_MS           5000

// ===================== WIFI / MQTT =====================
#define WIFI_SSID       "Wokwi-GUEST"
#define WIFI_PASS       ""
#define WIFI_CHANNEL    6

#define LOT_ID          "lot1"
#define MQTT_BASE       "huit/nhom19/parking/" LOT_ID
#define T_SLOT_FMT      MQTT_BASE "/slot/%u/state"
#define T_SUMMARY       MQTT_BASE "/summary"
#define T_GATE_STATE    MQTT_BASE "/gate/state"
#define T_GATE_CMD      MQTT_BASE "/gate/cmd"
#define T_GATE_ACK      MQTT_BASE "/gate/cmd/ack"
#define T_EVENT         MQTT_BASE "/event"
#define T_HEARTBEAT     MQTT_BASE "/heartbeat"
#define T_ONLINE        MQTT_BASE "/online"
```

### 1.4 `include/secrets.example.h` (copy thành `secrets.h` rồi điền)

```cpp
#pragma once
// Sao chép file này thành secrets.h và điền thông tin thật. KHÔNG commit secrets.h.
#define MQTT_USE_TLS  1
#define MQTT_HOST     "xxxxxxxx.s1.eu.hivemq.cloud"
#define MQTT_PORT     8883
#define MQTT_USER     "esp32-lot1"
#define MQTT_PASS     "doi-mat-khau-manh"

// CA gốc của broker. HiveMQ Cloud dùng chứng chỉ Let's Encrypt → ISRG Root X1
// (tải tại https://letsencrypt.org/certs/isrgrootx1.pem và dán vào dưới đây)
static const char MQTT_ROOT_CA[] = R"EOF(
-----BEGIN CERTIFICATE-----
...dán nội dung isrgrootx1.pem...
-----END CERTIFICATE-----
)EOF";
```

> Giai đoạn đang code có thể tạm để `MQTT_USE_TLS 0`, `MQTT_HOST "broker.hivemq.com"`, `MQTT_PORT 1883`, `MQTT_USER ""`. **Bản nộp và bản demo phải dùng TLS.**

Thêm vào `.gitignore`:

```gitignore
include/secrets.h
```

### 1.5 `include/slot_manager.h` + `src/slot_manager.cpp`

```cpp
// include/slot_manager.h
#pragma once
#include <Arduino.h>

typedef void (*SlotChangeCallback)(uint8_t slotId, bool occupied);   // slotId bắt đầu từ 1

void    slotManager_init(SlotChangeCallback onChange);
void    slotManager_update();
bool    slotManager_isOccupied(uint8_t slotId);
uint8_t slotManager_getOccupiedCount();
uint8_t slotManager_getFreeCount();
```

```cpp
// src/slot_manager.cpp
#include "slot_manager.h"
#include "config.h"

struct Slot {
  uint8_t  sensorPin;
  uint8_t  ledPin;
  bool     occupied;      // trạng thái đã xác nhận (sau debounce)
  bool     lastRaw;       // lần đọc thô gần nhất
  uint32_t rawChangedAt;  // thời điểm lần đọc thô thay đổi
};

static Slot slots[TOTAL_SLOTS];
static SlotChangeCallback onChange = nullptr;
static uint8_t occupiedCount = 0;

// Đọc MỨC LOGIC THẬT của cảm biến – không đảo trạng thái như bản cũ
static inline bool readSensor(const Slot& s) { return digitalRead(s.sensorPin) == LOW; }

void slotManager_init(SlotChangeCallback cb) {
  onChange = cb;
  occupiedCount = 0;
  for (uint8_t i = 0; i < TOTAL_SLOTS; i++) {
    Slot& s = slots[i];
    s.sensorPin = SLOT_SENSOR_PINS[i];
    s.ledPin    = SLOT_LED_PINS[i];
    pinMode(s.sensorPin, INPUT_PULLUP);
    pinMode(s.ledPin, OUTPUT);
    s.lastRaw = s.occupied = readSensor(s);
    s.rawChangedAt = millis();
    digitalWrite(s.ledPin, s.occupied ? HIGH : LOW);
    if (s.occupied) occupiedCount++;
  }
}

void slotManager_update() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < TOTAL_SLOTS; i++) {
    Slot& s = slots[i];
    bool raw = readSensor(s);
    if (raw != s.lastRaw) {            // vừa thay đổi → bắt đầu đếm debounce
      s.lastRaw = raw;
      s.rawChangedAt = now;
      continue;
    }
    if (raw != s.occupied && now - s.rawChangedAt >= SLOT_DEBOUNCE_MS) {
      s.occupied = raw;
      occupiedCount += raw ? 1 : -1;
      digitalWrite(s.ledPin, raw ? HIGH : LOW);
      if (onChange) onChange(i + 1, raw);   // CHỈ báo đúng ô này
    }
  }
}

bool slotManager_isOccupied(uint8_t id) {
  return (id >= 1 && id <= TOTAL_SLOTS) ? slots[id - 1].occupied : false;
}
uint8_t slotManager_getOccupiedCount() { return occupiedCount; }
uint8_t slotManager_getFreeCount()     { return TOTAL_SLOTS - occupiedCount; }
```

### 1.6 `include/display.h` + `src/display.cpp`

LCD **chỉ ghi đè đúng phần thay đổi**, không `clear()` cả màn hình. Dòng 2 dùng 1 ký tự cho 1 ô (`X` = có xe, `-` = trống), tối đa 16 ô.

```cpp
// include/display.h
#pragma once
#include <Arduino.h>
void display_init();
void display_update();                                   // buzzer non-blocking
void display_showFree(uint8_t available, uint8_t total); // chỉ dòng 1
void display_showSlot(uint8_t slotId, bool occupied);    // chỉ 1 ký tự ở dòng 2
void display_beep(uint8_t times);
```

```cpp
// src/display.cpp
#include "display.h"
#include "config.h"
#include <LiquidCrystal_I2C.h>

static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);
static uint8_t  beepToggles = 0;
static uint32_t beepAt = 0;

void display_init() {
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  lcd.init();
  lcd.backlight();
}

void display_showFree(uint8_t available, uint8_t total) {
  char line[LCD_COLS + 1];
  if (available > 0) snprintf(line, sizeof(line), "Con cho: %u/%u", available, total);
  else               snprintf(line, sizeof(line), "BAI DA DAY!");
  lcd.setCursor(0, 0);
  lcd.printf("%-16s", line);          // đệm khoảng trắng thay cho lcd.clear()
}

void display_showSlot(uint8_t slotId, bool occupied) {
  if (slotId < 1 || slotId > LCD_COLS) return;
  lcd.setCursor(slotId - 1, 1);
  lcd.print(occupied ? 'X' : '-');
}

void display_beep(uint8_t times) {
  beepToggles = times * 2;
  beepAt = millis() - 100;
}

void display_update() {
  if (beepToggles == 0) return;
  uint32_t now = millis();
  if (now - beepAt < 100) return;
  beepAt = now;
  beepToggles--;
  digitalWrite(PIN_BUZZER, (beepToggles % 2) ? HIGH : LOW);
}
```

### 1.7 `include/gate_controller.h` + `src/gate_controller.cpp`

Các thay đổi chính so với bản cũ:
- **Không còn `parkCar()` / `releaseOneCar()`**. Cổng không đụng vào trạng thái ô.
- Có bộ đếm `pending` (xe đang vào).
- Đo siêu âm **bằng ngắt** thay cho `pulseIn` (bản cũ có thể chặn vòng lặp tới 30 ms mỗi 100 ms).
- **Bỏ tính năng tự sinh xe mỗi 8 giây** (code giả lập không thuộc về firmware).

```cpp
// include/gate_controller.h
#pragma once
#include <Arduino.h>

enum class GateResult : uint8_t { OK, DENIED_FULL, BUSY };

typedef void (*GateEventCallback)(const char* type, const char* source);
typedef void (*GateStateCallback)(bool open);

void        gate_init(GateEventCallback onEvent, GateStateCallback onState);
void        gate_update();
GateResult  gate_requestEntry(const char* source);
GateResult  gate_requestExit(const char* source);
void        gate_forceClose(const char* source);
void        gate_notifySlotOccupied();      // slot_manager báo có ô vừa có xe → giảm pending
bool        gate_isOpen();
uint8_t     gate_getPendingEntries();
uint8_t     gate_getAvailable();            // chỗ trống thực sự cho xe mới
int         gate_getDistance();
const char* gateResultToString(GateResult r);
```

```cpp
// src/gate_controller.cpp
#include "gate_controller.h"
#include "config.h"
#include "slot_manager.h"
#include <ESP32Servo.h>

enum class BarrierState : uint8_t { CLOSED, OPEN };
static BarrierState state = BarrierState::CLOSED;
static uint32_t openedAt = 0;
static Servo barrier;

static GateEventCallback onEvent = nullptr;
static GateStateCallback onState = nullptr;

// ---- Xe đã qua cổng vào nhưng chưa đỗ ----
static uint32_t pendingAt[TOTAL_SLOTS];
static uint8_t  pendingCount = 0;

// ---- Nút bấm ----
struct Button { uint8_t pin; bool stable; bool lastRaw; uint32_t changedAt; };
static Button btnEntry = {PIN_BTN_ENTRY, HIGH, HIGH, 0};
static Button btnExit  = {PIN_BTN_EXIT,  HIGH, HIGH, 0};

// ---- Siêu âm đo bằng ngắt ----
static volatile uint32_t echoStart = 0, echoWidth = 0;
static volatile bool echoReady = false;
static bool gotEcho = false;
static uint32_t lastPingAt = 0;
static int distanceCm = 999;
static bool carAtGate = false;

static void IRAM_ATTR onEchoChange() {
  if (digitalRead(PIN_ECHO)) echoStart = micros();
  else { echoWidth = micros() - echoStart; echoReady = true; }
}

static void emit(const char* type, const char* source) { if (onEvent) onEvent(type, source); }

static void setBarrier(BarrierState s) {
  if (state == s) return;
  state = s;
  barrier.write(s == BarrierState::OPEN ? 90 : 0);
  if (s == BarrierState::OPEN) openedAt = millis();
  if (onState) onState(s == BarrierState::OPEN);
}

static bool buttonPressed(Button& b, uint32_t now) {
  bool raw = digitalRead(b.pin);
  if (raw != b.lastRaw) { b.lastRaw = raw; b.changedAt = now; }
  if (raw != b.stable && now - b.changedAt >= BUTTON_DEBOUNCE_MS) {
    b.stable = raw;
    return raw == LOW;               // chỉ báo cạnh nhấn
  }
  return false;
}

static void expirePending(uint32_t now) {
  uint8_t j = 0;
  for (uint8_t i = 0; i < pendingCount; i++)
    if (now - pendingAt[i] < PENDING_ENTRY_TIMEOUT) pendingAt[j++] = pendingAt[i];
  if (j != pendingCount) { pendingCount = j; emit("PENDING_EXPIRED", "TIMER"); }
}

void gate_init(GateEventCallback ev, GateStateCallback st) {
  onEvent = ev;
  onState = st;
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_BTN_ENTRY, INPUT_PULLUP);
  pinMode(PIN_BTN_EXIT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ECHO), onEchoChange, CHANGE);
  barrier.attach(PIN_SERVO);
  barrier.write(0);
}

void gate_update() {
  uint32_t now = millis();

  // 1. Tự đóng barie
  if (state == BarrierState::OPEN && now - openedAt >= BARRIER_OPEN_DURATION)
    setBarrier(BarrierState::CLOSED);

  // 2. Nút bấm
  if (buttonPressed(btnEntry, now)) gate_requestEntry("BUTTON");
  if (buttonPressed(btnExit, now))  gate_requestExit("BUTTON");

  // 3. Hủy lượt chờ quá hạn
  expirePending(now);

  // 4. Siêu âm: phát TRIG định kỳ, ECHO được ngắt đo → không chặn loop
  if (echoReady) {
    noInterrupts(); uint32_t w = echoWidth; echoReady = false; interrupts();
    distanceCm = w / 58;
    gotEcho = true;
  }
  if (now - lastPingAt >= PING_INTERVAL) {
    if (!gotEcho) distanceCm = 999;   // không có phản hồi = không có vật cản
    gotEcho = false;
    lastPingAt = now;
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
  }
  if (!carAtGate && distanceCm < THRESHOLD_DIST) {
    carAtGate = true;
    gate_requestEntry("ULTRASONIC");
  } else if (carAtGate && distanceCm > THRESHOLD_DIST + DIST_HYSTERESIS) {
    carAtGate = false;
  }
}

GateResult gate_requestEntry(const char* source) {
  if (state == BarrierState::OPEN) return GateResult::BUSY;
  if (gate_getAvailable() == 0) { emit("DENIED_FULL", source); return GateResult::DENIED_FULL; }
  if (pendingCount < TOTAL_SLOTS) pendingAt[pendingCount++] = millis();
  setBarrier(BarrierState::OPEN);
  emit("ENTRY", source);
  return GateResult::OK;
}

GateResult gate_requestExit(const char* source) {
  if (state == BarrierState::OPEN) return GateResult::BUSY;
  // KHÔNG tự giải phóng ô: ô chỉ trống khi CẢM BIẾN ô báo trống.
  // Cũng không từ chối khi occupied == 0, vì xe đã rời ô trước khi tới cổng ra.
  setBarrier(BarrierState::OPEN);
  emit("EXIT", source);
  return GateResult::OK;
}

void gate_forceClose(const char* source) {
  setBarrier(BarrierState::CLOSED);
  emit("FORCE_CLOSE", source);
}

void gate_notifySlotOccupied() {
  if (pendingCount == 0) return;
  for (uint8_t i = 1; i < pendingCount; i++) pendingAt[i - 1] = pendingAt[i];
  pendingCount--;
}

bool    gate_isOpen()            { return state == BarrierState::OPEN; }
uint8_t gate_getPendingEntries() { return pendingCount; }
int     gate_getDistance()       { return distanceCm; }

uint8_t gate_getAvailable() {
  uint8_t free = slotManager_getFreeCount();
  return free > pendingCount ? free - pendingCount : 0;
}

const char* gateResultToString(GateResult r) {
  switch (r) {
    case GateResult::OK:          return "OK";
    case GateResult::DENIED_FULL: return "DENIED_FULL";
    case GateResult::BUSY:        return "BUSY";
  }
  return "UNKNOWN";
}
```

### 1.8 `include/network_mqtt.h` + `src/network_mqtt.cpp`

Điểm chính:
- **Không còn publish định kỳ 2 giây.** Chỉ publish khi có thay đổi, cộng heartbeat nhẹ mỗi 10 giây.
- Kết nối lại thì publish lại toàn bộ state 1 lần (retained). Đây là chỗ **duy nhất** được phép gửi "toàn bộ".
- Client ID **cố định theo MAC** (bản cũ dùng số ngẫu nhiên, mỗi lần khởi động lại để lại một phiên "ma" trên broker).
- `cleanSession = true`: **cố ý** không để broker giữ lệnh khi thiết bị offline, tránh việc reconnect xong thì thực thi một lệnh mở cổng từ 10 phút trước.
- Lệnh nhận trong callback **chỉ được xếp hàng**, xử lý ở `net_update()` (thư viện khuyến cáo không publish bên trong callback).
- Kiểm tra kích thước payload trước khi gửi, không để JSON bị cắt âm thầm như bản cũ.

```cpp
// include/network_mqtt.h
#pragma once
#include <Arduino.h>

typedef void (*ConnectedHandler)();
typedef const char* (*CommandHandler)(const char* cmd);   // trả về chuỗi kết quả cho ACK

void net_init(ConnectedHandler onConnected, CommandHandler onCommand);
void net_update();
bool net_isConnected();
void net_publishSlot(uint8_t slotId, bool occupied);
void net_publishSummary(uint8_t total, uint8_t occupied, uint8_t pending, uint8_t available);
void net_publishGateState(bool open);
void net_publishEvent(const char* type, const char* source);
```

```cpp
// src/network_mqtt.cpp
#include "network_mqtt.h"
#include "config.h"
#include "secrets.h"
#include <WiFi.h>
#include <MQTT.h>
#include <ArduinoJson.h>
#include <time.h>
#if MQTT_USE_TLS
  #include <WiFiClientSecure.h>
  static WiFiClientSecure netClient;
#else
  static WiFiClient netClient;
#endif

static MQTTClient mqtt(512);
static char clientId[32];
static ConnectedHandler onConnected = nullptr;
static CommandHandler   onCommand   = nullptr;
static uint32_t lastReconnectTry = 0, lastHeartbeat = 0;
static bool wifiAnnounced = false;

struct PendingCommand { bool has; char cmd[16]; char reqId[32]; };
static PendingCommand pendingCmd = {};
static char lastReqId[32] = "";

static uint32_t nowTs() {
  time_t t = time(nullptr);
  return t > 1700000000 ? (uint32_t)t : 0;        // 0 = chưa đồng bộ NTP
}

static bool publishJson(const char* topic, JsonDocument& doc, bool retained, int qos) {
  if (!mqtt.connected()) return false;
  char buf[256];
  if (measureJson(doc) >= sizeof(buf)) {
    Serial.printf("[MQTT] Payload qua lon, bo qua: %s\n", topic);
    return false;
  }
  size_t n = serializeJson(doc, buf, sizeof(buf));
  return mqtt.publish(topic, buf, n, retained, qos);
}

// Callback: CHỈ xếp hàng lệnh, không xử lý / publish ở đây
static void onMessage(String& topic, String& payload) {
  if (topic != T_GATE_CMD) return;
  JsonDocument doc;
  if (deserializeJson(doc, payload)) { Serial.println("[MQTT] Lenh khong phai JSON"); return; }
  strlcpy(pendingCmd.cmd,   doc["cmd"]   | "", sizeof(pendingCmd.cmd));
  strlcpy(pendingCmd.reqId, doc["reqId"] | "", sizeof(pendingCmd.reqId));
  pendingCmd.has = true;
}

static void processCommand() {
  if (!pendingCmd.has) return;
  pendingCmd.has = false;
  // QoS 1 có thể giao trùng → bỏ qua reqId đã xử lý
  if (pendingCmd.reqId[0] && strcmp(pendingCmd.reqId, lastReqId) == 0) return;
  strlcpy(lastReqId, pendingCmd.reqId, sizeof(lastReqId));

  const char* result = onCommand ? onCommand(pendingCmd.cmd) : "INVALID";
  Serial.printf("[MQTT] Lenh %s (%s) -> %s\n", pendingCmd.cmd, pendingCmd.reqId, result);

  JsonDocument doc;
  doc["reqId"]  = pendingCmd.reqId;
  doc["cmd"]    = pendingCmd.cmd;
  doc["result"] = result;
  doc["ts"]     = nowTs();
  publishJson(T_GATE_ACK, doc, false, 1);
}

static void connectMqtt() {
  uint32_t now = millis();
  if (now - lastReconnectTry < MQTT_RETRY_MS) return;
  lastReconnectTry = now;

  Serial.printf("[MQTT] Ket noi %s:%d ...\n", MQTT_HOST, MQTT_PORT);
  bool ok = strlen(MQTT_USER) ? mqtt.connect(clientId, MQTT_USER, MQTT_PASS)
                              : mqtt.connect(clientId);
  if (!ok) {
    Serial.printf("[MQTT] That bai, lastError=%d returnCode=%d\n",
                  (int)mqtt.lastError(), (int)mqtt.returnCode());
    return;
  }
  Serial.println("[MQTT] Da ket noi");
  mqtt.publish(T_ONLINE, "online", true, 1);
  mqtt.subscribe(T_GATE_CMD, 1);
  if (onConnected) onConnected();          // đồng bộ lại state retained
}

void net_init(ConnectedHandler connected, CommandHandler command) {
  onConnected = connected;
  onCommand   = command;
  snprintf(clientId, sizeof(clientId), "esp32-%s-%04x", LOT_ID,
           (unsigned)(ESP.getEfuseMac() & 0xFFFF));

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
  configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");   // GMT+7

#if MQTT_USE_TLS
  netClient.setCACert(MQTT_ROOT_CA);
#endif
  mqtt.begin(MQTT_HOST, MQTT_PORT, netClient);
  mqtt.setOptions(15 /*keepalive s*/, true /*cleanSession*/, 2000 /*timeout ms*/);
  mqtt.setWill(T_ONLINE, "offline", true, 1);
  mqtt.onMessage(onMessage);
}

void net_update() {
  if (WiFi.status() != WL_CONNECTED) { wifiAnnounced = false; return; }
  if (!wifiAnnounced) {
    wifiAnnounced = true;
    Serial.printf("[WiFi] IP: %s\n", WiFi.localIP().toString().c_str());
  }
  if (!mqtt.connected()) { connectMqtt(); return; }

  mqtt.loop();
  processCommand();

  uint32_t now = millis();
  if (now - lastHeartbeat >= HEARTBEAT_INTERVAL) {
    lastHeartbeat = now;
    JsonDocument d;
    d["uptime"] = now / 1000;
    d["rssi"]   = WiFi.RSSI();
    d["heap"]   = ESP.getFreeHeap();
    d["ts"]     = nowTs();
    publishJson(T_HEARTBEAT, d, false, 0);
  }
}

bool net_isConnected() { return mqtt.connected(); }

void net_publishSlot(uint8_t id, bool occupied) {
  char topic[96];
  snprintf(topic, sizeof(topic), T_SLOT_FMT, id);
  JsonDocument d;
  d["id"] = id;
  d["occupied"] = occupied;
  d["ts"] = nowTs();
  publishJson(topic, d, true, 1);
}

void net_publishSummary(uint8_t total, uint8_t occupied, uint8_t pending, uint8_t available) {
  JsonDocument d;
  d["total"] = total;
  d["occupied"] = occupied;
  d["pending"] = pending;
  d["available"] = available;
  d["ts"] = nowTs();
  publishJson(T_SUMMARY, d, true, 1);
}

void net_publishGateState(bool open) {
  JsonDocument d;
  d["state"] = open ? "OPEN" : "CLOSED";
  d["ts"] = nowTs();
  publishJson(T_GATE_STATE, d, true, 1);
}

void net_publishEvent(const char* type, const char* source) {
  JsonDocument d;
  d["type"] = type;
  d["source"] = source;
  d["ts"] = nowTs();
  publishJson(T_EVENT, d, false, 1);
}
```

### 1.9 `src/main.cpp`

```cpp
#include <Arduino.h>
#include "config.h"
#include "slot_manager.h"
#include "gate_controller.h"
#include "display.h"
#include "network_mqtt.h"

static int lastAvailable = -1, lastPending = -1;

// ---- Cầu nối giữa các module ----
static void onSlotChanged(uint8_t id, bool occupied) {
  Serial.printf("[Slot %u] %s\n", id, occupied ? "CO XE" : "TRONG");
  if (occupied) gate_notifySlotOccupied();
  display_showSlot(id, occupied);
  net_publishSlot(id, occupied);            // CHỈ gửi ô vừa thay đổi
}

static void onGateEvent(const char* type, const char* source) {
  Serial.printf("[Gate] %s (%s)\n", type, source);
  display_beep(strcmp(type, "DENIED_FULL") == 0 ? 3 : 1);
  net_publishEvent(type, source);
}

static void onGateState(bool open) {
  net_publishGateState(open);
}

static void publishAllState() {             // chỉ chạy khi (re)connect
  for (uint8_t i = 1; i <= TOTAL_SLOTS; i++) net_publishSlot(i, slotManager_isOccupied(i));
  net_publishGateState(gate_isOpen());
  lastAvailable = -1;                       // ép syncSummary() gửi lại
}

static const char* onRemoteCommand(const char* cmd) {
  if (strcmp(cmd, "ENTRY") == 0) return gateResultToString(gate_requestEntry("REMOTE"));
  if (strcmp(cmd, "EXIT") == 0)  return gateResultToString(gate_requestExit("REMOTE"));
  if (strcmp(cmd, "CLOSE") == 0) { gate_forceClose("REMOTE"); return "OK"; }
  return "INVALID";
}

// Gửi summary khi (và chỉ khi) có thay đổi
static void syncSummary() {
  int available = gate_getAvailable();
  int pending   = gate_getPendingEntries();
  if (available == lastAvailable && pending == lastPending) return;
  lastAvailable = available;
  lastPending   = pending;
  display_showFree(available, TOTAL_SLOTS);
  net_publishSummary(TOTAL_SLOTS, slotManager_getOccupiedCount(), pending, available);
}

void setup() {
  Serial.begin(115200);
  Serial.println("=== SMART PARKING - Nhom 19 ===");
  display_init();
  slotManager_init(onSlotChanged);
  gate_init(onGateEvent, onGateState);
  for (uint8_t i = 1; i <= TOTAL_SLOTS; i++) display_showSlot(i, slotManager_isOccupied(i));
  net_init(publishAllState, onRemoteCommand);
}

void loop() {
  slotManager_update();
  gate_update();
  display_update();
  syncSummary();
  net_update();
}
```

### 1.10 Kiểm tra sau B1

```powershell
Remove-Item include\parking_manager.h, src\parking_manager.cpp
Copy-Item include\secrets.example.h include\secrets.h   # rồi điền thông tin
pio run
```

Chạy Wokwi, mở **MQTTX** (hoặc `mosquitto_sub -v -t "huit/nhom19/parking/#"`) và kiểm tra:
- Đứng yên thì **chỉ có heartbeat mỗi 10 giây**, không còn tin `/status` mỗi 2 giây.
- Gạt switch ô 2 thì chỉ có **1 tin `/slot/2/state`** + 1 tin `/summary`.

> **Cách demo trên Wokwi với luồng mới:** Nhấn "Xe đến" → barie mở, `pending = 1` → gạt switch một ô sang vị trí có xe → `pending = 0`. Để xe ra: gạt switch về trống → nhấn "Xe ra".

---

## B2. Node-RED

### 2.1 Chuẩn bị

```powershell
cd nodered
npm install node-red-node-sqlite
```

Cập nhật `nodered/settings.js` (lưu context ra file + tách vùng nhớ RAM cho timer):

```js
module.exports = {
    flowFile: 'flows.json',
    uiPort: process.env.PORT || 1880,
    uiHost: "0.0.0.0",
    credentialSecret: process.env.NODE_RED_CREDENTIAL_SECRET || "doi-chuoi-nay",
    contextStorage: {
        default: { module: "localfilesystem" },   // bộ đếm không mất khi khởi động lại
        memory:  { module: "memory" }             // dùng cho timer/handle (không serialize được)
    },
    // Bảo mật (xem B3):
    // adminAuth: {...}, httpNodeAuth: {...},
    logging: { console: { level: "info", metrics: false, audit: false } },
    exportGlobalContextKeys: false
};
```

**Xóa các node cũ:** `mqtt_in_status`, `func_process_status`, 3 node `ui_text_slotN`, `func_rule1_log`, `func_rule2_alert`, `func_validate_cmd`, 2 nút OPEN/CLOSE cũ. Giữ lại các `ui_tab` / `ui_group` (đổi tên group "Trạng Thái 3 Ô Đỗ" thành "Sơ Đồ Bãi").

**Cấu hình lại node broker:** Server = host broker riêng, Port = `8883`, bật **Use TLS**, tab **Security** điền user `nodered` / mật khẩu. Mật khẩu được lưu mã hóa trong `flows_cred.json`, đã có trong `.gitignore`.

### 2.2 Luồng A – Trạng thái từng ô (thay cho cập nhật cả bãi)

```text
[mqtt in: huit/nhom19/parking/+/slot/+/state, QoS1, JSON]
        → [function: Cập nhật 1 ô] → [ui_template: Sơ đồ bãi]
[ui_control] → [function: Snapshot khi mở dashboard] ↗
```

**function "Cập nhật 1 ô"**

```js
// topic: huit/nhom19/parking/{lot}/slot/{id}/state
const parts  = msg.topic.split('/');
const lotId  = parts[3];
const slotId = Number(parts[5]);

const slots = flow.get('slots') || {};
const key = `${lotId}:${slotId}`;
const item = {
    lot: lotId,
    id: slotId,
    occupied: !!msg.payload.occupied,
    ts: msg.payload.ts || Math.floor(Date.now() / 1000)
};
if (slots[key] && slots[key].occupied === item.occupied) return null; // không đổi → bỏ qua
slots[key] = item;
flow.set('slots', slots);

return { topic: 'slot', payload: item };   // CHỈ gửi delta của 1 ô
```

**function "Snapshot khi mở dashboard"** (nối từ node `ui_control`, chỉ chạy khi có trình duyệt mới kết nối)

```js
if (msg.payload !== 'connect') return null;
const slots = Object.values(flow.get('slots') || {});
return { topic: 'snapshot', payload: slots, socketid: msg.socketid }; // chỉ gửi cho client vừa mở
```

**ui_template "Sơ đồ bãi"** (Group: Sơ Đồ Bãi, Width 6, bỏ tick "Pass through messages")

```html
<style>
  .lot-grid { display:grid; grid-template-columns:repeat(auto-fill,minmax(70px,1fr)); gap:8px; }
  .slot { border-radius:8px; padding:8px; text-align:center; font-weight:600; color:#fff; background:#2e7d32; }
  .slot.busy { background:#c62828; }
  .slot small { display:block; font-weight:400; opacity:.8; }
</style>
<div class="lot-grid">
  <div class="slot" ng-repeat="s in slotList | orderBy:'id' track by (s.lot + s.id)" ng-class="{busy: s.occupied}">
    Ô {{s.id}}
    <small>{{s.occupied ? 'CÓ XE' : 'TRỐNG'}}</small>
  </div>
</div>
<script>
(function (scope) {
  scope.slotMap = {};
  scope.slotList = [];
  function refresh() { scope.slotList = Object.values(scope.slotMap); }
  scope.$watch('msg', function (msg) {
    if (!msg) return;
    if (msg.topic === 'slot') {                 // cập nhật đúng 1 ô
      scope.slotMap[msg.payload.lot + ':' + msg.payload.id] = msg.payload;
      refresh();
    } else if (msg.topic === 'snapshot') {      // lần đầu mở trang
      scope.slotMap = {};
      msg.payload.forEach(function (s) { scope.slotMap[s.lot + ':' + s.id] = s; });
      refresh();
    }
  });
})(scope);
</script>
```

> Thêm ô ở firmware thì dashboard **tự hiện thêm ô**, không phải thêm node nào.

### 2.3 Luồng B – Tổng quan + Rule 2 (bãi đầy > 30s)

```text
[mqtt in: huit/nhom19/parking/+/summary, QoS1, JSON] → [function: Tổng quan] → (1) ui_gauge "Chỗ trống"
                                                                           → (2) ui_text "Chi tiết"
                                                    → [function: Rule 2 bãi đầy] → ui_toast + mqtt out alert
```

**function "Tổng quan"** (2 outputs)

```js
const s = msg.payload;
flow.set('summary', s);
return [
    { payload: s.available, ui_control: { max: s.total } },   // gauge tự co giãn theo số ô
    { payload: `Đã đỗ ${s.occupied}/${s.total} · Đang vào ${s.pending}` }
];
```

> Gauge: đặt Format `{{value}}`, bỏ giá trị max cố định 3.

**function "Rule 2 bãi đầy"**. Vì thiết bị không còn gửi định kỳ, rule phải **tự hẹn giờ** thay vì trông vào tin 2 giây/lần như trước:

```js
const THRESHOLD_MS = 30 * 1000;
const s = msg.payload;
let timer = context.get('timer', 'memory');
const alerted = context.get('alerted', 'memory') || false;

if (s.available === 0) {
    if (!timer && !alerted) {
        timer = setTimeout(() => {
            context.set('timer', null, 'memory');
            context.set('alerted', true, 'memory');
            node.send({ topic: 'FULL_ALERT', payload: 'CẢNH BÁO: Bãi xe đầy liên tục quá 30 giây!' });
        }, THRESHOLD_MS);
        context.set('timer', timer, 'memory');
    }
} else {
    if (timer) { clearTimeout(timer); context.set('timer', null, 'memory'); }
    if (alerted) {
        context.set('alerted', false, 'memory');
        return { topic: 'CLEARED_ALERT', payload: 'THÔNG BÁO: Bãi xe đã có chỗ trống trở lại.' };
    }
}
return null;
```

Tab **On Stop** của node này: `clearTimeout(context.get('timer', 'memory'));`

### 2.4 Luồng C – Sự kiện, đếm lượt (Rule 1), lưu SQLite

```text
[inject: once on start] → [function: CREATE TABLE] → [sqlite (msg.topic)]
[mqtt in: huit/nhom19/parking/+/event, QoS1, JSON] → [function: Chuẩn hoá] → [sqlite (Prepared INSERT)]
                                                                          → [function: Đếm lượt] → ui_text Vào / ui_text Ra / ui_toast
```

**Node sqlite:** Database = `logs/parking.db`.

**function "CREATE TABLE"**

```js
msg.topic = `CREATE TABLE IF NOT EXISTS events (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  ts INTEGER NOT NULL, lot_id TEXT NOT NULL, type TEXT NOT NULL, source TEXT)`;
return msg;
```

**function "Chuẩn hoá"**

```js
const lotId = msg.topic.split('/')[3];
const e = msg.payload;
msg.event = {
    lot: lotId,
    type: e.type,
    source: e.source || '',
    ts: e.ts || Math.floor(Date.now() / 1000)   // fallback khi ESP32 chưa có NTP
};
msg.params = { $ts: msg.event.ts, $lot: lotId, $type: e.type, $source: msg.event.source };
return msg;
```

Node sqlite (INSERT): SQL Query = **Prepared Statement**, nội dung:
`INSERT INTO events (ts, lot_id, type, source) VALUES ($ts, $lot, $type, $source)`

**function "Đếm lượt"** (3 outputs: Vào, Ra, Toast)

```js
const e = msg.event;
if (e.type === 'ENTRY' || e.type === 'EXIT') {
    const key = e.type === 'ENTRY' ? 'totalIn' : 'totalOut';
    const val = (flow.get(key) || 0) + 1;       // lưu localfilesystem → không mất khi restart
    flow.set(key, val);
    return e.type === 'ENTRY'
        ? [{ payload: `${val} lượt xe` }, null, null]
        : [null, { payload: `${val} lượt xe` }, null];
}
if (e.type === 'DENIED_FULL') return [null, null, { payload: `Từ chối xe vào (${e.source}): bãi đầy` }];
return null;
```

> Bộ đếm giờ dựa trên **sự kiện thật** từ thiết bị: 2 xe qua cổng trong 1 giây vẫn đếm đủ 2; gạt switch ô không bị đếm là xe vào/ra.
> Truy vấn thống kê theo ngày (có thể đưa lên `ui_chart`):
> `SELECT date(ts,'unixepoch','localtime') AS ngay, type, COUNT(*) AS so_luot FROM events GROUP BY ngay, type;`

### 2.5 Luồng D – Trạng thái barie, online, heartbeat

```text
[mqtt in: +/gate/state, JSON]  → [function: payload = state==='OPEN' ? '🟢 ĐANG MỞ' : '🔴 ĐANG ĐÓNG'] → ui_text Barie
[mqtt in: +/online, string]    → [function: Xử lý LWT (giữ như cũ)] → ui_text Kết nối
[mqtt in: +/heartbeat, JSON]   → [function: flow.set('lastSeen', Date.now()); payload = `RSSI ${rssi} dBm · uptime ${uptime}s`] → ui_text
[inject 5s] → [function: Kiểm tra heartbeat] → ui_text Kết nối / ui_toast
```

Trong function "Kiểm tra heartbeat", đổi ngưỡng thành **> 30 000 ms** (3 lần chu kỳ heartbeat 10 giây). Ngưỡng cũ 10 giây sẽ báo offline nhầm vì thiết bị không còn gửi 2 giây/lần.

### 2.6 Luồng E – Lệnh điều khiển có ACK

```text
[ui_button "CHO XE VÀO"  payload=ENTRY] ┐
[ui_button "CHO XE RA"   payload=EXIT ] ├→ [function: Tạo lệnh] → (1) [mqtt out: QoS1, retain=false, topic để trống]
[ui_button "ĐÓNG BARIE"  payload=CLOSE] ┘                        → (2) ui_toast (timeout)
[mqtt in: huit/nhom19/parking/+/gate/cmd/ack, QoS1, JSON] → [function: Xử lý ACK] → ui_toast
```

**function "Tạo lệnh"** (2 outputs)

```js
const LOT = 'lot1';
const cmd = msg.payload;
const reqId = Date.now().toString(36) + Math.random().toString(36).slice(2, 6);

// Kiểm tra trước để phản hồi nhanh cho người dùng; thiết bị vẫn là bên quyết định cuối cùng
const s = flow.get('summary');
if (cmd === 'ENTRY' && s && s.available === 0) {
    return [null, { payload: 'Bãi đang đầy – lệnh vẫn được gửi để thiết bị xác nhận' }];
}

const pending = flow.get('pendingCmds', 'memory') || {};
pending[reqId] = { cmd, at: Date.now() };
flow.set('pendingCmds', pending, 'memory');

setTimeout(() => {
    const p = flow.get('pendingCmds', 'memory') || {};
    if (p[reqId]) {
        delete p[reqId];
        flow.set('pendingCmds', p, 'memory');
        node.send([null, { payload: `⚠️ Lệnh ${cmd} không được thiết bị phản hồi sau 5 giây` }]);
    }
}, 5000);

return [{ topic: `huit/nhom19/parking/${LOT}/gate/cmd`, payload: { cmd, reqId } }, null];
```

> Nếu muốn chặn hẳn lệnh ENTRY khi bãi đầy thì giữ nguyên `return` ở trên. Nếu muốn thiết bị tự trả `DENIED_FULL` (để thấy ACK hoạt động khi demo) thì xóa khối `if`.

**function "Xử lý ACK"**

```js
const a = msg.payload;
const p = flow.get('pendingCmds', 'memory') || {};
if (!p[a.reqId]) return null;                    // ACK muộn hoặc không phải của mình
const ms = Date.now() - p[a.reqId].at;
delete p[a.reqId];
flow.set('pendingCmds', p, 'memory');

const text = {
    OK: '✅ Thành công',
    DENIED_FULL: '⛔ Từ chối: bãi đầy',
    BUSY: '⏳ Barie đang bận',
    INVALID: '❓ Lệnh không hợp lệ'
}[a.result] || a.result;
return { payload: `${a.cmd}: ${text} (${ms} ms)` };
```

---

## B3. Bảo mật

### 3.1 Broker có TLS + xác thực (chọn 1)

**Cách A – HiveMQ Cloud (Serverless, miễn phí). Khuyên dùng vì Wokwi kết nối ra Internet được.**
1. Đăng ký tại console.hivemq.cloud → tạo cluster Serverless.
2. Mục **Access Management** → tạo 2 credential: `esp32-lot1` và `nodered` (mỗi bên một mật khẩu riêng).
3. Lấy host dạng `xxxx.s1.eu.hivemq.cloud`, cổng **8883** (TLS).
4. Điền vào `include/secrets.h` (ESP32) và node broker (Node-RED).

**Cách B – Mosquitto tự dựng (có ACL theo topic).** Phù hợp khi chạy phần cứng thật trong mạng LAN.

`mosquitto.conf`:
```conf
listener 8883
cafile   /etc/mosquitto/certs/ca.crt
certfile /etc/mosquitto/certs/server.crt
keyfile  /etc/mosquitto/certs/server.key
allow_anonymous false
password_file /etc/mosquitto/passwd
acl_file      /etc/mosquitto/acl
```

`acl` (nguyên tắc **quyền tối thiểu**: ESP32 không được tự gửi lệnh cho chính nó, Node-RED không được giả mạo trạng thái ô):
```conf
user esp32-lot1
topic write huit/nhom19/parking/lot1/slot/+/state
topic write huit/nhom19/parking/lot1/summary
topic write huit/nhom19/parking/lot1/gate/state
topic write huit/nhom19/parking/lot1/gate/cmd/ack
topic write huit/nhom19/parking/lot1/event
topic write huit/nhom19/parking/lot1/heartbeat
topic write huit/nhom19/parking/lot1/online
topic read  huit/nhom19/parking/lot1/gate/cmd

user nodered
topic read  huit/nhom19/parking/#
topic write huit/nhom19/parking/+/gate/cmd
```

Tạo tài khoản: `mosquitto_passwd -c /etc/mosquitto/passwd esp32-lot1` rồi `mosquitto_passwd /etc/mosquitto/passwd nodered`.

### 3.2 Bảo vệ Node-RED

Tạo hash mật khẩu: `npx node-red admin hash-pw`, rồi thêm vào `settings.js`:

```js
adminAuth: {   // bảo vệ trang chỉnh flow (http://localhost:1880)
    type: "credentials",
    users: [{ username: "admin", password: "$2b$08$...hash...", permissions: "*" }]
},
httpNodeAuth: { user: "nhom19", pass: "$2b$08$...hash..." },   // bảo vệ Dashboard /ui
```

### 3.3 Checklist bí mật
- [ ] `include/secrets.h` có trong `.gitignore`, chỉ commit `secrets.example.h`.
- [ ] `nodered/*_cred.json` không được commit (đã có trong `.gitignore`).
- [ ] Không hard-code mật khẩu trong `flows.json`.

---

## B4. Lưu trữ (tóm tắt)

| Dữ liệu | Trước | Sau |
|---|---|---|
| Lịch sử vào/ra | `logs/parking_log.csv`, ghi theo suy đoán | Bảng `events` trong `logs/parking.db` (SQLite), ghi theo sự kiện thật, truy vấn SQL được |
| Bộ đếm Vào/Ra | `context` trên RAM, khởi động lại là mất | `flow` context lưu ra file (`localfilesystem`) |
| Trạng thái ô hiện tại | Không có | Retained message trên broker + map `slots` trong flow |

> Muốn nâng cấp tiếp: thay SQLite bằng InfluxDB + Grafana để vẽ biểu đồ công suất bãi theo giờ.

---

## B5. Kịch bản kiểm thử nghiệm thu

Mở MQTTX subscribe `huit/nhom19/parking/#` song song với Dashboard.

| # | Thao tác | Kết quả mong đợi | Chứng minh khắc phục |
|---|---|---|---|
| 1 | Để hệ thống chạy yên 1 phút | Chỉ có `heartbeat` mỗi 10 giây | Hết gửi định kỳ cả bãi |
| 2 | Gạt switch ô 2 sang có xe | **1** tin `/slot/2/state` + 1 tin `/summary`; trên Dashboard chỉ ô 2 đổi màu | Cập nhật đúng 1 ô |
| 3 | Nhấn "Xe đến" | `/event` ENTRY, `/gate/state` OPEN, summary `pending=1` | Sự kiện tường minh |
| 4 | Sau bước 3, gạt switch ô 1 | `/slot/1/state`, summary `pending=0` | Ô do cảm biến quyết định |
| 5 | Nhấn "Xe đến" nhưng không gạt ô nào, chờ 60s | `/event` PENDING_EXPIRED, `available` tăng lại | Xử lý xe quay đầu |
| 6 | Gạt cả 3 ô sang có xe, nhấn "Xe đến" | `/event` DENIED_FULL, còi bíp 3 lần, barie không mở | Fail-safe tại thiết bị |
| 7 | Bãi đầy, bấm "CHO XE VÀO" trên Dashboard (đã xóa khối kiểm tra trước) | Toast `⛔ Từ chối: bãi đầy`; **không ô nào bị đổi trạng thái** | Sửa lỗi lệnh từ xa gọi `parkCar()` + có ACK |
| 8 | Bấm "CHO XE VÀO" 2 lần thật nhanh | Lần 2 nhận `⏳ Barie đang bận` | ACK phản ánh đúng thực tế |
| 9 | Dừng Wokwi | `/online` = `offline` (LWT) trong khoảng 20 giây; Dashboard báo mất kết nối | Giám sát thiết bị |
| 10 | Bãi đầy 30 giây | Toast cảnh báo; mở 1 ô → toast "có chỗ trống trở lại" | Rule 2 chạy bằng timer |
| 11 | Khởi động lại Node-RED | Dashboard hiện lại đúng trạng thái từng ô (retained); bộ đếm Vào/Ra giữ nguyên | Lưu trữ bền vững |
| 12 | Dùng MQTTX kết nối broker **không có mật khẩu** rồi publish vào `gate/cmd` | Bị từ chối kết nối | Bảo mật |

---

## B6. Demo khả năng mở rộng (điểm cộng khi bảo vệ)

Tăng từ 3 lên 6 ô **chỉ bằng cấu hình**:

1. `include/config.h`:
   ```cpp
   constexpr uint8_t SLOT_SENSOR_PINS[] = {12, 14, 27, 4, 13, 16};
   constexpr uint8_t SLOT_LED_PINS[]    = {26, 32, 33, 17, 2, 0};
   ```
   > Chọn chân chưa dùng; tránh GPIO 34–39 làm LED (chỉ là chân input), tránh 6–11 (dành cho flash). GPIO 0/2/12 là chân strapping, dùng được sau khi boot nhưng khi chạy phần cứng thật nên ưu tiên chân khác.
2. `diagram.json`: thêm 3 `wokwi-slide-switch` + 3 `wokwi-led` và nối dây tương ứng.
3. `pio run` → chạy lại.

**Không phải sửa** slot_manager, gate_controller, network_mqtt, hay bất kỳ node Node-RED nào: Dashboard tự hiện 6 ô, gauge tự chỉnh max = 6.

---

## B7. Cập nhật tài liệu

- [ ] `README.md`: sửa sơ đồ kiến trúc 4 tầng, danh sách topic (mục 1.2), cấu trúc thư mục, kịch bản test (B5).
- [ ] Báo cáo `Nhom19_DeTai13.md`: thêm mục **"Thiết kế topic & tối ưu băng thông"** với bảng so sánh ở mục 1.2, và mục **"Bảo mật"**.
- [ ] `demo/demo_3D.html`: đổi các topic hiển thị (`parking/status`, `parking/gate/command`) cho khớp với topic mới.
- [ ] Commit: `git add -A && git commit -m "Refactor kien truc: topic theo o, event, ACK, TLS"`.

---

## Phụ lục – Bảng so sánh để trình bày với giảng viên

| Tiêu chí | Trước | Sau |
|---|---|---|
| Đơn vị cập nhật | Cả bãi | **Từng ô** |
| Cơ chế gửi | Định kỳ 2 giây (polling) + mỗi sự kiện | **Chỉ khi thay đổi**, có heartbeat riêng |
| Kích thước gói tin | Tăng theo số ô; khoảng hơn 10 ô là JSON hỏng | **Cố định ~45 B** |
| Thêm ô đỗ | Sửa firmware + 3 chỗ trong Node-RED | **Thêm 2 số vào mảng cấu hình** |
| Nguồn sự thật | Cổng tự gán ô | **Cảm biến từng ô** |
| Đếm lượt xe | Suy ra từ chênh lệch `free` (có thể sai) | **Sự kiện ENTRY/EXIT, QoS 1** |
| Lệnh điều khiển | QoS 0, không phản hồi, có lỗi gọi `parkCar()` | **QoS 1 + reqId + ACK + timeout** |
| Bảo mật | Broker công cộng, không mã hóa | **TLS + user/password (+ ACL)** |
| Lưu trữ | CSV + RAM | **SQLite + context lưu ra file** |
| Phân tách module | Các module gọi chéo nhau (gate gọi MQTT, MQTT gọi gate) | **Callback, `main.cpp` là nơi duy nhất nối các module** |
