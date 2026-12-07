/*
 * Mencari pin mana yang membuat BH1750 berhenti menjawab di jarak_layar.
 * Serial Monitor 115200 baud. Rangkaian dibiarkan lengkap seperti biasa.
 *
 * Tiap putaran (sekitar 5 detik) BH1750 (0x23) dicek dalam beberapa keadaan:
 *   semua pin lain mengambang (seperti tes_i2c), lalu satu per satu pin diatur
 *   seperti di jarak_layar: GPIO5 TRIG OUTPUT LOW, GPIO25 LED OUTPUT LOW,
 *   GPIO26 buzzer OUTPUT LOW, GPIO27 tombol INPUT_PULLUP, HC-SR04 ditembakkan,
 *   lalu semuanya sekaligus, buzzer berbunyi, dan (mulai putaran ke-3) WiFi menyala.
 * Hasil "OK" = BH1750 menjawab. "GAGAL (kode n)" = tidak menjawab.
 */
#include <Wire.h>
#include <WiFi.h>
// Nama/password WiFi diambil langsung dari secrets.h milik jarak_layar (tidak disalin ke sini).
#include "D:/KULIAH/TUGAS-KELAS/IOT/project-akhir/firmware/jarak_layar/secrets.h"

const uint8_t ADDR = 0x23;
const int SDA_PIN = 21, SCL_PIN = 22;
const int TRIG = 5, ECHO = 18, LED = 25, BUZ = 26, BTN = 27;

void floatAll() {
  pinMode(TRIG, INPUT); pinMode(ECHO, INPUT); pinMode(LED, INPUT);
  pinMode(BUZ, INPUT); pinMode(BTN, INPUT);
}

uint8_t check() {
  Wire.end();
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  delay(5);
  Wire.beginTransmission(ADDR);
  Wire.write(0x01);                      // power on
  return Wire.endTransmission();
}

float readLux() {
  Wire.beginTransmission(ADDR); Wire.write(0x20); Wire.endTransmission();  // one-time high-res
  delay(180);
  if (Wire.requestFrom((int)ADDR, 2) != 2) return -1;
  uint16_t raw = (Wire.read() << 8) | Wire.read();
  return raw / 1.2f;
}

void report(const char* name) {
  delay(200);
  uint8_t e = check();
  if (e == 0) Serial.printf("  %-34s OK (lux %.0f)\n", name, readLux());
  else        Serial.printf("  %-34s GAGAL (kode %u)  <==\n", name, e);
}

void fireSonar(int n) {
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
  for (int i = 0; i < n; i++) {
    digitalWrite(TRIG, LOW); delayMicroseconds(2);
    digitalWrite(TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(TRIG, LOW);
    pulseIn(ECHO, HIGH, 30000);
    delay(60);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== Tes BH1750 vs pin lain ==="));
}

int putaran = 0;

void loop() {
  putaran++;
  if (putaran == 3) {
    Serial.println(F("\n>>> Menyalakan WiFi (seperti jarak_layar)..."));
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
  }
  Serial.printf("\n--- putaran %d | WiFi %s ---\n", putaran,
                putaran < 3 ? "mati" : (WiFi.status() == WL_CONNECTED ? "TERSAMBUNG" : "menyambung..."));
  floatAll();                                                     report("1. semua pin mengambang");
  floatAll(); pinMode(TRIG, OUTPUT); digitalWrite(TRIG, LOW);      report("2. GPIO5 TRIG OUTPUT LOW");
  floatAll(); pinMode(LED, OUTPUT);  digitalWrite(LED, LOW);       report("3. GPIO25 LED OUTPUT LOW");
  floatAll(); pinMode(LED, OUTPUT);  digitalWrite(LED, HIGH);      report("4. GPIO25 LED OUTPUT HIGH");
  floatAll(); pinMode(BUZ, OUTPUT);  digitalWrite(BUZ, LOW);       report("5. GPIO26 buzzer OUTPUT LOW");
  floatAll(); pinMode(BTN, INPUT_PULLUP);                          report("6. GPIO27 tombol INPUT_PULLUP");
  floatAll(); fireSonar(10);                                       report("7. HC-SR04 ditembakkan 10x");
  floatAll();
  pinMode(TRIG, OUTPUT); digitalWrite(TRIG, LOW);
  pinMode(LED, OUTPUT);  digitalWrite(LED, LOW);
  pinMode(BUZ, OUTPUT);  digitalWrite(BUZ, LOW);
  pinMode(BTN, INPUT_PULLUP);                                      report("8. semua seperti jarak_layar");
  tone(BUZ, 2000); delay(150); noTone(BUZ);                         report("9. setelah buzzer berbunyi");
  delay(2000);
}
