#include <Wire.h>
#include "ssd1306.h"

void setup() {
  Serial.begin(9600);
  Wire.begin();

  if (oledInit() != 0)  { Serial.println("Init loi");  return; }
  if (oledClear() != 0) { Serial.println("Clear loi"); return; }

  uint8_t col = 52;
  drawLetter(col,      3, FONT_L);
  drawLetter(col + 6,  3, FONT_U);
  drawLetter(col + 12, 3, FONT_A);
  drawLetter(col + 18, 3, FONT_N);

  Serial.println("Da in LUAN");
}

void loop() {
}