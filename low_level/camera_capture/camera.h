#ifndef CAMERA_H
#define CAMERA_H

#include <Arduino.h>
#include "esp_camera.h"

// ============================================================================
// 1. WIFI & DEFAULT CAPTURE CONFIGURATION
// ============================================================================
#define WIFI_SSID     "YOUR_WIFI_NAME"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// Mode 1 Defaults (Wi-Fi Streaming to Laptop):
// VGA (640x480) @ quality 12 balances clarity and speed (~15-25 FPS, ~20 KB/frame)
#define JPEG_DEFAULT_FRAMESIZE   FRAMESIZE_VGA
#define JPEG_DEFAULT_QUALITY     12   // Range: 10 (highest quality) to 63 (lowest)

// Mode 2 Defaults (Fast On-Board ESP32 Vision / Raw Capture):
// QQVGA (160x120 = 19.2 KB) or FRAMESIZE_96X96 (96x96 = 9.2 KB) for 50+ FPS
#define GRAYSCALE_DEFAULT_FRAMESIZE FRAMESIZE_QQVGA

// ============================================================================
// 2. CAMERA OPERATING MODES
// ============================================================================
enum CameraMode {
  CAMERA_MODE_WIFI_JPEG,      // Hardware JPEG compression in PSRAM for Wi-Fi streaming
  CAMERA_MODE_FAST_GRAYSCALE  // Native 1-byte/pixel (0-255) in fast internal DRAM
};

// ============================================================================
// 3. PUBLIC MODULE FUNCTIONS
// ============================================================================

/**
 * Initializes the OV2640 camera in the chosen mode.
 * @param mode             CAMERA_MODE_WIFI_JPEG or CAMERA_MODE_FAST_GRAYSCALE
 * @param customFrameSize  Optional framesize_t override (pass -1 to use mode default)
 * @return true if camera hardware initialized successfully
 */
bool initCamera(CameraMode mode = CAMERA_MODE_WIFI_JPEG, int customFrameSize = -1);

/**
 * Safely de-initializes and re-initializes the camera into a different mode at runtime.
 */
bool switchCameraMode(CameraMode newMode, int customFrameSize = -1);

/**
 * Returns the currently active CameraMode.
 */
CameraMode getCameraMode();

/**
 * Connects to Wi-Fi and starts the asynchronous HTTP server on port 80:
 *   - http://<IP>/stream  -> Live MJPEG video stream (JPEG mode)
 *   - http://<IP>/capture -> Single JPEG snapshot (JPEG mode)
 *   - http://<IP>/raw     -> Single raw grayscale frame + X-Width/X-Height headers (Grayscale mode)
 */
bool startCameraServer();

/**
 * Grabs the latest frame buffer from the OV2640.
 * IMPORTANT: You MUST call releaseCameraFrame(fb) after reading fb->buf!
 */
camera_fb_t* captureCameraFrame();

/**
 * Returns the frame buffer back to the camera DMA driver.
 */
void releaseCameraFrame(camera_fb_t* fb);

/**
 * Helper for CAMERA_MODE_FAST_GRAYSCALE: reads a pixel's brightness (0=black, 255=white)
 * at coordinates (x, y) with automatic bounds checking.
 */
uint8_t getGrayscalePixel(const camera_fb_t* fb, uint16_t x, uint16_t y);

#endif