#include <WiFi.h>
#include "secrets.h"

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n=== TEST WIFI ESP32 ===");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.disconnect(true, true);
  delay(1000);

  Serial.printf("SSID: %s\n", WIFI_SSID);
  Serial.println("Menghubungkan ke hotspot...");

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  int percobaan = 0;

  while (WiFi.status() != WL_CONNECTED && percobaan < 30) {
    delay(1000);
    Serial.print(".");
    Serial.printf(" Status: %d\n", WiFi.status());
    percobaan++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[BERHASIL] WiFi tersambung!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    Serial.print("Signal RSSI: ");
    Serial.println(WiFi.RSSI());
  } else {
    Serial.println("\n[GAGAL] WiFi tidak tersambung.");
    Serial.println("Periksa SSID, password, dan hotspot.");
  }
}

void loop() {
}