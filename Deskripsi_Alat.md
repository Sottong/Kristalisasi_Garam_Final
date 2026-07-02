# DESKRIPSI PERANGKAT: ALAT PENGKRISTAL GARAM (GARAM TUNNEL) BERBASIS IoT

Berikut adalah draf deskripsi alat yang dapat digunakan untuk kebutuhan penulisan dokumen Skripsi, laporan tugas akhir, maupun publikasi ilmiah. Deskripsi ini dibagi ke dalam tiga gaya bahasa: **Akademik (Formal/Skripsi)**, **Teknis Singkat**, dan **Ringkasan Umum (Bahasa Brosur/Readme)**.

---

## A. Gaya Bahasa Akademik (Cocok untuk Bab I / Bab III / Abstrak Skripsi)

**Judul Proyek/Sistem:**  
Sistem Monitoring dan Kontrol Lingkungan Garam Tunnel berbasis Internet of Things (IoT) untuk Optimalisasi Proses Kristalisasi Garam.

**Deskripsi:**  
Alat Pengkristal Garam (*Garam Tunnel*) berbasis IoT ini merupakan sebuah sistem tertanam (*embedded system*) pintar yang dirancang untuk memantau dan mengendalikan parameter mikro-klimat di dalam ruang kristalisasi garam (tunnel) secara real-time. Proses kristalisasi garam secara konvensional sangat bergantung pada penguapan alami oleh sinar matahari dan hembusan angin, yang sering kali tidak menentu akibat fluktuasi cuaca. Untuk mengatasi keterbatasan tersebut, sistem ini menggunakan mikrokontroler **ESP32** sebagai unit pemroses utama guna menjaga kondisi suhu dan kelembapan udara (*Relative Humidity*) pada rentang optimal secara otomatis.

Sistem monitoring didukung oleh beberapa sensor utama, yaitu sensor **AHT10** untuk mendeteksi suhu dan kelembapan di dalam tunnel dengan stabilitas tinggi (memanfaatkan algoritma *Moving Average Filter*), sensor **LDR** untuk mengukur intensitas cahaya matahari, serta **sensor hujan** untuk mendeteksi kondisi cuaca di sekitar area produksi. Data parameter lingkungan ini ditransmisikan secara nirkabel melalui protokol **MQTT** ke platform cloud **Ubidots** untuk divisualisasikan dalam bentuk grafik dashboard interaktif.

Sebagai elemen kontrol (*actuator*), perangkat ini mengendalikan dua modul beban daya tinggi lewat modul relay, yaitu **Heater (Elemen Pemanas)** untuk menaikkan suhu dalam tunnel ketika udara terlalu dingin, dan **Fan (Kipas Sirkulasi)** untuk mengeluarkan udara jenuh (uap air tinggi) keluar dari tunnel guna mempercepat laju evaporasi. Logika kendali diatur menggunakan metode *Finite State Machine* (FSM) yang membagi sistem menjadi mode Otomatis (*Running, Standby, Stop*), mode Manual, serta mode Error. Perangkat ini juga dilengkapi dengan antarmuka lokal berupa **LCD 16x2 I2C** yang berganti halaman secara dinamis, **LED RGB WS2812B** sebagai indikator visual mode operasional, serta sistem peringatan dini (*early warning system*) yang terintegrasi dengan **Telegram Bot API** untuk mengirimkan pesan darurat jika terjadi kegagalan sensor atau suhu berlebih (*overheat*).

---

## B. Gaya Bahasa Teknis (Cocok untuk Bab Alat dan Bahan / Spesifikasi Sistem)

**Arsitektur dan Spesifikasi Teknis Perangkat:**

1. **Unit Kontrol Utama (Brain):** 
   Menggunakan ESP32 Development Board dengan konektivitas Wi-Fi internal (frekuensi 2.4 GHz) yang bertugas mengeksekusi algoritma kontrol, memproses data analog/digital sensor, menangani sinkronisasi waktu jaringan melalui server NTP (*Network Time Protocol*), serta mengelola komunikasi data IoT.

2. **Subsistem Sensor (Inputs):**
   * **Sensor AHT10:** Membaca suhu (°C) dan kelembapan udara relatif (RH dalam %) via bus I2C (Pin SDA 21, SCL 22). Pembacaan distabilkan menggunakan filter rata-rata bergerak (*moving average*) dengan window size 20 sampel.
   * **Sensor Cahaya (LDR):** Terhubung ke Pin ADC 32 untuk mengklasifikasikan kondisi pencahayaan luar menjadi Terang, Redup, dan Gelap.
   * **Sensor Hujan (Rain Sensor):** Terhubung ke Pin ADC 34 untuk mendeteksi tingkat kebasahan air hujan dengan pembagian status Cerah atau Hujan.

3. **Subsistem Aktuator (Outputs):**
   * **Relay Pemanas & Kipas:** Dikontrol via pin GPIO 19 (Heater) dan GPIO 18 (Fan) menggunakan konfigurasi *Active-Low*.
   * **LED RGB NeoPixel (WS2812B):** Terhubung ke Pin 13 menggunakan metode komunikasi satu jalur (*Single-wire*) untuk menunjukkan status sistem dengan efek transisi warna halus (*color fading*).
   * **LCD I2C 16x2:** Menampilkan status sistem dan data sensor secara lokal yang terbagi ke dalam 4 halaman info dengan interval rotasi 8 detik.

4. **Subsistem Komunikasi & Cloud IoT:**
   * Pengiriman data sensor ke cloud Ubidots menggunakan protokol MQTT via port 1883 setiap interval 5 menit.
   * Pengendalian jarak jauh (*remote control*) secara dua arah (mode otomatis/manual, setpoint, dan penyalaan manual relay) yang diproses instan melalui callback MQTT.
   * Integrasi notifikasi darurat berbasis Telegram Bot API melalui protokol HTTPS aman untuk mengirimkan log alarm kegagalan sistem.

---

## C. Gaya Bahasa Umum (Cocok untuk Pendahuluan/Readme GitHub)

**Alat Pengkristal Garam Tunnel IoT** adalah solusi teknologi pertanian digital (*smart farming/smart production*) untuk mempercepat dan meningkatkan produktivitas hasil panen garam tunnel. Melalui pemanfaatan teknologi IoT, petani garam tidak perlu lagi memantau kondisi cuaca dan suhu tunnel secara manual di lapangan. 

**Fitur Utama:**
* **Pemantauan Otomatis 24/7:** Suhu, kelembapan, intensitas cahaya, dan kondisi cuaca dapat dipantau dari mana saja melalui smartphone atau laptop menggunakan dashboard Ubidots.
* **Kendali Suhu Pintar:** Pemanas akan menyala otomatis jika suhu terlalu dingin (di bawah 39°C) dan kipas akan membuang udara lembap secara cerdas ketika kelembapan di dalam tunnel terlalu jenuh (di atas 70% pada suhu tinggi).
* **Mode Manual Interaktif:** Memungkinkan operator menyalakan pemanas atau kipas dari jarak jauh dengan satu ketukan tombol di website Ubidots.
* **Fitur Keamanan Tinggi:** Sistem akan mematikan pemanas secara otomatis jika terdeteksi suhu ekstrim di atas 65°C atau jika sensor suhu rusak, dan segera mengirimkan pesan peringatan bahaya ke aplikasi Telegram pemilik lahan.
