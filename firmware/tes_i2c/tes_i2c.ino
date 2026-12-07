/*
 * Diagnosis BH1750 (I2C). Tanpa library BH1750, hanya Wire, supaya hasilnya pasti.
 * Serial Monitor 115200 baud. Hasil dicetak ulang tiap 2 detik.
 *
 * Tiap putaran:
 *   1) Scan I2C dengan SDA = GPIO 21, SCL = GPIO 22 (sesuai rancangan).
 *   2) Bila tidak ada apa pun, scan lagi dengan SDA/SCL DITUKAR (22/21) untuk
 *      mendeteksi kabel SDA dan SCL yang tertukar. Aman dicoba.
 *   3) Bila BH1750 ditemukan (0x23 atau 0x5C), baca lux langsung.
 * Alamat 0x23 = pin ADDR ke GND/tidak disambung, 0x5C = ADDR ke VCC.
 */
#include <Wire.h>

int scanBus(int sda, int scl, uint8_t* found) {
  Wire.end();
  Wire.begin(sda, scl);
  Wire.setClock(100000);
  int n = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { if (n < 8) found[n] = a; n++; }
  }
  return n;
}

float readLux(uint8_t addr) {
  Wire.beginTransmission(addr); Wire.write(0x01); Wire.endTransmission();   // power on
  Wire.beginTransmission(addr); Wire.write(0x20); Wire.endTransmission();   // one-time high-res
  delay(180);
  if (Wire.requestFrom((int)addr, 2) != 2) return -1;
  uint16_t raw = (Wire.read() << 8) | Wire.read();
  return raw / 1.2f;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== Tes I2C / BH1750 ==="));
}

void loop() {
  uint8_t f[8];
  int n = scanBus(21, 22, f);
  if (n > 0) {
    Serial.printf("SDA=21 SCL=22: %d perangkat ->", n);
    for (int i = 0; i < n && i < 8; i++) Serial.printf(" 0x%02X", f[i]);
    Serial.println();
    bool bh = false;
    for (int i = 0; i < n && i < 8; i++)
      if (f[i] == 0x23 || f[i] == 0x5C) { bh = true; Serial.printf("  BH1750 di 0x%02X, lux = %.1f\n", f[i], readLux(f[i])); }
    if (!bh) Serial.println(F("  (alamat acak = sinyal gangguan dari kontak longgar, BUKAN BH1750)"));
  } else {
    int m = scanBus(22, 21, f);
    bool bhSwap = false;
    for (int i = 0; i < m && i < 8; i++) if (f[i] == 0x23 || f[i] == 0x5C) bhSwap = true;
    if (m > 0 && !bhSwap) {
      Serial.printf("Alamat acak terdeteksi (0x%02X) = sinyal gangguan dari kontak longgar, BUKAN BH1750\n", f[0]);
    } else if (bhSwap) {
      Serial.printf("SDA=21 SCL=22: kosong | DITUKAR (SDA=22 SCL=21): %d perangkat -> 0x%02X  => KABEL SDA/SCL TERTUKAR\n", m, f[0]);
    } else {
      Serial.println(F("Tidak ada perangkat I2C (normal maupun ditukar) => cek VCC 3V3, GND, dan sambungan kabel"));
      // Cek level jalur: modul GY-302 punya resistor pull-up ke VCC di SDA dan SCL.
      // Dengan pull-down internal ESP32: HIGH = kabel tersambung ke modul yang mendapat VCC.
      Wire.end();
      pinMode(21, INPUT_PULLDOWN); pinMode(22, INPUT_PULLDOWN);
      delay(5);
      int sda = digitalRead(21), scl = digitalRead(22);
      Serial.printf("  Cek jalur (pull-down): SDA(GPIO21)=%s  SCL(GPIO22)=%s  => ", sda ? "HIGH" : "LOW", scl ? "HIGH" : "LOW");
      if (sda && scl)       Serial.println(F("VCC dan kedua kabel data tersambung; curigai GND modul (atau modul rusak)"));
      else if (!sda && !scl) Serial.println(F("modul tidak mendapat VCC, atau kedua kabel data lepas"));
      else                   Serial.printf("kabel %s lepas / tidak sampai ke modul\n", sda ? "SCL (GPIO22)" : "SDA (GPIO21)");
    }
  }
  delay(2000);
}
