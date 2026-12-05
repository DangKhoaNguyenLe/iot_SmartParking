#include "slot_manager.h"
#include "config.h"

struct Slot {
  uint8_t           trigPin;
  uint8_t           echoPin;
  uint8_t           ledPin;
  volatile uint32_t echoStart;
  volatile uint32_t echoWidth;
  volatile bool     echoReady;
  int               distanceCm;
  bool              occupied;      // trạng thái đã xác nhận (sau debounce)
  bool              lastRaw;       // lần đọc thô gần nhất (sau trễ ngưỡng)
  uint32_t          rawChangedAt;  // thời điểm lần đọc thô thay đổi
};

static Slot slots[TOTAL_SLOTS];
static SlotChangeCallback onChange = nullptr;
static uint8_t  occupiedCount = 0;
static uint8_t  activeSlot = 0;
static uint32_t lastPingAt = 0;

static void IRAM_ATTR onSlotEcho(void* arg) {
  Slot* s = static_cast<Slot*>(arg);
  if (digitalRead(s->echoPin)) {
    s->echoStart = micros();
  } else {
    s->echoWidth = micros() - s->echoStart;
    s->echoReady = true;
  }
}

static void triggerSlot(Slot& s) {
  noInterrupts();
  s.echoReady = false;
  interrupts();
  digitalWrite(s.trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(s.trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(s.trigPin, LOW);
}

void slotManager_init(SlotChangeCallback cb) {
  onChange = cb;
  occupiedCount = 0;
  activeSlot = 0;
  uint32_t now = millis();
  for (uint8_t i = 0; i < TOTAL_SLOTS; i++) {
    Slot& s = slots[i];
    s.trigPin      = SLOT_TRIG_PINS[i];
    s.echoPin      = SLOT_ECHO_PINS[i];
    s.ledPin       = SLOT_LED_PINS[i];
    s.echoStart    = 0;
    s.echoWidth    = 0;
    s.echoReady    = false;
    s.distanceCm   = 999;
    s.occupied     = false;
    s.lastRaw      = false;
    s.rawChangedAt = now;

    pinMode(s.trigPin, OUTPUT);
    digitalWrite(s.trigPin, LOW);
    pinMode(s.echoPin, INPUT);
    attachInterruptArg(digitalPinToInterrupt(s.echoPin), onSlotEcho, &s, CHANGE);

    pinMode(s.ledPin, OUTPUT);
    digitalWrite(s.ledPin, LOW);
  }
  if (TOTAL_SLOTS > 0) {
    lastPingAt = now;
    triggerSlot(slots[0]);
  }
}

void slotManager_update() {
  if (TOTAL_SLOTS == 0) return;
  uint32_t now = millis();

  // 1. Thu kết quả echo nếu có và chuyển sang phát xung ô kế tiếp mỗi SLOT_PING_INTERVAL
  if (now - lastPingAt >= SLOT_PING_INTERVAL) {
    Slot& cur = slots[activeSlot];
    bool ready = false;
    uint32_t width = 0;
    noInterrupts();
    ready = cur.echoReady;
    width = cur.echoWidth;
    cur.echoReady = false;
    interrupts();

    cur.distanceCm = ready ? (int)(width / 58) : 999;

    // Trễ ngưỡng (Hysteresis) tránh nhấp nháy quanh 100cm
    bool raw = cur.lastRaw;
    if (!raw && cur.distanceCm < SLOT_THRESHOLD_DIST) {
      raw = true;
    } else if (raw && cur.distanceCm > SLOT_THRESHOLD_DIST + SLOT_DIST_HYSTERESIS) {
      raw = false;
    }

    if (raw != cur.lastRaw) {
      cur.lastRaw = raw;
      cur.rawChangedAt = now;
    }

    activeSlot = (activeSlot + 1) % TOTAL_SLOTS;
    lastPingAt = now;
    triggerSlot(slots[activeSlot]);
  }

  // 2. Xác nhận đổi trạng thái sau khi ổn định >= SLOT_DEBOUNCE_MS
  for (uint8_t i = 0; i < TOTAL_SLOTS; i++) {
    Slot& s = slots[i];
    if (s.lastRaw != s.occupied && now - s.rawChangedAt >= SLOT_DEBOUNCE_MS) {
      s.occupied = s.lastRaw;
      occupiedCount += s.occupied ? 1 : -1;
      digitalWrite(s.ledPin, s.occupied ? HIGH : LOW);
      if (onChange) onChange(i + 1, s.occupied);   // CHỈ báo đúng ô này
    }
  }
}

bool slotManager_isOccupied(uint8_t id) {
  return (id >= 1 && id <= TOTAL_SLOTS) ? slots[id - 1].occupied : false;
}
uint8_t slotManager_getOccupiedCount() { return occupiedCount; }
uint8_t slotManager_getFreeCount()     { return TOTAL_SLOTS - occupiedCount; }
