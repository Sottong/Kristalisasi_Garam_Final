# BUKU PANDUAN PENGOPERASIAN
## Sistem Monitoring & Kontrol IoT Alat Pengkristal Garam (Garam Tunnel)
**Penulis:** Syaiful Lutfi (NIM: 191220000202)  
**Versi:** 1.0.0 (30 Januari 2026)  
**Tujuan Perangkat:** Memonitor kondisi fisik (suhu, kelembapan, cahaya, cuaca) di dalam dan luar tunnel kristalisasi garam secara real-time serta mengendalikan sirkulasi udara (fan) dan pemanas (heater) untuk mengoptimalkan proses kristalisasi garam menggunakan integrasi IoT (Ubidots & Telegram Bot).

---

## DAFTAR ISI
1. [SPESIFIKASI & WIRING PERANGKAT](#1-spesifikasi--wiring-perangkat)
2. [PERSIAPAN KONEKSI DAN AKUN (WIFI, UBIDOTS, TELEGRAM)](#2-persiapan-koneksi-dan-akun-wifi-ubidots-telegram)
3. [FITUR DAN LOGIKA SISTEM](#3-fitur-dan-logika-sistem)
4. [TAMPILAN DISPLAY LCD 16X2](#4-tampilan-display-lcd-16x2)
5. [PETUNJUK PENGOPERASIAN & DASHBOARD UBIDOTS](#5-petunjuk-pengoperasian--dashboard-ubidots)
6. [SISTEM PROTEKSI & TELEGRAM ALARM](#6-sistem-proteksi--telegram-alarm)
7. [PANDUAN TROUBLESHOOTING (PEMECAHAN MASALAH)](#7-panduan-troubleshooting-pemecahan-masalah)

---

## 1. SPESIFIKASI & WIRING PERANGKAT

Perangkat ini ditenagai oleh mikrokontroler **ESP32** dengan konfigurasi pin perangkat keras (*wiring*) sebagai berikut:

| Komponen Hardware | Pin ESP32 | Deskripsi / Logika |
| :--- | :---: | :--- |
| **Relay Heater (Pemanas)** | Pin 19 | Output, Active-LOW (LOW = Menyala, HIGH = Mati) |
| **Relay Fan (Kipas)** | Pin 18 | Output, Active-LOW (LOW = Menyala, HIGH = Mati) |
| **LED Status Wi-Fi** | Pin 5 | Output, Active-LOW (Indikator koneksi internet/Wi-Fi) |
| **LED RGB (WS2812B / NeoPixel)** | Pin 13 | Output Data (Indikator warna mode sistem) |
| **Sensor Suhu & RH (AHT10)** | Pin 21 (SDA), 22 (SCL) | Sensor I2C (Membaca kondisi dalam tunnel) |
| **LCD 16x2 dengan PCF8574** | Pin 21 (SDA), 22 (SCL) | Layar display I2C (Alamat default: `0x27` / `0x3F`) |
| **Sensor Cahaya (LDR)** | Pin 32 (ADC) | Membaca intensitas cahaya luar |
| **Sensor Hujan (Rain Sensor)** | Pin 34 (ADC) | Mendeteksi kondisi cuaca (Cerah/Hujan) |

---

## 2. PERSIAPAN KONEKSI DAN AKUN (WIFI, UBIDOTS, TELEGRAM)

Sebelum menyalakan alat, pastikan beberapa persiapan berikut telah dilakukan agar alat dapat terhubung dengan internet dan layanan IoT:

### A. Pengaturan Hotspot / Wi-Fi
Perangkat ESP32 telah diprogram untuk mencari jaringan Wi-Fi statis berikut:
*   **SSID / Nama Wi-Fi:** `garam`
*   **Password / Kata Sandi:** `garamtunnel`

> [!IMPORTANT]  
> Anda harus menyediakan jaringan Wi-Fi (bisa menggunakan fitur *Personal Hotspot* pada Smartphone atau menggunakan Router Wi-Fi) dengan nama (**SSID**) dan sandi (**Password**) yang sama persis seperti di atas. Pastikan jaringan memiliki akses internet aktif.

### B. Akun dan Link Website Ubidots STEM
Dashboard visual IoT dibangun di atas platform **Ubidots STEM** (versi edukasi gratis).
*   **Tautan Login:** [https://stem.ubidots.com/](https://stem.ubidots.com/)
*   **Token API Perangkat (Tersemat di Kode):** `BBUS-zU6tkuMbBfteQE6M1BOZCcD3sTqKHm`
*   **Label Perangkat (Device Label):** `garam-tunnel`

> [!NOTE]  
> Data sensor dikirimkan ke cloud setiap **5 menit sekali** (untuk menghemat kuota transmisi) atau **seketika secara instan** saat terdeteksi perubahan status (sakelar/mode ditekan).

### C. Integrasi Telegram Bot
Perangkat terhubung dengan Telegram untuk mengirim pesan peringatan dini (*early warning system*) langsung ke handphone Anda jika terjadi malfungsi alat.
*   **Bot Telegram Token:** `8781715102:AAHjpdZhySokoQAGli4dBnwbyr9Uzt9NRg4`
*   **ID Chat Penerima (Chat ID):** `684783073`

---

## 3. FITUR DAN LOGIKA SISTEM

Sistem ini memiliki dua mode kerja utama yang dapat dipilih melalui dashboard Ubidots:

```mermaid
graph TD
    A[Sistem Menyala / Boot] --> B{Pilih Mode Ubidots}
    B -->|Mode Otomatis / Auto| C[Mode Otomatis]
    B -->|Mode Manual| D[Mode Manual]
    
    C --> C1{Pilih State via Slider}
    C1 -->|1| C2[STANDBY - Heater & Fan OFF]
    C1 -->|2| C3[RUNNING - Kontrol Sensor Aktif]
    C1 -->|3| C4[STOP - Heater & Fan OFF]
    
    C3 --> C3a[Suhu & Kelembapan Dibaca]
    C3a -->|Suhu < 39°C| C3b[Heater ON]
    C3a -->|Suhu > 45°C| C3c[Heater OFF]
    C3a -->|Suhu > 43°C & RH > 70%| C3d[Fan ON]
    C3a -->|Suhu <= 40°C ATAU RH < 60%| C3e[Fan OFF]

    D --> D1[Kontrol Manual lewat Sakelar Ubidots]
    D1 --> D2[Fan ON/OFF sesuai sakelar]
    D1 --> D3{Proteksi Suhu Heater}
    D3 -->|Suhu > 45°C| D4[Heater dipaksa OFF / Lock]
    D3 -->|Suhu < 39°C| D5[Heater di-Unlock / Sesuai sakelar]
```

### A. Mode Otomatis (Automatic Mode)
Diaktifkan ketika sakelar `mode_control` pada Ubidots bernilai `1`. Di dalam mode otomatis, status kerja dikendalikan menggunakan nilai slider `state_control`:
1.  **STANDBY (Slider = 1):** Sistem bersiap. Heater dan Fan dimatikan. LED RGB menyala **Kuning**.
2.  **RUNNING (Slider = 2):** Sistem aktif mengendalikan kondisi lingkungan. LED RGB menyala **Hijau**.
    *   **Logika Pemanas (Heater):**
        *   Heater akan menyala (**ON**) saat suhu di bawah **39.0 °C** (batas bawah hangat).
        *   Heater akan mati (**OFF**) saat suhu melebihi **45.0 °C** (suhu maksimal pengeringan garam).
    *   **Logika Kipas (Fan):**
        *   Fan akan menyala (**ON**) untuk membuang kelembapan berlebih saat suhu **> 43.0 °C** dan kelembapan (RH) **> 70.0%**.
        *   Fan akan mati kembali (**OFF**) saat suhu sudah turun ke **<= 40.0 °C** atau kelembapan turun di bawah **60.0%**.
3.  **STOP (Slider = 3):** Sistem berhenti bekerja secara total. Heater dan Fan dimatikan. LED RGB menyala **Putih**.

### B. Mode Manual (Manual Mode)
Diaktifkan ketika sakelar `mode_control` pada Ubidots bernilai `0`. Di mode ini, status kerja otomatis diabaikan. LED RGB menyala **Biru**.
*   Pengguna bebas menyalakan/mematikan **Fan** menggunakan sakelar `fan_control` di Ubidots.
*   Pengguna bebas menyalakan/mematikan **Heater** menggunakan sakelar `heater_control` di Ubidots.
*   **Fitur Keamanan Manual (Heater Lock):** Demi keamanan alat, jika suhu di dalam tunnel melewati batas **45.0 °C**, heater otomatis dipaksa mati (**OFF**), walaupun tombol sakelar Ubidots bernilai ON. Heater baru akan bisa dinyalakan manual kembali setelah suhu turun di bawah **39.0 °C**.

---

## 4. TAMPILAN DISPLAY LCD 16X2

LCD menampilkan informasi pemantauan yang berganti halaman secara otomatis setiap **8 detik sekali**. Terdapat 4 jenis halaman informasi:

### Halaman 1: Informasi Sensor Utama (Suhu & Kelembapan)
*   **Baris 1:** `Suhu: [Nilai]°C` (Suhu rata-rata dalam tunnel dari sensor AHT10 menggunakan moving average).
*   **Baris 2:** `RH  : [Nilai]%` (Kelembapan relatif udara dalam tunnel).

### Halaman 2: Status Kerja Perangkat & Waktu
*   **Baris 1:** `Mode: [STATUS]` (Menunjukkan status: `STANDBY`, `RUNNING`, `STOP`, `MANUAL`, atau `ERROR`).
*   **Baris 2:** `Date: DD/MM/YYYY HH:MM` (Waktu lokal real-time yang ter-singkronisasi otomatis dengan Server Internet NTP GMT+7).

### Halaman 3: Status Aktuator Aktif
*   **Baris 1:** `Kipas  : [ON/OFF]` (Kondisi relai kipas sirkulasi).
*   **Baris 2:** `Heater : [ON/OFF]` (Kondisi relai pemanas tunnel).

### Halaman 4: Sensor Cuaca dan Cahaya Luar
*   **Baris 1:** `Cuaca : [Cerah/Hujan]` (Berdasarkan pembacaan sensor air hujan di luar tunnel).
*   **Baris 2:** `Cahaya: [Terang/Redup/Gelap]` (Berdasarkan nilai sensor intensitas cahaya LDR).

---

## 5. PETUNJUK PENGOPERASIAN & DASHBOARD UBIDOTS

Ikuti langkah-langkah berikut untuk memulai penggunaan alat:

1.  **Nyalakan Hotspot Smartphone/Wi-Fi:** Buat hotspot dengan SSID `garam` dan Password `garamtunnel`.
2.  **Sambungkan Power Perangkat:** Hubungkan kabel USB ESP32 ke adaptor daya 5V minimal 2A.
3.  **Proses Booting Alat:**
    *   LCD akan menyala dan menampilkan teks perkenalan (Monitoring IoT Garam Tunnel & NIM Pembuat).
    *   LCD akan bertuliskan `Menghubungkan ke Wifi...`.
    *   Setelah berhasil terhubung, LED status Wi-Fi (Pin 5) akan menyala konstan dan LCD menampilkan pesan `Terhubung ke Wifi: garam`.
    *   Perangkat mengirimkan pesan pembuka ke Telegram penerima: `"Sistem Menyala - Perangkat Kristalisasi Garam berhasil terhubung ke WiFi..."`.
4.  **Buka Dashboard Ubidots:**
    *   Masuk ke situs [https://stem.ubidots.com/](https://stem.ubidots.com/) menggunakan akun Anda.
    *   Buka menu **Dashboard** yang telah dihubungkan dengan perangkat `garam-tunnel`.
    *   Di Dashboard, Anda akan melihat widget pemantauan berikut:
        *   **Gauge/Chart Suhu & Kelembaban:** Memantau parameter udara.
        *   **Indicator Cuaca & Cahaya:** Untuk memantau cuaca dan intensitas sinar matahari.
        *   **Switch Mode Control:** Ubah posisi ke ON (`1`) untuk mengaktifkan Mode Otomatis, atau OFF (`0`) untuk beralih ke Mode Manual.
        *   **Slider State Control:** Geser ke nilai `1` (Standby), `2` (Running), atau `3` (Stop) ketika sedang berada dalam Mode Otomatis.
        *   **Switch Fan & Heater Control:** Gunakan tombol ini untuk mengendalikan kipas & heater secara langsung saat berada di Mode Manual.

---

## 6. SISTEM PROTEKSI & TELEGRAM ALARM

Untuk mencegah kegagalan fatal seperti kebakaran akibat *overheat* (suhu terlalu panas) atau kegagalan sensor, sistem dilengkapi perlindungan pintar:

### A. Deteksi Malfungsi Sensor (Sensor Error)
*   **Kondisi:** Jika sensor AHT10 terputus secara fisik atau rusak, pembacaan suhu/kelembapan akan bernilai `NaN` (bukan angka).
*   **Aksi Sistem:** 
    1. Sistem langsung berganti ke **MODE ERROR**.
    2. Semua aktuator (Fan dan Heater) dipaksa **Mati (OFF)** demi keamanan.
    3. LED RGB berkedip **Merah** dengan interval 0.5 detik.
    4. Mengirim alarm darurat ke Telegram: 
       > 🚨 **ALARM SISTEM**  
       > Sensor suhu tidak terbaca (Koneksi terputus atau perangkat rusak). Segera periksa perangkat keras sensor!
    5. LCD Halaman 2 menampilkan `Mode: ERROR`.
*   **Pemulihan Otomatis (*Auto-Recovery*):** Jika koneksi sensor terhubung kembali dengan baik, sistem akan otomatis mendeteksi, mengembalikan ke mode kerja sebelumnya, dan mengirim notifikasi pemulihan di Telegram:
    > ℹ️ **INFO SISTEM**  
    > Sistem kembali normal. Sensor suhu telah terdeteksi.

### B. Deteksi Suhu Ekstrim (Overheat Protection)
*   **Kondisi:** Jika suhu di dalam tunnel melebihi batas aman kritis **65.0 °C**.
*   **Aksi Sistem:**
    1. Sistem mendeteksi potensi bahaya kebakaran dan beralih ke **MODE ERROR**.
    2. Heater dan Fan dipaksa **OFF** total.
    3. LED RGB berkedip **Merah**.
    4. Mengirim alarm darurat ke Telegram:
       > 🚨 **ALARM SISTEM**  
       > Suhu terdeteksi terlalu ekstrim (lebih dari 60 °C)! Suhu saat ini: 65°C. Sistem dimatikan otomatis untuk mencegah kerusakan/kebakaran.

---

## 7. PANDUAN TROUBLESHOOTING (PEMECAHAN MASALAH)

| Masalah | Kemungkinan Penyebab | Solusi Tindakan |
| :--- | :--- | :--- |
| **LCD macet di tulisan "Menghubungkan ke Wifi..."** | 1. Hotspot belum dinyalakan.<br>2. Nama SSID atau Sandi salah (perhatikan huruf besar/kecil).<br>3. Frekuensi Wi-Fi 5GHz (ESP32 hanya mendukung 2.4GHz). | 1. Nyalakan hotspot HP/Router.<br>2. Set nama Wi-Fi menjadi `garam` dan password `garamtunnel`. Sebaiknya matikan enkripsi WPA3 jika tidak terhubung.<br>3. Pastikan frekuensi Wi-Fi diatur ke **2.4 GHz**. |
| **Nilai Suhu & Kelembapan di LCD/Ubidots bernilai `nan`** | Kabel sensor AHT10 longgar atau lepas dari pin SDA/SCL (Pin 21 & 22). | Matikan daya alat, periksa kabel jumper I2C pada sensor AHT10, pastikan tidak ada kabel yang kendor atau salah pasang pin, lalu nyalakan kembali. |
| **Relay Kipas/Heater tidak mau menyala meskipun status di LCD bernilai "ON"** | 1. Kabel input tegangan ke modul relay lepas.<br>2. Relay rusak atau memerlukan suplai daya eksternal 5V yang terpisah. | Periksa kabel VCC (5V) dan GND yang menuju modul relay. Pastikan lampu indikator pada modul relay ikut menyala/berubah saat perintah ON dikirimkan. |
| **Pesan Telegram tidak terkirim saat sistem menyala** | 1. Koneksi Wi-Fi tidak mendapatkan akses internet.<br>2. Pengaturan Token Bot atau Chat ID salah. | Pastikan hotspot Anda memiliki kuota internet yang cukup dan dapat mengakses web. Jika menggunakan Telegram akun lain, Anda harus menyesuaikan `CHAT_ID` dan `BOT_TOKEN` di file source code `main.cpp`. |
| **Data di Ubidots tidak ter-update** | Pengiriman rutin diatur setiap 5 menit untuk efisiensi transfer data. | Tunggu 5 menit setelah perangkat menyala. Untuk tes instan, ubah sakelar manual di dashboard Ubidots untuk memancing pengiriman data seketika. |
