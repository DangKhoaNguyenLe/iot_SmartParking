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
