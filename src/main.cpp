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
  if (occupied) gate_notifySlotOccupied(id);
  else          gate_notifySlotFreed(id);
  display_showSlot(id, occupied);
  net_publishSlot(id, occupied);            // CHỈ gửi ô vừa thay đổi
}

static void onGateEvent(const char* type, const char* source) {
  Serial.printf("[Gate] %s (%s)\n", type, source);
  if (strcmp(type, "DENIED_FULL") == 0) {
    display_beep(3, 2500); // Cảnh báo 3 hồi (tần số cao) khi có xe đến mà bãi đã đầy
  } else {
    display_beep(1, 1500); // 1 tiếng bíp ngắn xác nhận sự kiện cổng bình thường
  }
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
  bool justBecameFull = (lastAvailable > 0 && available == 0);
  lastAvailable = available;
  lastPending   = pending;
  display_showFree(available, TOTAL_SLOTS);
  if (justBecameFull) {
    display_beep(2, 1200); // Thông báo 2 hồi ngay khi ô cuối cùng vừa đầy
  }
  net_publishSummary(TOTAL_SLOTS, slotManager_getOccupiedCount(), pending, available);
}

void setup() {
  Serial.begin(115200);
  Serial.println("================================================");
  Serial.println("  HE THONG BAI DO XE MINI THONG MINH IOT (ESP32)");
  Serial.println("                Nhom 19 - De tai 13             ");
  Serial.println("================================================");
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
  delay(10); // Nhường CPU để Wokwi Simulator luôn đạt 100% tốc độ thời gian thực
}
