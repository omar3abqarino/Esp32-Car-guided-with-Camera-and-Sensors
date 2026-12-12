#include "camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ============================================================================
// AI-THINKER ESP32-CAM OV2640 PIN DEFINITIONS
// ============================================================================
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// MJPEG HTTP stream boundary markers
#define PART_BOUNDARY "123456789000000000000987654321"
static const char* STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* STREAM_BOUNDARY     = "\r\n--" PART_BOUNDARY "\r\n";
static const char* STREAM_PART         = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

// Internal module state
static httpd_handle_t cameraHttpd = NULL;
static CameraMode activeMode      = CAMERA_MODE_WIFI_JPEG;
static bool isCameraInitialized   = false;

// ============================================================================
// HTTP HANDLER 1: SINGLE JPEG SNAPSHOT (/capture)
// ============================================================================
static esp_err_t captureHandler(httpd_req_t *req) {
  if (activeMode != CAMERA_MODE_WIFI_JPEG) {
    httpd_resp_set_status(req, "400 Bad Request");
    httpd_resp_send(req, "Camera is in Grayscale mode. Use /raw or switch to JPEG mode.", HTTPD_RESP_USE_STRLEN);
    return ESP_FAIL;
  }

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("[Camera] Snapshot capture failed");
    httpd_resp_send_500(req);
    return ESP_FAIL;
  }

  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Content-Disposition", "inline; filename=capture.jpg");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  esp_err_t res = httpd_resp_send(req, (const char *)fb->buf, fb->len);
  esp_camera_fb_return(fb);
  return res;
}

// ============================================================================
// HTTP HANDLER 2: LIVE MJPEG VIDEO STREAM (/stream)
// ============================================================================
static esp_err_t streamHandler(httpd_req_t *req) {
  if (activeMode != CAMERA_MODE_WIFI_JPEG) {
    httpd_resp_set_status(req, "400 Bad Request");
    httpd_resp_send(req, "Camera is in Grayscale mode. Switch to JPEG mode for /stream.", HTTPD_RESP_USE_STRLEN);
    return ESP_FAIL;
  }

  camera_fb_t *fb = NULL;
  esp_err_t res = httpd_resp_set_type(req, STREAM_CONTENT_TYPE);
  if (res != ESP_OK) return res;

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  char partHeaderBuf[64];

  while (activeMode == CAMERA_MODE_WIFI_JPEG) {
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("[Camera] Stream frame grab failed");
      res = ESP_FAIL;
      break;
    }

    // 1. Send MJPEG multipart boundary
    res = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));

    // 2. Send JPEG content-type and byte length
    if (res == ESP_OK) {
      size_t headerLen = snprintf(partHeaderBuf, sizeof(partHeaderBuf), STREAM_PART, fb->len);
      res = httpd_resp_send_chunk(req, partHeaderBuf, headerLen);
    }

    // 3. Send hardware-compressed JPEG bytes
    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
    }

    // 4. Release buffer immediately so DMA can capture the next frame
    esp_camera_fb_return(fb);
    fb = NULL;

    // Exit loop if client disconnected
    if (res != ESP_OK) {
      break;
    }
  }

  return res;
}

// ============================================================================
// HTTP HANDLER 3: RAW GRAYSCALE FRAME (/raw)
// ============================================================================
static esp_err_t rawGrayscaleHandler(httpd_req_t *req) {
  if (activeMode != CAMERA_MODE_FAST_GRAYSCALE) {
    httpd_resp_set_status(req, "400 Bad Request");
    httpd_resp_send(req, "Camera is in JPEG mode. Use /capture or switch to Grayscale mode.", HTTPD_RESP_USE_STRLEN);
    return ESP_FAIL;
  }

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("[Camera] Raw grayscale capture failed");
    httpd_resp_send_500(req);
    return ESP_FAIL;
  }

  // Separate buffers are required because httpd_resp_set_hdr stores pointers until send()
  char widthStr[12];
  char heightStr[12];
  snprintf(widthStr, sizeof(widthStr), "%u", fb->width);
  snprintf(heightStr, sizeof(heightStr), "%u", fb->height);

  httpd_resp_set_type(req, "application/octet-stream");
  httpd_resp_set_hdr(req, "X-Width", widthStr);
  httpd_resp_set_hdr(req, "X-Height", heightStr);
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  esp_err_t res = httpd_resp_send(req, (const char *)fb->buf, fb->len);
  esp_camera_fb_return(fb);
  return res;
}

// ============================================================================
// PUBLIC MODULE FUNCTIONS
// ============================================================================
bool initCamera(CameraMode mode, int customFrameSize) {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000; // 20 MHz clock

  if (mode == CAMERA_MODE_FAST_GRAYSCALE) {
    // ------------------------------------------------------------------------
    // MODE 2: NATIVE 1-BYTE GRAYSCALE (Zero decoding overhead, 50+ FPS)
    // ------------------------------------------------------------------------
    config.pixel_format = PIXFORMAT_GRAYSCALE;
    config.frame_size   = (customFrameSize >= 0) ? (framesize_t)customFrameSize : GRAYSCALE_DEFAULT_FRAMESIZE;
    config.jpeg_quality = 12; // Unused in grayscale mode, kept valid for struct safety
    config.fb_count     = 2;
    config.fb_location  = CAMERA_FB_IN_DRAM;  // Internal SRAM is faster than PSRAM for small frames
    config.grab_mode    = CAMERA_GRAB_LATEST; // Always read the newest frame
  } else {
    // ------------------------------------------------------------------------
    // MODE 1: HARDWARE-COMPRESSED JPEG (Low-bandwidth Wi-Fi streaming)
    // ------------------------------------------------------------------------
    config.pixel_format = PIXFORMAT_JPEG;
    if (psramFound()) {
      config.frame_size   = (customFrameSize >= 0) ? (framesize_t)customFrameSize : JPEG_DEFAULT_FRAMESIZE;
      config.jpeg_quality = JPEG_DEFAULT_QUALITY;
      config.fb_count     = 2;                  // Double-buffer in PSRAM
      config.fb_location  = CAMERA_FB_IN_PSRAM;
      config.grab_mode    = CAMERA_GRAB_LATEST; // Discard stale frames to prevent lag
    } else {
      // Fallback if PSRAM is disabled or unavailable
      config.frame_size   = (customFrameSize >= 0) ? (framesize_t)customFrameSize : FRAMESIZE_QVGA;
      config.jpeg_quality = 15;
      config.fb_count     = 1;
      config.fb_location  = CAMERA_FB_IN_DRAM;
      config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
    }
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("[Camera] Init failed with error 0x%x\n", err);
    isCameraInitialized = false;
    return false;
  }

  // Basic auto-exposure & white-balance tuning
  sensor_t *s = esp_camera_sensor_get();
  if (s != NULL) {
    s->set_brightness(s, 0);
    s->set_contrast(s, 0);
    s->set_saturation(s, 0);
    s->set_whitebal(s, 1);
    s->set_awb_gain(s, 1);
  }

  activeMode = mode;
  isCameraInitialized = true;
  return true;
}

bool switchCameraMode(CameraMode newMode, int customFrameSize) {
  if (isCameraInitialized) {
    esp_camera_deinit();
    isCameraInitialized = false;
    delay(50); // Allow DMA/SCCB peripheral reset to settle
  }
  return initCamera(newMode, customFrameSize);
}

CameraMode getCameraMode() {
  return activeMode;
}

bool startCameraServer() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    WiFi.setSleep(false); // Disable Wi-Fi power-save to eliminate stream stutter

    Serial.print("[Camera] Connecting to Wi-Fi");
    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
      delay(300);
      Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("[Camera] Wi-Fi connection failed!");
      return false;
    }
  }

  if (cameraHttpd != NULL) {
    return true; // Server already running
  }

  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;

  httpd_uri_t captureUri = { .uri = "/capture", .method = HTTP_GET, .handler = captureHandler,      .user_ctx = NULL };
  httpd_uri_t streamUri  = { .uri = "/stream",  .method = HTTP_GET, .handler = streamHandler,       .user_ctx = NULL };
  httpd_uri_t rawUri     = { .uri = "/raw",     .method = HTTP_GET, .handler = rawGrayscaleHandler, .user_ctx = NULL };

  if (httpd_start(&cameraHttpd, &config) == ESP_OK) {
    httpd_register_uri_handler(cameraHttpd, &captureUri);
    httpd_register_uri_handler(cameraHttpd, &streamUri);
    httpd_register_uri_handler(cameraHttpd, &rawUri);

    Serial.print("[Camera] Live JPEG Stream : http://");
    Serial.print(WiFi.localIP());
    Serial.println("/stream");

    Serial.print("[Camera] JPEG Snapshot    : http://");
    Serial.print(WiFi.localIP());
    Serial.println("/capture");

    Serial.print("[Camera] Raw Grayscale    : http://");
    Serial.print(WiFi.localIP());
    Serial.println("/raw");
    return true;
  }

  Serial.println("[Camera] Failed to start HTTP server");
  return false;
}

camera_fb_t* captureCameraFrame() {
  return esp_camera_fb_get();
}

void releaseCameraFrame(camera_fb_t* fb) {
  if (fb != NULL) {
    esp_camera_fb_return(fb);
  }
}

uint8_t getGrayscalePixel(const camera_fb_t* fb, uint16_t x, uint16_t y) {
  if (fb == NULL || fb->format != PIXFORMAT_GRAYSCALE) {
    return 0;
  }
  if (x >= fb->width || y >= fb->height) {
    return 0;
  }
  return fb->buf[y * fb->width + x];
}