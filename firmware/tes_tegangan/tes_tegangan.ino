/*
 * Tes tegangan pembagi ECHO tanpa multimeter dan TANPA membongkar rangkaian.
 * Estimasi dengan ADC ESP32 (terkalibrasi eFuse), galat sekitar +-5%.
 *
 * Pembagi: ECHO -> R1 1k -> titik tengah (GPIO 18) -> Ra 1k -> titik X -> Rb 1k -> GND
 * Titik tengah (~3,3 V) melebihi batas ukur ADC (~3,1 V), jadi yang diukur titik X:
 *   V_X      = V_ECHO / 3
 *   V_tengah = 2 x V_X       (tegangan yang diterima GPIO 18)
 *   V_ECHO   = 3 x V_X       (tegangan HIGH dari HC-SR04)
 *
 * Pemasangan: HC-SR04 dan semua resistor TETAP di tempat. Cukup tambah SATU jumper:
 *   kolom 12 (lubang kosong, misal a12 atau b12)  ->  GPIO 34
 * Letakkan benda keras 20 sampai 50 cm di depan sensor. Serial Monitor 115200 baud.
 * Saat pulsa ECHO HIGH, ADC dibaca berulang lalu dirata-rata.
 */
const int PIN_TRIG = 5;
const int PIN_ECHO = 18;
const int PIN_X    = 34;   // ADC1, input-only, impedansi tinggi -> aman

void setup() {
  Serial.begin(115200);
  delay(300);
  pinMode(PIN_TRIG, OUTPUT); digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_X, ADC_11db);
  Serial.println(F("\n=== Tes tegangan pembagi ECHO (estimasi ADC, tanpa bongkar) ==="));
}

void loop() {
  // picu pengukuran
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // tunggu ECHO naik
  uint32_t t0 = micros();
  while (!digitalRead(PIN_ECHO)) { if (micros() - t0 > 30000) { Serial.println(F("ECHO tidak naik (tidak ada pantulan?)")); delay(500); return; } }

  // baca ADC selama ECHO HIGH
  uint32_t tRise = micros(), sum = 0, n = 0, vmax = 0;
  while (digitalRead(PIN_ECHO) && micros() - tRise < 30000) {
    uint32_t mv = analogReadMilliVolts(PIN_X);
    sum += mv; n++; if (mv > vmax) vmax = mv;
  }
  uint32_t width = micros() - tRise;

  if (n < 3) { Serial.printf("Pulsa terlalu pendek (%lu us), jauhkan benda\n", (unsigned long)width); delay(500); return; }
  float vx = sum / (float)n / 1000.0f;
  Serial.printf("jarak~%.1f cm | sampel=%lu | V_X rata2=%.3f V (maks %.3f) | GPIO18 ~ %.2f V | ECHO ~ %.2f V\n",
                width * 0.0343f / 2.0f, (unsigned long)n, vx, vmax / 1000.0f, vx * 2.0f, vx * 3.0f);
  delay(1000);
}
