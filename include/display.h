#pragma once
#include <Arduino.h>

void display_init();
void display_update();                                   // buzzer non-blocking
void display_showFree(uint8_t available, uint8_t total); // chỉ dòng 1
void display_showSlot(uint8_t slotId, bool occupied);    // chỉ 1 ký tự ở dòng 2
void display_beep(uint8_t times, uint16_t freqHz = 2000);
