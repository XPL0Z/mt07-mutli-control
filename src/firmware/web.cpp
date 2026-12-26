#include "web.h"

#include <Arduino.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copy src/firmware/secrets.example.h to src/firmware/secrets.h and choose a WiFi password"
#endif

static_assert(sizeof(WIFI_PASSWORD) - 1 >= 8 && sizeof(WIFI_PASSWORD) - 1 <= 63,
              "The WiFi password must have 8 to 63 characters");

namespace {

constexpr const char *FILES[] = {"/index.html", "/app.css",       "/app.js",
                                 "/icon.png",   "/manifest.json", "/saira.woff2"};

WebServer server(80);
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;  // protects the 3 values below
PlateStatus sharedStatus = {PlateState::Moving, true, false, true};
bool requestPending = false;
bool requestedVisible = true;

void sendStatus() {
  portENTER_CRITICAL(&lock);
  const PlateStatus status = sharedStatus;
  portEXIT_CRITICAL(&lock);

  char json[PLATE_JSON_SIZE];
  plateStatusToJson(status, json);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void receiveRequest() {
  const String value = server.arg("visible");
  if (value != "0" && value != "1") {
    server.send(400, "text/plain", "visible must be 0 or 1");
    return;
  }
  portENTER_CRITICAL(&lock);
  requestedVisible = value == "1";
  requestPending = true;
  portEXIT_CRITICAL(&lock);
  server.send(204);
}

void addRoutes() {
  server.on("/api/plate", HTTP_GET, sendStatus);
  server.on("/api/plate", HTTP_POST, receiveRequest);

  if (LittleFS.begin(false) && LittleFS.exists("/index.html")) {
    server.serveStatic("/", LittleFS, "/index.html", "no-cache");
    for (const char *file : FILES) server.serveStatic(file, LittleFS, file, "no-cache");
  } else {
    Serial.println("Web app missing: run pio run -e firmware -t uploadfs");
    server.on("/", HTTP_GET, [] {
      server.send(503, "text/plain", "Web app missing: run pio run -e firmware -t uploadfs");
    });
  }
}

void serverTask(void *) {
  for (;;) {
    server.handleClient();
    delay(2);
  }
}

}  // namespace

void webBegin() {
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(WIFI_NAME, WIFI_PASSWORD)) {
    Serial.println("WiFi failed to start: only the button works");
    return;
  }
  if (MDNS.begin(HOST_NAME)) MDNS.addService("http", "tcp", 80);

  addRoutes();
  server.begin();
  xTaskCreatePinnedToCore(serverTask, "web", 8192, nullptr, 1, nullptr, 0);
  Serial.printf("WiFi: %s, then open http://%s.local or http://%s\n", WIFI_NAME, HOST_NAME,
                WiFi.softAPIP().toString().c_str());
}

void webPublish(const PlateStatus &status) {
  portENTER_CRITICAL(&lock);
  sharedStatus = status;
  portEXIT_CRITICAL(&lock);
}

bool webTakeRequest(bool &visible) {
  portENTER_CRITICAL(&lock);
  const bool pending = requestPending;
  visible = requestedVisible;
  requestPending = false;
  portEXIT_CRITICAL(&lock);
  return pending;
}
