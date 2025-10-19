/* Copyright (C) 2025 Benjamín Ausensi */
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>

#define WEBBITS_AP    "WebBits ESP8266"
#define WEBBITS_PSK   "webbits2025"

static FSInfo           fs_info = {0};
static ESP8266WebServer webbits(80);

void serve_404(void) {
  webbits.send(404, "text/plain", "404 Contenido no encontrado");
}
void serve(void) {
  File webui = LittleFS.open("/webui.html", "r");
  if(!webui) {
    Serial.printf("Failed to load webui.html from internal storage\n");
    serve_404();
    return;
  }

  webbits.sendHeader("Content-Type", "text/html; charset=utf-8");
  webbits.streamFile(webui, "text/html");
  webui.close();
}
void logic(void) {
  File logicjs = LittleFS.open("/logic.js", "r");
  if(!logicjs) {
    Serial.printf("Failed to load logic.js from internal storage\n");
    serve_404();
    return;
  }

  webbits.sendHeader("Content-Type", "application/javascript; charset=utf-8");
  webbits.streamFile(logicjs, "application/javascript");
  logicjs.close();
}
void indep(void) {
  if(!webbits.hasArg("mask") || !webbits.hasArg("ch")) {
    webbits.send(400, "", "");
    return;
  }

  uint8_t mask = webbits.arg("mask").toInt();
  uint8_t ch   = webbits.arg("ch").toInt();

  for(uint8_t i = 4 * ch; i < 4 + 4 * ch; i++) {
    if(mask & (1 << i)) {
      digitalWrite(i, 1);
    }
    else {
      digitalWrite(i, 0);
    }
    yield();
  }
  Serial.printf("Indep: channel %u: 0x%02X\n", ch, mask);
  webbits.send(204, "", "");
}
void combine(void) {
  if(!webbits.hasArg("mask")) {
    webbits.send(400, "", "");
    return;
  }

  uint8_t mask = webbits.arg("mask").toInt();

  for(uint8_t i = 0; i < 7; i++) {
    if(mask & (1 << i)) {
      digitalWrite(i, 1);
    }
    else {
      digitalWrite(i, 0);
    }
    yield();
  }
  Serial.printf("Combined: 0x%02X\n", mask);

  webbits.send(204, "", "");

}

static bool initialized = false;
void setup() {
  Serial.begin(115200);
  Serial.printf(
    "\x1B[2J\nWebBits Firmware for ESP8266\n2025 Benjamin Ausensi\n");

  bool try_result = false;
  try_result = LittleFS.begin();
  if(!try_result) {
    Serial.printf("Failed to init filesystem\n");
    return;
  }
  LittleFS.info(fs_info);
  size_t full_percent = (100 * fs_info.usedBytes) / fs_info.totalBytes;
  Serial.printf("LittleFS:\n%llu bytes, %llu available\nFree: %u%%\n",
    fs_info.totalBytes,
    fs_info.usedBytes,
    full_percent
  );

  try_result = WiFi.softAP(WEBBITS_AP, WEBBITS_PSK, 1, 0, 1, 100);
  if(!try_result) {
    Serial.printf("Failed to init Soft AP\n");
    return;
  }
  Serial.printf(
    "Soft AP enabled\nSSID: " WEBBITS_AP "\nPass: " WEBBITS_PSK "\nIP: ");
  Serial.println(WiFi.softAPIP());

  webbits.on("/",         serve);
  webbits.on("/logic.js", logic);
  webbits.on("/indep",    indep);
  webbits.onNotFound(serve_404);

  pinMode(D0, OUTPUT);
  pinMode(D1, OUTPUT);
  pinMode(D2, OUTPUT);
  pinMode(D3, OUTPUT);
  pinMode(D4, OUTPUT);
  pinMode(D5, OUTPUT);
  pinMode(D6, OUTPUT);
  pinMode(D7, OUTPUT);

  initialized = true;
}

static bool             webbits_enabled = false;
static uint8_t          clients_prev    = 0;
static uint8_t          clients         = 0;
void loop() {
  if(!initialized) {
    return;
  }

  clients_prev = clients;
  clients      = WiFi.softAPgetStationNum();
  if(clients != clients_prev) {
    Serial.printf("Clients: %d\n", clients);
  }

  if(clients == 0 && webbits_enabled) {
    webbits.stop();
    webbits_enabled = false;
    Serial.printf("Web server stopped due to lack of WiFi clients\n");
    return;
  }
  if(clients > 0 && !webbits_enabled) {
    webbits.begin();
    webbits_enabled = true;
    Serial.printf("Web server started\n");
    return;
  }

  webbits.handleClient();
}
