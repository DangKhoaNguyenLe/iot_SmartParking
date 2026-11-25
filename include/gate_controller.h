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
