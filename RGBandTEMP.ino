#include <Wire.h>
#include <Adafruit_MLX90614.h>
#include <Adafruit_TCS34725.h>

// Define two I2C buses
TwoWire I2C_MLX = TwoWire(0);  // Bus 0 for MLX90614 (default)
TwoWire I2C_TCS = TwoWire(1);  // Bus 1 for TCS34725

// Sensor objects
Adafruit_MLX90614 mlx;
Adafruit_TCS34725 tcs = Adafruit_TCS34725(
  TCS34725_INTEGRATIONTIME_154MS,
  TCS34725_GAIN_4X
);

void setup() {
  Serial.begin(115200);

  // Start both I2C buses with custom SDA/SCL
  I2C_MLX.begin(21, 22);  // SDA, SCL for MLX90614
  I2C_TCS.begin(18, 19);  // SDA, SCL for TCS34725

  // Initialize MLX90614 sensor on I2C_MLX
  if (!mlx.begin(0x5A, &I2C_MLX)) {
    Serial.println("MLX90614 not found!");
    while (1);
  }

  // Initialize TCS34725 sensor on I2C_TCS
  if (!tcs.begin(0x29, &I2C_TCS)) {
    Serial.println("TCS34725 not found!");
    while (1);
  }

  Serial.println("Sensors initialized successfully");
}

void loop() {
  // Read temperature from MLX90614
  float tempC = mlx.readObjectTempC();
  Serial.print("Temp (C): ");
  Serial.println(tempC);

  // Read RGB values from TCS34725
  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);
  Serial.printf("RGB: R=%d, G=%d, B=%d, Clear=%d\n", r, g, b, c);

  delay(1000);
}
