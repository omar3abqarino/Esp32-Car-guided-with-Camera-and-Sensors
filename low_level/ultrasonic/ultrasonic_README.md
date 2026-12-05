# Ultrasonic Sensor Module (Dual HC-SR04)

Standalone ESP32 driver (`Ultrasonic.h` & `Ultrasonic.cpp`) for front and rear **HC-SR04** ultrasonic sensors. Each sensor is read independently, median-filtered (3 samples) to reject noise spikes, and protected against acoustic cross-talk.

---

## 1. ESP32 Pinout

| Sensor | HC-SR04 Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Front** | `VCC` | `5V` (`VIN`) | Standard HC-SR04 requires 5V power |
| **Front** | `GND` | `GND` | Common ground |
| **Front** | `TRIG` | `GPIO 18` | Output from ESP32 (3.3V logic is safe) |
| **Front** | `ECHO` | `GPIO 19` | **Requires voltage divider** (see below) |
| **Rear** | `VCC` | `5V` (`VIN`) | Standard HC-SR04 requires 5V power |
| **Rear** | `GND` | `GND` | Common ground |
| **Rear** | `TRIG` | `GPIO 25` | Output from ESP32 (3.3V logic is safe) |
| **Rear** | `ECHO` | `GPIO 26` | **Requires voltage divider** (see below) |

*(Pin numbers can be modified in `Ultrasonic.h` if needed during integration.)*

---

## 2. Voltage Divider Requirement (5V to 3.3V)

Standard HC-SR04 modules output a **5V** signal on the `ECHO` pin, while ESP32 GPIO pins operate at **3.3V** and are **not 5V-tolerant**. Connecting `ECHO` directly to the ESP32 will damage the pin over time.

Build a simple two-resistor voltage divider on **both** `ECHO` lines (`GPIO 19` and `GPIO 26`) to step 5V down to ~3.3V:

```text
HC-SR04 ECHO ────[ 1 kΩ ]────┬────> ESP32 GPIO (19 or 26)
                             │
                          [ 2 kΩ ]
                             │
                            GND
```

> **Note:** If using the 3.3V-compatible **HC-SR04P** variant, power `VCC` from `3.3V` and connect `ECHO` directly without resistors.

---

## 3. API Reference

Include `"Ultrasonic.h"` in your file to access the following constant and functions:

* **`NO_OBSTACLE` (`-1.0f`)**: Returned whenever no object is detected within the sensor's reliable range (`2.0 cm` to `400.0 cm`).
* **`void initUltrasonic()`**: Configures `TRIG` and `ECHO` GPIO modes. Call **once** inside `setup()`.
* **`float readFrontDistanceCm()`**: Triggers only the front sensor and returns the filtered distance in centimeters (`2.0`–`400.0`), or `NO_OBSTACLE` (`-1.0`).
* **`float readRearDistanceCm()`**: Triggers only the rear sensor and returns the filtered distance in centimeters (`2.0`–`400.0`), or `NO_OBSTACLE` (`-1.0`).

---

## 4. Integration Example

> **Important:** Always check `distance != NO_OBSTACLE` before comparing against a stopping threshold. Because `NO_OBSTACLE` is `-1.0`, checking `distance < 25.0` alone will falsely trigger when the path is completely clear.

```cpp
#include "Ultrasonic.h"

const float SAFE_DISTANCE_CM = 25.0;

void setup() {
  Serial.begin(115200);
  initUltrasonic();
}

void loop() {
  // Read front sensor independently (e.g., when driving forward)
  float frontCm = readFrontDistanceCm();
  if (frontCm != NO_OBSTACLE && frontCm <= SAFE_DISTANCE_CM) {
    // Trigger front obstacle stop / avoidance logic
  }

  // Read rear sensor independently (e.g., when reversing)
  float rearCm = readRearDistanceCm();
  if (rearCm != NO_OBSTACLE && rearCm <= SAFE_DISTANCE_CM) {
    // Trigger rear obstacle stop logic
  }
}
```