#include "ssd1306.h"
#include <Wire.h>

const uint8_t FONT_L[5] = {0x7F, 0x40, 0x40, 0x40, 0x40};
const uint8_t FONT_U[5] = {0x3F, 0x40, 0x40, 0x40, 0x3F};
const uint8_t FONT_A[5] = {0x7E, 0x11, 0x11, 0x11, 0x7E};
const uint8_t FONT_N[5] = {0x7F, 0x04, 0x08, 0x10, 0x7F};

uint8_t sendCommands(const uint8_t *cmds, uint8_t len) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write(0x00);
  for (uint8_t i = 0; i < len; i++) {
    Wire.write(cmds[i]);
  }
  return Wire.endTransmission();
}

uint8_t sendData(const uint8_t *data, uint8_t len) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write(0x40);
  for (uint8_t i = 0; i < len; i++) {
    Wire.write(data[i]);
  }
  return Wire.endTransmission();
}

uint8_t setCursor(uint8_t col, uint8_t page) {
  uint8_t cmds[6] = {0x21, col, 127, 0x22, page, 7};
  return sendCommands(cmds, 6);
}

uint8_t oledInit() {
  const uint8_t initCmds[] = {
    0xAE,
    0x8D, 0x14,
    0x20, 0x00,
    0xA4,
    0xAF
  };
  return sendCommands(initCmds, sizeof(initCmds));
}

uint8_t oledClear() {
  uint8_t err = setCursor(0, 0);
  if (err != 0) return err;

  uint8_t zeros[16] = {0};
  for (uint8_t i = 0; i < 64; i++) {
    err = sendData(zeros, 16);
    if (err != 0) return err;
  }
  return 0;
}

uint8_t drawLetter(uint8_t col, uint8_t page, const uint8_t *font) {
  uint8_t buf[6] = {font[0], font[1], font[2], font[3], font[4], 0x00};
  uint8_t err = setCursor(col, page);
  if (err != 0) return err;
  return sendData(buf, 6);
}