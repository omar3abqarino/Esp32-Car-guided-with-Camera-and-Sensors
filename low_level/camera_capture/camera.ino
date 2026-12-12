/*
 * Project: ESP32-CAM OV2640 Dual-Mode Test Sketch
 * Purpose: Tests both Wi-Fi JPEG streaming (/stream & /capture) and
 *          high-speed 1-byte/pixel Grayscale capture.
 *
 * Serial Monitor Commands (115200 baud):
 *   'j' -> Switch to Wi-Fi JPEG mode (VGA 640x480)
 *   'g' -> Switch to Fast Grayscale mode (QQVGA 160x120) and benchmark capture speed
 */

#include "camera.h"

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== OV2640 Dual-Mode Camera Module ===");

  // Start in Wi-Fi JPEG mode by default
  if (!initCamera(CAMERA_MODE_WIFI_JPEG)) {
    Serial.println("Camera init failed! Check AI-Thinker board selection and wiring.");
    while (true) { delay(1000); }
  }

  if (!startCameraServer()) {
    Serial.println("Wi-Fi / HTTP server failed! Check SSID and password in camera.h.");
    while (true) { delay(1000); }
  }

  Serial.println("Commands: send 'g' for Fast Grayscale mode, 'j' for Wi-Fi JPEG mode.");
}

void loop() {
  // 1. Check Serial Monitor for runtime mode-switch commands
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    if (cmd == 'g' || cmd == 'G') {
      Serial.println("\nSwitching to CAMERA_MODE_FAST_GRAYSCALE (QQVGA 160x120)...");
      if (switchCameraMode(CAMERA_MODE_FAST_GRAYSCALE)) {
        Serial.println("Grayscale mode active! Measuring capture speed...");
      } else {
        Serial.println("Failed to switch to Grayscale mode.");
      }
    } else if (cmd == 'j' || cmd == 'J') {
      Serial.println("\nSwitching to CAMERA_MODE_WIFI_JPEG (VGA 640x480)...");
      if (switchCameraMode(CAMERA_MODE_WIFI_JPEG)) {
        Serial.println("Wi-Fi JPEG mode active! Open /stream or /capture in your browser.");
      } else {
        Serial.println("Failed to switch to JPEG mode.");
      }
    }
  }

  // 2. When in Grayscale mode, continuously benchmark capture speed & read center pixel
  if (getCameraMode() == CAMERA_MODE_FAST_GRAYSCALE) {
    unsigned long startUs = micros();
    camera_fb_t* fb = captureCameraFrame();
    unsigned long elapsedUs = micros() - startUs;

    if (fb != NULL) {
      // Read brightness (0 = pure black, 255 = pure white) at the exact center pixel
      uint16_t centerX = fb->width / 2;
      uint16_t centerY = fb->height / 2;
      uint8_t centerBrightness = getGrayscalePixel(fb, centerX, centerY);

      Serial.printf("Grayscale %ux%u (%u bytes) | Capture: %.2f ms | Center Pixel: %u\n",
                    fb->width, fb->height, fb->len, elapsedUs / 1000.0, centerBrightness);

      // Always release the frame buffer immediately!
      releaseCameraFrame(fb);
    }
    delay(200); // Throttle Serial prints so output stays readable
  } else {
    // In Wi-Fi JPEG mode, esp_http_server streams frames in a background FreeRTOS task
    delay(100);
  }
}