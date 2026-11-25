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

  // 1. Siêu âm: phát TRIG định kỳ, ECHO được ngắt đo → không chặn loop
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

  // 2. Tự đóng barie có cơ chế CHỐNG KẸP XE (Anti-pinch):
  // Nếu xe vẫn đang dừng dưới vùng cảm biến cổng (carAtGate == true), gia hạn timer mở cổng,
  // tuyệt đối không hạ thanh chắn xuống đè vào xe.
  if (state == BarrierState::OPEN) {
    if (carAtGate) {
      openedAt = now;
    } else if (now - openedAt >= BARRIER_OPEN_DURATION) {
      setBarrier(BarrierState::CLOSED);
    }
  }

  // 3. Nút bấm
  if (buttonPressed(btnEntry, now)) gate_requestEntry("BUTTON");
  if (buttonPressed(btnExit, now))  gate_requestExit("BUTTON");

  // 4. Hủy lượt chờ quá hạn
  expirePending(now);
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
