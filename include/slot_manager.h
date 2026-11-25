#pragma once
#include <Arduino.h>

typedef void (*SlotChangeCallback)(uint8_t slotId, bool occupied);   // slotId bắt đầu từ 1

void    slotManager_init(SlotChangeCallback onChange);
void    slotManager_update();
bool    slotManager_isOccupied(uint8_t slotId);
uint8_t slotManager_getOccupiedCount();
uint8_t slotManager_getFreeCount();
