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
