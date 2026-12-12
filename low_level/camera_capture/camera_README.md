# OV2640 Camera Module (AI-Thinker ESP32-CAM)

Dual-mode OV2640 camera driver (`camera.h` & `camera.cpp`) supporting:
1. **`CAMERA_MODE_WIFI_JPEG`**: Hardware-compressed JPEG streaming (`/stream` and `/capture`) over Wi-Fi to a laptop using PSRAM double-buffering (`CAMERA_GRAB_LATEST`).
2. **`CAMERA_MODE_FAST_GRAYSCALE`**: Native 1-byte-per-pixel grayscale capture (`PIXFORMAT_GRAYSCALE`) in internal DRAM for 50+ FPS on-board ESP32 vision (e.g., line following) with zero JPEG decoding overhead.

---

## 1. Mode Comparison & When to Use Each

| Feature | `CAMERA_MODE_WIFI_JPEG` | `CAMERA_MODE_FAST_GRAYSCALE` |
| :--- | :--- | :--- |
| **Best Use Case** | Laptop live video, OpenCV on PC, snapshots | On-board ESP32 line tracking / fast pixel scanning |
| **Pixel Format** | `PIXFORMAT_JPEG` (on-chip compression) | `PIXFORMAT_GRAYSCALE` (`0` = black, `255` = white) |
| **Default Resolution** | `FRAMESIZE_VGA` (`640×480`, ~20 KB/frame) | `FRAMESIZE_QQVGA` (`160×120`, 19.2 KB/frame) |
| **Memory Location** | External PSRAM (`fb_count = 2`) | Internal DRAM (`fb_count = 2`, ultra-low latency) |
| **Typical Frame Rate** | 15 – 25 FPS over Wi-Fi | 50+ FPS (~10–20 ms capture time) |

---

## 2. Flashing Instructions (AI-Thinker ESP32-CAM)

The ESP32-CAM has no built-in USB port and requires a **USB-to-TTL adapter** (FTDI or CP2102):

1. **Wiring for Upload:**
   * `5V` $\rightarrow$ `5V` *(use 5V rather than 3.3V to prevent brownout resets during Wi-Fi startup)*
   * `GND` $\rightarrow$ `GND`
   * `U0R` (RX) $\rightarrow$ Adapter `TX`
   * `U0T` (TX) $\rightarrow$ Adapter `RX`
   * **`GPIO 0` $\rightarrow$ `GND`** *(puts the ESP32-CAM into flash mode)*
2. **Arduino IDE Settings:**
   * **Board:** `AI Thinker ESP32-CAM`
   * **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)`
   * **PSRAM:** `Enabled`
3. **Run:** Click **Upload**, disconnect `GPIO 0` from `GND`, press the **RST** button, and open Serial Monitor at **115200 baud**.

---

## 3. C++ API Reference

Include `"camera.h"` in your file:

* **`bool initCamera(CameraMode mode = CAMERA_MODE_WIFI_JPEG, int customFrameSize = -1)`**: Initializes the OV2640 in the chosen mode. Optionally pass a custom resolution (such as `FRAMESIZE_QVGA` or `FRAMESIZE_96X96`).
* **`bool switchCameraMode(CameraMode newMode, int customFrameSize = -1)`**: Safely reconfigures the camera between JPEG and Grayscale modes at runtime.
* **`bool startCameraServer()`**: Connects to Wi-Fi (`WiFi.setSleep(false)`) and starts the background HTTP server on port `80`:
  * `http://<ESP32_IP>/stream` — Continuous MJPEG live video stream (JPEG mode)
  * `http://<ESP32_IP>/capture` — Single JPEG image (JPEG mode)
  * `http://<ESP32_IP>/raw` — Raw 1-byte/pixel grayscale frame with `X-Width` and `X-Height` headers (Grayscale mode)
* **`camera_fb_t* captureCameraFrame()`** & **`void releaseCameraFrame(camera_fb_t* fb)`**: Grabs and releases the latest frame buffer. Every `captureCameraFrame()` call **must** be paired with `releaseCameraFrame(fb)`.
* **`uint8_t getGrayscalePixel(const camera_fb_t* fb, uint16_t x, uint16_t y)`**: Returns the `0–255` brightness at `(x, y)` in Grayscale mode.

---

## 4. Laptop Python Receiver Examples

### Option A: Live Video Stream (`CAMERA_MODE_WIFI_JPEG`)
```python
import cv2

cap = cv2.VideoCapture("[http://192.168.1.45/stream](http://192.168.1.45/stream)")  # Replace with ESP32 IP
while True:
    ret, frame = cap.read()
    if not ret:
        break
    cv2.imshow("ESP32-CAM Stream", frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
```

### Option B: Fast Snapshots with Connection Reuse (`CAMERA_MODE_WIFI_JPEG`)
```python
import requests
import time

url = "[http://192.168.1.45/capture](http://192.168.1.45/capture)"  # Replace with ESP32 IP
session = requests.Session()

for i in range(10):
    r = session.get(url, timeout=3)
    if r.status_code == 200:
        with open(f"photo_{i}.jpg", "wb") as f:
            f.write(r.content)
    time.sleep(0.5)
```

### Option C: Raw Grayscale Frame (`CAMERA_MODE_FAST_GRAYSCALE`)
```python
import requests
import numpy as np
import cv2

r = requests.get("[http://192.168.1.45/raw](http://192.168.1.45/raw)", timeout=3)
w = int(r.headers["X-Width"])
h = int(r.headers["X-Height"])

gray_img = np.frombuffer(r.content, dtype=np.uint8).reshape((h, w))
cv2.imwrite("grayscale_frame.png", gray_img)
```