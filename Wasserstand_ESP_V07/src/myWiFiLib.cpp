#include <Arduino.h>
#include <WiFi.h>
#include <myWiFiLib.h>
#include <waterlevel_defines.h>

const char *ssid = STASSID;
const char *password = STAPSK;

void connectWifi() {
    WiFi.setHostname("esp" TXT_BOARDID);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false); // Retry timing belongs to WifiSchedule.
    WiFi.begin(ssid, password);
}

void restartWiFi() {
    // POST error recovery: request a new connection without waiting for it.
    WiFi.reconnect();
}
