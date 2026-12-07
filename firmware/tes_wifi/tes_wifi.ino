/*
 * Diagnosis WiFi ESP32. Serial Monitor 115200 baud, line ending "Newline".
 *
 * Otomatis: memindai jaringan tiap 15 detik dan mencetak SSID, sinyal, kanal, keamanan.
 *   - Hotspot TIDAK muncul di daftar -> ESP32 tidak melihatnya (5 GHz, terlalu jauh, atau nama berbeda).
 *
 * Uji sambung: ketik   c NAMA_HOTSPOT|PASSWORD   lalu Enter (tanpa spasi di sekitar |).
 *   Password hanya dipakai di ESP32, tidak disimpan. Jangan kirim baris ini ke siapa pun.
 *   Hasil: "TERSAMBUNG" atau kode alasan gagal beserta artinya.
 */
#include <WiFi.h>

volatile int lastReason = -1;

const char* reasonText(int r) {
  switch (r) {
    case 2:   return "AUTH_EXPIRE (autentikasi kedaluwarsa, coba ulang)";
    case 15:  return "4WAY_HANDSHAKE_TIMEOUT -> hampir pasti PASSWORD SALAH";
    case 201: return "NO_AP_FOUND -> nama hotspot tidak ditemukan (salah ketik/huruf besar-kecil, atau 5 GHz)";
    case 202: return "AUTH_FAIL -> password salah atau keamanan tidak didukung";
    case 203: return "ASSOC_FAIL -> hotspot menolak (batas perangkat penuh?)";
    case 204: return "HANDSHAKE_TIMEOUT -> password salah atau WPA3-only";
    case 210: return "NO_AP_FOUND_W_COMPATIBLE_SECURITY -> keamanan tidak cocok, ubah ke WPA2-Personal";
    case 211: return "NO_AP_FOUND_IN_AUTHMODE_THRESHOLD -> keamanan terlalu lemah/terbuka atau WPA3-only";
    default:  return "lihat kode";
  }
}

const char* authText(wifi_auth_mode_t a) {
  switch (a) {
    case WIFI_AUTH_OPEN: return "terbuka";
    case WIFI_AUTH_WPA_PSK: return "WPA";
    case WIFI_AUTH_WPA2_PSK: return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
    case WIFI_AUTH_WPA3_PSK: return "WPA3 (bisa bermasalah)";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
    default: return "lain";
  }
}

void scan() {
  Serial.println(F("\n--- Pindai jaringan (ESP32 hanya melihat 2,4 GHz) ---"));
  int n = WiFi.scanNetworks();
  if (n <= 0) Serial.println(F("Tidak ada jaringan terlihat"));
  for (int i = 0; i < n; i++)
    Serial.printf("%2d. \"%s\"  sinyal=%d dBm  kanal=%d  keamanan=%s\n", i + 1, WiFi.SSID(i).c_str(),
                  WiFi.RSSI(i), WiFi.channel(i), authText(WiFi.encryptionType(i)));
  WiFi.scanDelete();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  WiFi.onEvent([](WiFiEvent_t e, WiFiEventInfo_t info) {
    lastReason = info.wifi_sta_disconnected.reason;
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  Serial.println(F("\n=== Tes WiFi === ketik: c NAMA_HOTSPOT|PASSWORD"));
  scan();
}

uint32_t tScan = 0;

void loop() {
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n'); s.trim();
    int bar = s.indexOf('|');
    if (s.startsWith("c ") && bar > 2) {
      String ssid = s.substring(2, bar), pass = s.substring(bar + 1);
      Serial.printf("\nMencoba sambung ke \"%s\" (panjang nama %d, panjang password %d)...\n",
                    ssid.c_str(), ssid.length(), pass.length());
      lastReason = -1;
      WiFi.begin(ssid.c_str(), pass.c_str());
      uint32_t t0 = millis();
      while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(200);
      if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("TERSAMBUNG. IP=%s sinyal=%d dBm\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());
      } else {
        Serial.printf("GAGAL. kode alasan=%d : %s\n", lastReason, reasonText(lastReason));
        WiFi.disconnect();
      }
      tScan = millis();
    }
  }
  if (WiFi.status() != WL_CONNECTED && millis() - tScan > 15000) { tScan = millis(); scan(); }
}
