# TinyML - Smart Oil Quality Monitoring

<div align="center">

**A TinyML-powered system that monitors cooking-oil quality using an ESP32 and on-device machine learning.**

[![Platform](https://img.shields.io/badge/Platform-ESP32-blue?logo=espressif)](https://www.espressif.com/)
[![Language](https://img.shields.io/badge/Language-C%2B%2B%20%7C%20Python-orange)](#)
[![ML](https://img.shields.io/badge/Model-TensorFlow%20Lite%20Micro-blueviolet)](https://www.tensorflow.org/lite/microcontrollers)
[![Status](https://img.shields.io/badge/Status-Prototype-success)](#)

</div>

---

## Why TinyML?

Reusing cooking oil without checking its condition can affect food quality and health. **TinyML** combines temperature and color sensing with an optimized machine-learning model to classify oil quality directly on an ESP32—without relying on a cloud service.

The system can classify samples as:

| Classification | Meaning |
|---|---|
| **Fresh** | Suitable for normal use |
| **Used Once** | Used once and suitable for further assessment |
| **Used Twice** | Used multiple times and approaching replacement |
| **Unsafe** | Oil quality is unsafe and should be replaced |

---

## System Overview

```text
TCS34725 RGB Sensor ──┐
                       ├──> ESP32 ──> TensorFlow Lite Micro ──> Quality Class
MLX90614 IR Sensor ────┘                         │
                                                  └──> Wi-Fi Web Dashboard
```

### Key Features

- Real-time RGB and temperature measurement
- Local on-device TinyML inference
- Five supported oil types
- Wi-Fi-hosted web interface
- JSON prediction output
- Modular sensor, ML, integration, and final deployment stages

---

## Hardware Requirements

| Component | Purpose |
|---|---|
| ESP32 development board | Main controller and web server |
| MLX90614 | Infrared object temperature measurement |
| TCS34725 | RGB color measurement |
| Breadboard and jumper wires | Prototyping connections |

### Default I²C Connections

| Sensor | SDA | SCL |
|---|---:|---:|
| MLX90614 | GPIO 21 | GPIO 22 |
| TCS34725 | GPIO 18 | GPIO 19 |

> Both sensors use separate I²C buses to avoid communication conflicts.

---

## Repository Structure

```text
├── Sensor/
│   ├── rgb.ino                  # TCS34725 demonstration
│   ├── temperautre.ino          # MLX90614 demonstration
│   ├── RGBandTEMP.ino           # Combined sensor readings
│   └── README.md
│
├── Machine Learning/
│   ├── Oil_Dataset_OneHot.csv   # Training dataset
│   ├── ML_Model_one_hot.py      # Model training script
│   ├── oil_quality_model.tflite # Trained TensorFlow Lite model
│   └── README.md
│
├── ML_Integration/
│   ├── ML_MODEL.ino             # Model inference test
│   ├── oil_model_data.h         # Model converted to C array
│   └── README.md
│
├── Sensors_and_ML/
│   ├── MLANDSENSORS.ino         # Sensors plus live inference
│   ├── oil_model_data.h
│   └── README.md
│
└── Final_Code/
    ├── final_code.ino           # Wi-Fi server and web dashboard
    ├── oil_model_data.h
    └── README.md
```

---

## Supported Oils

- Coconut
- Groundnut
- Mustard
- Soybean
- Sunflower

---

## Getting Started

### 1. Train or prepare the model

Install Python dependencies and run the training script from the **Machine Learning** folder:

```bash
pip install tensorflow pandas numpy scikit-learn
python "ML_Model_one_hot.py"
```

The script generates `oil_quality_model.tflite`.

### 2. Set up Arduino IDE

1. Install ESP32 board support.
2. Install:
   - `Adafruit MLX90614`
   - `Adafruit TCS34725`
   - `MicroTFLite`
3. Open the sketch you want to test.

### 3. Test sensor and model stages

Use the folders in order:

1. **Sensor** - verify temperature and RGB readings
2. **Machine Learning** - train and export the model
3. **ML_Integration** - test inference on the ESP32
4. **Sensors_and_ML** - combine sensors with the model
5. **Final_Code** - run the complete web application

### 4. Run the final project

1. Open `Final_Code/final_code.ino`.
2. Add your Wi-Fi credentials.
3. Upload the sketch to the ESP32.
4. Open the ESP32 IP address from the Serial Monitor.
5. Select an oil type and run a prediction.

---

## Example Prediction Output

```json
{
  "ok": true,
  "oil_index": 1,
  "raw_rgb": {
    "R": 460,
    "G": 395,
    "B": 370
  },
  "temp_C": 91.35,
  "prediction": {
    "class": "Used_Twice",
    "index": 2,
    "confidence": 0.8032
  }
}
```

---

## Technology Stack

- **Hardware:** ESP32
- **Sensors:** MLX90614, TCS34725
- **Machine Learning:** TensorFlow, TensorFlow Lite
- **Edge Runtime:** TensorFlow Lite Micro / MicroTFLite
- **Interface:** Arduino Wi-Fi web server
- **Data:** CSV dataset with one-hot encoded oil types

---

## Contributing

Contributions are welcome. Ideas include improving the dataset, refining model accuracy, enhancing the web interface, or adding support for more oil types.

1. Fork the repository
2. Create a feature branch
3. Commit your changes
4. Open a pull request

---

## License

Add a license file to clearly define how this project may be used, modified, and distributed.
