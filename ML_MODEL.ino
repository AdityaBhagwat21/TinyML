#include <Arduino.h>
#include <MicroTFLite.h>      // John O'Sullivan’s lightweight wrapper

#include "oil_model_data.h"   // your model array (float32)

// ******** Tensor arena ********
constexpr int kTensorArenaSize = 10 * 1024;      // adjust if model larger
alignas(16) uint8_t tensor_arena[kTensorArenaSize];

// Labels for the 4 output classes
const char* kLabels[4] = { "Fresh", "Used_Once", "Used_Twice", "Unsafe" };

void setup()
{
  Serial.begin(115200);
  while (!Serial) ;   // wait for serial monitor
  Serial.println("Oil‑Quality inference (MicroTFLite)");

  // ---- Initialise interpreter ----
  if (!ModelInit(oil_quality_model_tflite, tensor_arena, kTensorArenaSize))
  {
    Serial.println("Model init failed");
    while (1) ;
  }
  Serial.println("Model ready\n");
  ModelPrintInputTensorDimensions();
  ModelPrintOutputTensorDimensions();
  Serial.println();
}

void runInference(float* input9)
{
  // Copy 9 floats into input tensor
  for (uint32_t i = 0; i < 9; ++i)
    if (!ModelSetInput(input9[i], i, true)) { Serial.println("SetInput fail"); return; }

  if (!ModelRunInference()) { Serial.println("RunInference fail"); return; }

  // Read 4‑float softmax result
  float maxScore = 0;  int maxIdx = 0;
  for (int i = 0; i < 4; ++i) {
    float s = ModelGetOutput(i);
    Serial.print(kLabels[i]); Serial.print(": "); Serial.println(s,4);
    if (s > maxScore) { maxScore = s; maxIdx = i; }
  }
  Serial.print("Predicted: "); Serial.print(kLabels[maxIdx]);
  Serial.print("  ("); Serial.print(maxScore*100,1); Serial.println("%)\n");
}

void loop()
{
  /* --- demo input: groundnut, used‑twice --- */
  float demo[9] = {
    0,1,0,0,0,          // one‑hot oil type (groundnut)
    65,58,55,           // RGB
    90.5                // °C
  };
  runInference(demo);

  delay(5000);
}
