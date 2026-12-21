#include <Wire.h>
#include <Adafruit_MLX90614.h>

// Create sensor object
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // SDA = 21, SCL = 22 (ESP32 default I2C pins)

  if (!mlx.begin()) {
    Serial.println("Error: MLX90614 not detected. Check wiring!");
    while (1);
  }

  Serial.println("MLX90614 IR Temperature Sensor Initialized");
}

void loop() {
  float ambientTemp = mlx.readAmbientTempC();
  float objectTemp = mlx.readObjectTempC();

  Serial.print("Ambient Temperature: ");
  Serial.print(ambientTemp);
  Serial.print(" °C\t");

  Serial.print("Object Temperature: ");
  Serial.print(objectTemp);
  Serial.println(" °C");

  delay(1000);
}



