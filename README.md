# Benda Ini Apa? ESP32-CAM + Gemini AI

Tekan satu tombol, ESP32-CAM memotret benda di depannya, foto JPEG
dikirim lewat WiFi ke Gemini, dan jawabannya muncul di Serial
Monitor dalam Bahasa Indonesia, maksimal dua kalimat.

Video Short: https://youtube.com/shorts/QqdBF8TwSl8
Video tutorial lengkap: https://www.youtube.com/watch?v=o8pPZ16rCoY

## Cara kerja

1. Tombol di GPIO13 ditekan (aktif LOW, pull-up internal).
2. LED flash bawaan GPIO4 menyala sebentar sebagai tanda memotret.
3. Kamera OV2640 mengambil foto JPEG VGA 640x480 (QVGA 320x240
   bila papan tanpa PSRAM).
4. Foto diubah menjadi teks base64, lalu dikirim sebagai
   `inline_data` bersama pertanyaan ke model `gemini-2.5-flash`
   lewat endpoint `generateContent`.
5. Teks jawaban pertama diambil dari JSON dan dicetak ke Serial
   Monitor 115200 baud.

## Wiring

| Bagian | Sambungan |
| --- | --- |
| Adaptor 5V 2A (+) | pin 5V ESP32-CAM |
| Adaptor 5V 2A (-) | GND bersama |
| Tombol kaki 1 | GPIO13 |
| Tombol kaki 2 | GND bersama |
| LED flash | GPIO4, sudah bawaan papan |

Tidak perlu resistor luar: tombol memakai pull-up internal.
Catu harus kuat, minimal 5V 2A. Kamera dan WiFi menarik arus
besar sesaat; catu lemah membuat papan reset sendiri.

Skema lengkap ada di `schematic.png`.

## Konfigurasi

Di bagian atas sketch `BendaIniApa/BendaIniApa.ino`, isi:

- `WIFI_SSID` dan `WIFI_PASSWORD`: jaringan WiFi kamu.
- `GEMINI_API_KEY`: kunci API Gemini milikmu sendiri, dibuat di
  Google AI Studio. Jangan pernah membagikan kunci ini, dan
  jangan commit kunci asli ke repo publik.
- `PROMPT`: pertanyaan yang dikirim bersama foto. Bawaan meminta
  nama benda dan satu kegunaannya, maksimal dua kalimat.

Board di Arduino IDE: **AI Thinker ESP32-CAM**. Untuk upload,
GPIO0 harus ke GND saat reset (mode download), lalu lepas
setelah upload selesai. Papan ini tidak punya USB sendiri,
jadi perlu adaptor USB-TTL atau papan programmer ESP32-CAM-MB.

Catatan keamanan: contoh ini memakai `setInsecure()` supaya
sederhana untuk belajar. Untuk pemakaian serius, pakai
sertifikat CA akar supaya sambungan HTTPS terverifikasi.

## Verifikasi compile

Tercompile dengan arduino-cli 1.6.0, ESP32 core 4.0.0, board
`esp32:esp32:esp32cam`: sketch 1.197.731 byte (38% dari
3.145.728), RAM global 63.396 byte (19% dari 327.680).
Tidak perlu library tambahan; semua dari core ESP32.

Catatan jujur: desain dan kode terverifikasi compile, belum
dites fisik sebagai satu alat jadi. Jawaban Gemini bisa keliru,
jadi jangan pakai alat ini untuk keputusan keselamatan,
misalnya mengenali obat atau makanan.

## Lisensi

MIT, lihat `LICENSE`.
