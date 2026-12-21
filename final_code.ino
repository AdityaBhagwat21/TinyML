// OilQualityWebServer.ino
// Single-file sketch using synchronous WebServer to avoid tcp_alloc issues
// Combines sensors (MLX90614 + TCS34725) + MicroTFLite model inference
// Serves a small web UI that triggers prediction via AJAX and returns JSON.

// ---- includes ----
#include <WiFi.h>
#include <WebServer.h>               // synchronous server from ESP32 core
#include <Wire.h>
#include <Adafruit_MLX90614.h>
#include <Adafruit_TCS34725.h>
#include <MicroTFLite.h>             // MicroTFLite wrapper you used before
#include "oil_model_data.h"          // your .tflite as byte array

// ---- WiFi credentials (change these) ----
const char* ssid     = "SSID_name";
const char* password = "Password";

// ---- server ----
WebServer server(80);

// ---- I2C buses and sensors ----
TwoWire I2C_MLX = TwoWire(0);  // MLX90614 on dedicated TwoWire
TwoWire I2C_TCS = TwoWire(1);  // TCS34725 on second bus

Adafruit_MLX90614 mlx;
Adafruit_TCS34725 tcs = Adafruit_TCS34725(
  TCS34725_INTEGRATIONTIME_154MS,
  TCS34725_GAIN_4X
);

// ---- MicroTFLite globals ----
constexpr int kTensorArenaSize = 10 * 1024;
alignas(16) uint8_t tensor_arena[kTensorArenaSize];
const char* kLabels[4] = { "Fresh", "Used_Once", "Used_Twice", "Unsafe" };

// ---- state ----
volatile uint8_t selectedOil = 1; // default (0..4) coconut..sunflower

// ---- webpage (served at "/") ----
const char pageHtml[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>Oil Quality - ESP32</title>
</head>
<body>
  <h2>Oil Quality Monitor</h2>
  <label for="oil">Select oil:</label>
  <select id="oil">
    <option value="0">Coconut</option>
    <option value="1">Groundnut</option>
    <option value="2">Mustard</option>
    <option value="3">Soybean</option>
    <option value="4">Sunflower</option>
  </select>
  <button onclick="runPredict()">Run Prediction</button>
  <pre id="result">No prediction yet.</pre>

<script>
async function runPredict(){
  const oil = document.getElementById('oil').value;
  const resEl = document.getElementById('result');
  resEl.textContent = 'Running prediction...';

  try {
    const r = await fetch('/predict?oil=' + encodeURIComponent(oil));
    if (!r.ok) {
      resEl.textContent = 'Server error: ' + r.status;
      return;
    }
    const j = await r.json();
    resEl.textContent = JSON.stringify(j, null, 2);
  } catch (err) {
    resEl.textContent = 'Fetch error: ' + err;
  }
}
</script>
</body>
</html>
)rawliteral";

// ---- helper: JSON sender ----
void sendJSONResponse(const String &payload) {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", payload);
}

// ---- sensor read + normalize helper ----
void readSensors(float &tempC, float &normR, float &normG, float &normB, uint16_t &rawR, uint16_t &rawG, uint16_t &rawB) {
  // Read temperature
  tempC = mlx.readObjectTempC();

  // Read raw RGB
  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);
  rawR = r; rawG = g; rawB = b;

  // Normalization approach: scale so max channel -> 255 (if all zero, leave zeros)
  uint32_t maxv = r;
  if (g > maxv) maxv = g;
  if (b > maxv) maxv = b;
  if (maxv == 0) maxv = 1; // avoid div by zero

  normR = ((float)r / (float)maxv) * 255.0f;
  normG = ((float)g / (float)maxv) * 255.0f;
  normB = ((float)b / (float)maxv) * 255.0f;
}

// ---- run inference: fills predicted index and confidence and prints to Serial ----
bool runModelInference(const float input9[9], int &predIdx, float &predConfidence) {
  // Set inputs
  for (int i = 0; i < 9; ++i) {
    if (!ModelSetInput(input9[i], i, true)) {
      Serial.printf("SetInput failed at %d\n", i);
      return false;
    }
  }

  // Run inference
  if (!ModelRunInference()) {
    Serial.println("ModelRunInference failed");
    return false;
  }

  // Read outputs (4 classes)
  predIdx = 0;
  predConfidence = 0.0f;
  for (int i = 0; i < 4; ++i) {
    float s = ModelGetOutput(i);
    if (s > predConfidence) { predConfidence = s; predIdx = i; }
  }
  return true;
}

// ---- HTTP handler: /predict?oil=X ----
void handlePredict() {
  if (!server.hasArg("oil")) {
    server.send(400, "text/plain", "Missing oil parameter");
    return;
  }

  String oilStr = server.arg("oil");
  int oilIdx = oilStr.toInt();
  if (oilIdx < 0 || oilIdx > 4) oilIdx = 0;
  selectedOil = (uint8_t)oilIdx;

  // Read sensors
  float tempC, nR, nG, nB;
  uint16_t rawR, rawG, rawB;
  readSensors(tempC, nR, nG, nB, rawR, rawG, rawB);

  // Prepare input vector: [one-hot 5 elements] + [R,G,B] + [Temp]
  float input9[9] = {0};
  for (int i = 0; i < 5; ++i) input9[i] = 0.0f;
  input9[selectedOil] = 1.0f;
  // Put normalized RGB (0-255)
  input9[5] = nR;
  input9[6] = nG;
  input9[7] = nB;
  input9[8] = tempC;

  // Run inference
  int predIdx = -1;
  float predConf = 0.0f;
  bool ok = runModelInference(input9, predIdx, predConf);

  // Build JSON result
  String json = "{";
  json += "\"ok\":"; json += ok ? "true" : "false"; json += ",";
  json += "\"oil_index\":"; json += selectedOil; json += ",";
  json += "\"raw_rgb\":{\"R\":"; json += rawR; json += ",\"G\":"; json += rawG; json += ",\"B\":"; json += rawB; json += "},";
  json += "\"norm_rgb\":{\"R\":"; json += String(nR,1); json += ",\"G\":"; json += String(nG,1); json += ",\"B\":"; json += String(nB,1); json += "},";
  json += "\"temp_C\":"; json += String(tempC,2); json += ",";
  if (ok) {
    json += "\"prediction\":{\"class\":\""; json += kLabels[predIdx]; json += "\",";
    json += "\"index\":"; json += predIdx; json += ",";
    json += "\"confidence\":"; json += String(predConf,4);
    json += "}";
  } else {
    json += "\"prediction\":null";
  }
  json += "}";

  // Log server-side
  Serial.println("---- Prediction result ----");
  Serial.println(json);
  sendJSONResponse(json);
}

// ---- root handler ----
void handleRoot() {
  server.send_P(200, "text/html", pageHtml);
}

// ---- setup ----
void setup() {
  Serial.begin(115200);
  delay(10);
  Serial.println();
  Serial.println("=== Oil Quality Monitor (ESP32) ===");

  // ---- WiFi connect (print only once) ----
  Serial.print("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 60) {
    delay(500);
    Serial.print('.');
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("WiFi connected, IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println();
    Serial.println("WiFi connect failed (continuing in AP-less mode)");
  }

  // ---- initialize sensors (I2C pins fixed per your hardware) ----
  I2C_MLX.begin(21, 22);   // MLX90614 SDA=21, SCL=22
  I2C_TCS.begin(18, 19);   // TCS34725 SDA=18, SCL=19

  if (!mlx.begin(0x5A, &I2C_MLX)) {
    Serial.println("MLX90614 not found!");
    // do not hang here; server can still run (returns errors)
  } else {
    Serial.println("MLX90614 ready");
  }

  if (!tcs.begin(0x29, &I2C_TCS)) {
    Serial.println("TCS34725 not found!");
  } else {
    Serial.println("TCS34725 ready");
  }

  // ---- initialize model ----
  Serial.println("Initializing model...");
  if (!ModelInit(oil_quality_model_tflite, tensor_arena, kTensorArenaSize)) {
    Serial.println("Model init failed (halting)");
    while (1) { delay(1000); }
  }
  Serial.println("Model ready");
  ModelPrintInputTensorDimensions();
  ModelPrintOutputTensorDimensions();

  // ---- configure web server routes ----
  server.on("/", HTTP_GET, handleRoot);
  server.on("/predict", HTTP_GET, handlePredict);

  server.begin();
  Serial.println("HTTP server started");
}

// ---- main loop ----
void loop() {
  // handle HTTP requests (blocking webserver)
  server.handleClient();

  // keep loop light. heavy work (model) runs only on /predict
  delay(2);
}
