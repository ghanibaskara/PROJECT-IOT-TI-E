/*
 * Uji tegangan rangkaian akhir (HC-SR04 di 3,3 V, ECHO langsung ke GPIO 18) tanpa multimeter.
 * Estimasi dengan ADC ESP32 (analogReadMilliVolts, terkalibrasi eFuse), galat sekitar +-5%.
 *
 * Alat ukur: pembagi setengah dari DUA resistor 1 kOhm (sisa pembagi lama):
 *   TITIK UKUR --[1k]-- simpul M --[1k]-- GND,   simpul M --> GPIO 34
 *   V_titik = 2 x V_M   (V_M sekitar 1,65 V, di daerah ADC yang paling akurat)
 *
 * Uji A: ujung atas pembagi ke rail 3V3  -> tegangan suplai (rata-rata dan titik terendah),
 *        termasuk saat sonar menembak dan setelah WiFi menyala (mulai putaran ke-4).
 * Uji B: ujung atas pembagi ke pin ECHO HC-SR04 -> level HIGH yang diterima GPIO 18.
 *
 * Letakkan benda keras 20 sampai 50 cm di depan HC-SR04. Serial Monitor 115200 baud.
 */
#include <WiFi.h>
// Nama/password WiFi diambil langsung dari secrets.h milik jarak_layar (tidak disalin ke sini).
#include "D:/KULIAH/TUGAS-KELAS/IOT/project-akhir/firmware/jarak_layar/secrets.h"

const int PIN_TRIG = 5;
const int PIN_ECHO = 18;
const int PIN_M    = 34;   // ADC1, input-only, impedansi tinggi (tidak terganggu WiFi)

int putaran = 0;

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_TRIG, OUTPUT); digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_M, ADC_11db);
  Serial.println(F("\n=== Uji tegangan rangkaian 3,3 V (estimasi ADC, pembagi 1k:1k) ==="));
  Serial.println(F("Uji A: pembagi ke 3V3 | Uji B: pembagi ke ECHO"));
}

void loop() {
  putaran++;
  if (putaran == 4) {
    Serial.println(F("\n>>> Menyalakan WiFi (beban arus seperti jarak_layar)..."));
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
  }

  // 1) Saat diam: 400 sampel (sekitar 0,2 dtk), rata-rata dan minimum
  uint32_t sum = 0; uint16_t mn = 65535, mx = 0;
  for (int i = 0; i < 400; i++) {
    uint16_t v = analogReadMilliVolts(PIN_M);
    sum += v; if (v < mn) mn = v; if (v > mx) mx = v;
  }
  float diamAvg = 2.0f * sum / 400 / 1000.0f;
  float diamMin = 2.0f * mn / 1000.0f;
  float diamMax = 2.0f * mx / 1000.0f;

  // 2) Saat sonar menembak: baca selama pulsa ECHO HIGH
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  uint32_t t0 = micros();
  bool naik = true;
  while (!digitalRead(PIN_ECHO)) { if (micros() - t0 > 30000) { naik = false; break; } }
  uint32_t hs = 0; uint16_t hn = 0, hmin = 65535;
  uint32_t tStart = micros();
  if (naik) {
    while (digitalRead(PIN_ECHO) && micros() - tStart < 30000) {
      uint16_t v = analogReadMilliVolts(PIN_M);
      hs += v; hn++; if (v < hmin) hmin = v;
    }
  }
  uint32_t lebar = micros() - tStart;

  Serial.printf("\n--- putaran %d | WiFi %s ---\n", putaran,
                putaran < 4 ? "mati" : (WiFi.status() == WL_CONNECTED ? "TERSAMBUNG" : "menyambung..."));
  Serial.printf("  saat diam      : rata %.2f V | min %.2f V | maks %.2f V\n", diamAvg, diamMin, diamMax);
  if (!naik)        Serial.println(F("  saat ECHO HIGH : ECHO tidak naik (tidak ada pantulan?)"));
  else if (hn == 0) Serial.println(F("  saat ECHO HIGH : pulsa terlalu pendek untuk dibaca"));
  else              Serial.printf("  saat ECHO HIGH : rata %.2f V | min %.2f V | %u sampel | jarak %.1f cm\n",
                                  2.0f * hs / hn / 1000.0f, 2.0f * hmin / 1000.0f, hn, lebar * 0.0343f / 2.0f);
  delay(1500);
}
