/*
 * Diagnosis: apakah GPIO ECHO rusak, atau HC-SR04/kabelnya yang bermasalah?
 * Serial Monitor 115200 baud, line ending "No line ending".
 *
 * Perintah:
 *   p  = MODE TES PIN: pin ECHO diberi pull-up internal dan statusnya dicetak.
 *        Lepas ujung male jumper GPIO ECHO dari breadboard. Biarkan menggantung -> harus HIGH.
 *        Sentuhkan ujungnya ke rail GND -> harus LOW. Bila tidak berubah, pin rusak.
 *   s  = MODE SENSOR (bawaan): picu HC-SR04 dan cetak lebar pulsa ECHO serta jaraknya.
 *   8  = pakai GPIO 18 sebagai ECHO (bawaan)
 *   9  = pakai GPIO 19 sebagai ECHO (pindahkan jumper ECHO dari GPIO 18 ke GPIO 19)
 */
/*   x  = TUKAR: TRIG di GPIO 18, ECHO di GPIO 5. Untuk mengecek apakah jumper GPIO 5 dan
 *        GPIO 18 (bersebelahan di ESP32) atau b3/b8 di breadboard tertukar. Aman dicoba.
 */
int  PIN_TRIG = 5;
int  pinEcho = 18;
bool modePin = false;

void setupPins() {
  pinMode(PIN_TRIG, OUTPUT); digitalWrite(PIN_TRIG, LOW);
  pinMode(pinEcho, modePin ? INPUT_PULLUP : INPUT);
  Serial.printf("\n>> TRIG = GPIO %d | ECHO = GPIO %d | mode = %s\n", PIN_TRIG, pinEcho, modePin ? "TES PIN (pull-up)" : "SENSOR");
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println(F("\n=== Tes ECHO: p=tes pin, s=sensor, 8=GPIO18, 9=GPIO19 ==="));
  setupPins();
}

void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'p') { modePin = true;  setupPins(); }
    if (c == 's') { modePin = false; setupPins(); }
    if (c == '8') { pinMode(pinEcho, INPUT); pinEcho = 18; setupPins(); }
    if (c == '9') { pinMode(pinEcho, INPUT); pinEcho = 19; setupPins(); }
    if (c == 'x') { pinMode(PIN_TRIG, INPUT); pinMode(pinEcho, INPUT);
                    int t = PIN_TRIG; PIN_TRIG = pinEcho; pinEcho = t; modePin = false; setupPins(); }
  }

  if (modePin) {
    Serial.printf("GPIO %d = %s\n", pinEcho, digitalRead(pinEcho) ? "HIGH" : "LOW");
  } else {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    unsigned long us = pulseIn(pinEcho, HIGH, 30000);
    if (us == 0) Serial.printf("GPIO %d: tidak ada pulsa ECHO (idle=%s)\n", pinEcho, digitalRead(pinEcho) ? "HIGH" : "LOW");
    else         Serial.printf("GPIO %d: pulsa=%lu us -> jarak=%.1f cm\n", pinEcho, us, us * 0.0343f / 2.0f);
  }
  delay(500);
}
