#include <Wire.h>
#include "Adafruit_TCS34725.h"

// Use safe integration time and gain
Adafruit_TCS34725 tcs = Adafruit_TCS34725(
  TCS34725_INTEGRATIONTIME_600MS, TCS34725_GAIN_1X);

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);  // ESP32 I2C pins: SDA, SCL

  if (tcs.begin()) {
    Serial.println("TCS34725 Initialized Successfully");
  } else {
    Serial.println("Sensor not found. Check wiring!");
    while (1);
  }
}

void loop() {
  uint16_t r, g, b, c;
  float rn, gn, bn;

  tcs.getRawData(&r, &g, &b, &c);
  if (c == 0) c = 1;  // Prevent division by zero

  // Normalize RGB to 0–255
  rn = (float)r / c * 255.0;
  gn = (float)g / c * 255.0;
  bn = (float)b / c * 255.0;

  // Print normalized RGB
  Serial.print("R: ");
  Serial.print((int)rn);
  Serial.print("  G: ");
  Serial.print((int)gn);
  Serial.print("  B: ");
  Serial.println((int)bn);

  delay(1000);
}
