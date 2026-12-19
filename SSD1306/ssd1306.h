#pragma once
#include <stdint.h>

#define OLED_ADDR 0x3C

extern const uint8_t FONT_L[5];
extern const uint8_t FONT_U[5];
extern const uint8_t FONT_A[5];
extern const uint8_t FONT_N[5];


uint8_t sendCommands(const uint8_t *cmds, uint8_t len);
uint8_t sendData(const uint8_t *data, uint8_t len);


uint8_t setCursor(uint8_t col, uint8_t page);
uint8_t oledInit();
uint8_t oledClear();
uint8_t drawLetter(uint8_t col, uint8_t page, const uint8_t *font);