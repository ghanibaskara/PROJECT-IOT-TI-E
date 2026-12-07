# Sistem Edge IoT Pengingat Jarak Pengguna ke Layar

Projek akhir Internet of Things (CIT60029) kelas TI-E, Kelompok 7, Fakultas Ilmu Komputer Universitas Brawijaya.

Perangkat dipasang di atas monitor, mengukur jarak pengguna (HC-SR04) dan kecerahan ruangan (BH1750), lalu memberi peringatan bertahap lewat LED dan buzzer. Keputusan alarm diambil di ESP32 (edge) sehingga tetap berjalan tanpa internet. Ringkasan setiap 5 detik dan event dikirim lewat MQTT TLS (port 8883) ke ThingsBoard Cloud untuk disimpan, dibuatkan alarm, dan ditampilkan di dashboard.

## Struktur

| Folder | Isi |
|---|---|
| `firmware/jarak_layar/` | Firmware utama (v1.1.3) |
| `firmware/jarak_layar/thingsboard/` | Export Rule Chain dan dashboard ThingsBoard |
| `firmware/tes_*`, `firmware/Test_WiFi/` | Sketsa uji per komponen dan koneksi |

## Perangkat keras

| Komponen | Pin ESP32 |
|---|---|
| HC-SR04 VCC / TRIG / ECHO | 3V3 / GPIO 5 / GPIO 18 (langsung, tanpa pembagi tegangan) |
| BH1750 VCC / SDA / SCL | 3V3 / GPIO 21 / GPIO 22 (alamat 0x23) |
| LED kuning (resistor 470 Ω) | GPIO 25 |
| Buzzer pasif | GPIO 26 |
| Tombol (INPUT_PULLUP) | GPIO 27 |

## Cara menjalankan

1. Arduino IDE 2.x, board package esp32 (Espressif) 3.3.x, library PubSubClient.
2. Salin `firmware/jarak_layar/secrets.h.example` menjadi `secrets.h`, lalu isi SSID, kata sandi WiFi (minimal WPA2), access token device ThingsBoard, dan root CA.
3. Atur mode di `config.h` bila perlu (`DEMO_MODE`, `TEST_RAW_MODE`, `TEST_WRONG_CA`, `TEST_WRONG_TOKEN`).
4. Unggah `jarak_layar.ino` ke ESP32 dan buka Serial Monitor 115200.
5. Import berkas di `firmware/jarak_layar/thingsboard/` ke ThingsBoard (Rule Chains dan Dashboards).

Penggunaan tombol: tekan singkat untuk snooze, tahan 3 detik pada posisi duduk normal untuk kalibrasi ambang jarak.

`secrets.h` tidak disertakan di repositori.

Sistem ini hanya pengingat kebiasaan jarak dan tidak mengklaim manfaat kesehatan.
