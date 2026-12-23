#include "init_funcs.h"



const char *ssid = "aa's Galaxy S10";
const char *password = "12345678";


bool initCamera() {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.frame_size = CAM_RES;
  config.pixel_format = PIXFORMAT_GRAYSCALE;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  // config.jpeg_quality = 12;
  config.fb_count = 2;
  config.grab_mode = CAMERA_GRAB_LATEST;
  // config.jpeg_buffer_size = 0;

  // if (psramFound()) {
  //   config.jpeg_quality = 10;
  //   config.fb_count = 2;
  //   config.grab_mode = CAMERA_GRAB_LATEST;
  // } else {
  //   config.frame_size = FRAMESIZE_SVGA;
  //   config.fb_location = CAMERA_FB_IN_DRAM;
  // }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    return false;
  }

#if defined(LED_GPIO_NUM)
  setupLedFlash();
#endif
  return true;
}

void initWiFi() {
  pinMode(33, OUTPUT);                 // red LED, active LOW
  digitalWrite(33, HIGH);              // off

  WiFi.persistent(false);              // don't save credentials to flash
  WiFi.mode(WIFI_STA);                 // station only, no access point
  WiFi.disconnect(true);
  delay(100);
  WiFi.setSleep(false);

  while (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(ssid, password);
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
      digitalWrite(33, !digitalRead(33));   // blink while trying
      delay(250);
    }
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.disconnect(true);                // reset and try again
      delay(500);
    }
  }
  digitalWrite(33, LOW);                    // solid ON = connected
}