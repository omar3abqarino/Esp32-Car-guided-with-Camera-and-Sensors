#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include "board_config.h"
#include "roi_detection.h"
#include "init_funcs.h"
#include "ultrasonic.h"
#include "pid_drive.h"
#include "drive.h"

#define USE_FRONT 0   // 0 = right+left on one trigger, 1 = all three on one trigger

constexpr uint8_t US_TRIG = 14;
const uint8_t US_ECHO[] = {15, 13, 3};   // right, left, front (3 = RX pin, only used if USE_FRONT 1)

UltrasonicGroup sonar(US_TRIG, US_ECHO, USE_FRONT ? 3 : 2);
WallPid pid;
Drive drive;

bool cameraOk = false;
DriveCommand cmd = {0, 0, false};
unsigned long lastPrintMs = 0;

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();

  cameraOk = initCamera();     // camera FIRST
  initWiFi();
  if (cameraOk) startCameraServer();

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  sonar.init();
  drive.init();                // motors use LEDC channels 2-5, no clash with camera
}

void loop() {
  // 1) vision
  MazeVisionResult vision = {};
  camera_fb_t* fb = esp_camera_fb_get();
  if (fb) {
    vision = analyze_maze(fb);
    esp_camera_fb_return(fb);
  } else {
    Serial.println("Camera capture failed");
  }

  // 2) sonar + PID, only recomputed on fresh data
  if (sonar.update()) {
    cmd = pid.update(sonar.getCM(US_RIGHT),
                     sonar.getCM(US_LEFT),
                     sonar.getCM(US_FRONT));
  }

  // 3) act EVERY loop, so a vision stop is never skipped
  bool blocked = cmd.stop || (vision.valid && vision.wall_ahead);
  if (blocked) {
    drive.stop();
    pid.reset();               // avoid derivative spike when resuming
    // put your turn logic here
  } else {
    drive.set(cmd.left, cmd.right);
  }

  // 4) debug, rate limited
  if (millis() - lastPrintMs > 300) {
    lastPrintMs = millis();
    Serial.printf("R:%.1f L:%.1f err:%.1f cmd:%d/%d blocked:%d\n",
                  sonar.getCM(US_RIGHT), sonar.getCM(US_LEFT),
                  pid.lastError(), cmd.left, cmd.right, blocked);
  }
}