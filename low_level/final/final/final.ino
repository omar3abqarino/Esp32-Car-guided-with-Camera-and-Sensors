#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiUdp.h>
#include <esp_wifi.h>
#include "board_config.h"
#include "roi_detection.h"
#include "init_funcs.h"
#include "ultrasonic.h"
#include "pid_drive.h"
#include "drive.h"
#include "maze.h"
#include "speed_gov.h"



#define USE_FRONT 1   // 0 = right+left on one trigger, 1 = all three on one trigger

constexpr uint8_t US_TRIG = 14;
const uint8_t US_ECHO[] = {15, 3, 1};   // right, left (U0R), front (U0T)

UltrasonicGroup sonar(US_TRIG, US_ECHO, USE_FRONT ? 3 : 2);
WallPid pid;
Drive drive;
SpeedGovernor gov;
WiFiUDP udp;
IPAddress pcIP;
uint16_t pcPort = 0;
MazeSolver maze;
MazeState prevMazeState = M_FOLLOW;
bool runEnabled = false;      // car waits for run=1 from the GUI
bool subscribed = false;
// bool runEnabled = true;                 // GLOBAL: must live outside loop()
unsigned long lastTelemMs = 0;
unsigned long lastRxMs = 0;

bool cameraOk = false;
DriveCommand cmd = {0, 0, false};

void setup() {
  esp_log_level_set("*", ESP_LOG_NONE);
  cameraOk = initCamera();     // camera FIRST
  initWiFi();                  // must be connected before the lines below

  esp_err_t err2 = esp_wifi_set_max_tx_power(44);   // ~11 dBm, call only after WiFi is up
  if(err2!=ESP_OK) ESP.restart();

  
  WiFi.setSleep(false);            // otherwise incoming UDP can lag by 100+ ms
  udp.begin(4210);                 // bind AFTER WiFi is connected

  
  drive.init();                // motors use LEDC channels 2-5, no clash with camera

  gov.cfg.camClose = ROI_DIFF_THRESH;          // camera says wall -> crawl
  gov.cfg.camClear = ROI_DIFF_THRESH * 0.25f;  // barely different from floor -> full speed

  sonar.init();
}

void loop() {
  // 0) receive: subscribe + live tuning
  while (udp.parsePacket() > 0) {
    pcIP = udp.remoteIP();
    pcPort = udp.remotePort();
    subscribed = true;
    lastRxMs = millis();

    char buf[48] = {0};
    udp.read(buf, sizeof(buf) - 1);
    char key[16]; float v;
    if (sscanf(buf, "%15[^=]=%f", key, &v) == 2) {
      if      (!strcmp(key, "Kp"))     pid.cfg.Kp = v;
      else if (!strcmp(key, "Ki"))     pid.cfg.Ki = v;
      else if (!strcmp(key, "Kd"))     pid.cfg.Kd = v;
      else if (!strcmp(key, "base"))   gov.cfg.maxPwm = (int)v;
      else if (!strcmp(key, "maxc"))   pid.cfg.maxCorrection = v;
      else if (!strcmp(key, "side"))   pid.cfg.sideTargetCm = v;
      else if (!strcmp(key, "nowall")) pid.cfg.noWallCm = v;
      else if (!strcmp(key, "front"))  pid.cfg.frontStopCm = v;
      else if (!strcmp(key, "run"))    runEnabled = (v != 0);
      else if (!strcmp(key, "minpwm")) gov.cfg.minPwm = (int)v;
      }
  }

  // 1) vision
  MazeVisionResult vision = {};
  camera_fb_t* fb = esp_camera_fb_get();
  if (fb) {
    vision = analyze_maze(fb);
    esp_camera_fb_return(fb);
  }

  // 2) sonar + PID, only recomputed on fresh data
  // if (sonar.update()) {
  //   cmd = pid.update(sonar.getCM(US_RIGHT),
  //                   sonar.getCM(US_LEFT),
  //                   sonar.getCM(US_FRONT));
  // }

  // 3) act EVERY loop. Also stop if the GUI was connected and went silent for 3 s.
  bool fresh = sonar.update();
  if (fresh) {
    pid.cfg.baseSpeed = gov.update(sonar.getCM(US_FRONT), 100.0f, vision.front_diff, false);
    cmd = pid.update(sonar.getCM(US_RIGHT), sonar.getCM(US_LEFT), sonar.getCM(US_FRONT));
  }

  bool linkLost = subscribed && (millis() - lastRxMs > 3000);
  bool blocked = !runEnabled || linkLost;

  DriveCommand out = maze.update(sonar.getCM(US_RIGHT), sonar.getCM(US_LEFT),
                                sonar.getCM(US_FRONT),
                                vision.valid && vision.wall_ahead, cmd, fresh);

  if (maze.state() == M_FOLLOW && prevMazeState != M_FOLLOW) pid.reset();  // no derivative spike
  prevMazeState = maze.state();

  if (blocked) { drive.stop(); maze.reset(); pid.reset(); }
  else         { drive.set(out.left, out.right); }

  // 4) telemetry every 100 ms
  if (subscribed && millis() - lastTelemMs >= 100) {
    lastTelemMs = millis();
    udp.beginPacket(pcIP, pcPort);
    udp.printf("%lu,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%d,%d,%.2f\n",
               millis(),
               sonar.getCM(US_RIGHT), sonar.getCM(US_LEFT), sonar.getCM(US_FRONT),
               pid.lastError(), cmd.left, cmd.right,
               (int)maze.state() + 10 * (int)runEnabled,
               (int)vision.valid, (int)vision.wall_ahead, (float)vision.front_diff);
    udp.endPacket();
  }

  delay(20);
}