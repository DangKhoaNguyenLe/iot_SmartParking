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

// ---- Cờ ghi nhận cổng vừa mở bởi Siêu âm / Điều khiển từ xa (để không đếm trùng ENTRY khi xe vào ô) ----
static bool     waitingForSlotEntry = false;
static uint32_t waitingEntrySince   = 0;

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

static void expirePending(uint32_t now) {
  if (waitingForSlotEntry && (now - waitingEntrySince >= PENDING_ENTRY_TIMEOUT)) {
    waitingForSlotEntry = false;
  }
}

void gate_init(GateEventCallback ev, GateStateCallback st) {
  onEvent = ev;
  onState = st;
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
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

  // 3. Hủy lượt chờ quá hạn
  expirePending(now);
}

GateResult gate_requestEntry(const char* source) {
  if (gate_getAvailable() == 0) { emit("DENIED_FULL", source); return GateResult::DENIED_FULL; }
  if (state == BarrierState::OPEN) return GateResult::BUSY;
  waitingForSlotEntry = true;
  waitingEntrySince   = millis();
  setBarrier(BarrierState::OPEN);
  emit("ENTRY", source);
  return GateResult::OK;
}

GateResult gate_requestExit(const char* source) {
  if (state == BarrierState::OPEN) return GateResult::BUSY;
  setBarrier(BarrierState::OPEN);
  emit("EXIT", source);
  return GateResult::OK;
}

void gate_forceClose(const char* source) {
  waitingForSlotEntry = false;
  setBarrier(BarrierState::CLOSED);
  emit("FORCE_CLOSE", source);
}

void gate_notifySlotOccupied(uint8_t slotId) {
  // Nếu xe vừa đi qua cổng (ULTRASONIC / REMOTE) đang chạy vào ô:
  // khớp lượt vào này vào ô đỗ, không đếm trùng ENTRY và không mở lại Barie.
  if (waitingForSlotEntry) {
    waitingForSlotEntry = false;
    return;
  }
  // Trường hợp kích hoạt trực tiếp cảm biến ô: mở Barie & phát sự kiện ENTRY cho ô đó
  char src[16];
  snprintf(src, sizeof(src), "SLOT_%u", slotId);
  setBarrier(BarrierState::OPEN);
  openedAt = millis();
  emit("ENTRY", src);
}

void gate_notifySlotFreed(uint8_t slotId) {
  // Khi cảm biến ô báo xe rời khỏi vị trí -> tự động mở Barie cho xe ra & phát sự kiện EXIT
  char src[16];
  snprintf(src, sizeof(src), "SLOT_%u", slotId);
  setBarrier(BarrierState::OPEN);
  openedAt = millis();
  emit("EXIT", src);
}

bool    gate_isOpen()            { return state == BarrierState::OPEN; }
uint8_t gate_getPendingEntries() { return waitingForSlotEntry ? 1 : 0; }
int     gate_getDistance()       { return distanceCm; }

uint8_t gate_getAvailable() {
  // Số chỗ trống luôn khớp 100% với số cảm biến/đèn LED ô đỗ đang trống
  return slotManager_getFreeCount();
}

const char* gateResultToString(GateResult r) {
  switch (r) {
    case GateResult::OK:          return "OK";
    case GateResult::DENIED_FULL: return "DENIED_FULL";
    case GateResult::BUSY:        return "BUSY";
  }
  return "UNKNOWN";
}
