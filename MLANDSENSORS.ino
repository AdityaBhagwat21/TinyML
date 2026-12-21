#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MLX90614.h>
#include <Adafruit_TCS34725.h>
#include <MicroTFLite.h>  // John O'Sullivan’s wrapper
#include "oil_model_data.h"  // Your .tflite model array

// ─── Sensor Buses ─────────────────────────────────────────────
TwoWire I2C_MLX = TwoWire(0);  // MLX90614
TwoWire I2C_TCS = TwoWire(1);  // TCS34725

Adafruit_MLX90614 mlx;
Adafruit_TCS34725 tcs = Adafruit_TCS34725(
  TCS34725_INTEGRATIONTIME_154MS,
  TCS34725_GAIN_4X
);

// ─── TFLite Globals ───────────────────────────────────────────
constexpr int kTensorArenaSize = 10 * 1024;
alignas(16) uint8_t tensor_arena[kTensorArenaSize];
const char* kLabels[4] = { "Fresh", "Used_Once", "Used_Twice", "Unsafe" };

// ─── User Selection ───────────────────────────────────────────
// Hardcoded for now: 0=coconut, 1=groundnut, etc.
uint8_t selectedOil = 1;  // groundnut

void setup() {
  Serial.begin(115200);
  while (!Serial) ;

  // ─── Sensor Setup ──────────────────────────────────────────
 I2C_MLX.begin(21, 22);  // SDA=21, SCL=22  → for MLX90614
 I2C_TCS.begin(18, 19);  // SDA=18, SCL=19  → for TCS34725

  if (!mlx.begin(0x5A, &I2C_MLX)) {
    Serial.println("MLX90614 not found!");
    while (1);
  }

  if (!tcs.begin(0x29, &I2C_TCS)) {
    Serial.println("TCS34725 not found!");
    while (1);
  }

  Serial.println("Sensors initialized");

  // ─── Model Setup ───────────────────────────────────────────
  if (!ModelInit(oil_quality_model_tflite, tensor_arena, kTensorArenaSize)) {
    Serial.println("Model init failed");
    while (1);
  }

  Serial.println("Model ready\n");
  ModelPrintInputTensorDimensions();
  ModelPrintOutputTensorDimensions();
  Serial.println();
}

void runInference(float* input9) {
  for (uint32_t i = 0; i < 9; ++i) {
    if (!ModelSetInput(input9[i], i, true)) {
      Serial.println("SetInput fail");
      return;
    }
  }

  if (!ModelRunInference()) {
    Serial.println("RunInference fail");
    return;
  }

  float maxScore = 0;
  int maxIdx = 0;
  for (int i = 0; i < 4; ++i) {
    float s = ModelGetOutput(i);
    Serial.print(kLabels[i]);
    Serial.print(": ");
    Serial.println(s, 4);
    if (s > maxScore) {
      maxScore = s;
      maxIdx = i;
    }
  }

  Serial.print("Predicted: ");
  Serial.print(kLabels[maxIdx]);
  Serial.print("  (");
  Serial.print(maxScore * 100, 1);
  Serial.println("%)\n");
}

void loop() {
  // ─── Read Sensor Values ───────────────────────────────────
  float tempC = mlx.readObjectTempC();
  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);

  Serial.printf("Temp: %.2f C\n", tempC);
  Serial.printf("RGB Raw: R=%d G=%d B=%d\n", r, g, b);

  // ─── One-Hot Oil Encoding ─────────────────────────────────
  float input[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
  if (selectedOil < 5) input[selectedOil] = 1.0;

  // Normalize RGB to 0–255 range
  float maxRGB = max(r, max(g, b));
  if (maxRGB == 0) maxRGB = 1; // avoid divide by zero

  float normR = (r / maxRGB) * 255.0;
  float normG = (g / maxRGB) * 255.0;
  float normB = (b / maxRGB) * 255.0;

  input[5] = normR;
  input[6] = normG;
  input[7] = normB;


  input[8] = tempC;

  Serial.printf("RGB Normalized: R=%.1f G=%.1f B=%.1f\n", input[5], input[6], input[7]);

  // ─── Run Model ────────────────────────────────────────────
  runInference(input);
  delay(5000);
}
