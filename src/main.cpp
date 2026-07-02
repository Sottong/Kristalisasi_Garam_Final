// ============================================================================
// LAMPIRAN 2.6: File Program Utama (main.cpp)
// Deskripsi   : Kode program utama sistem berbasis ESP32. Mengelola koneksi WiFi,
//               sinkronisasi waktu NTP, pengiriman data MQTT ke Ubidots, alarm
//               Telegram Bot, serta logika kontrol mesin status terhingga (FSM)
//               untuk otomasi kipas dan pemanas dalam tunnel kristalisasi garam.
// Proyek      : Sistem Monitoring dan Kontrol Lingkungan Garam Tunnel berbasis IoT
// Programmer  : Syaiful Lutfi (NIM: 191220000202)
// Tanggal     : 30 Januari 2026 (Versi 1.0.0)
// ============================================================================

#include <Arduino.h>

// ============================================================================
// SECTION 1: LIBRARIES
// Masukkan semua library yang dibutuhkan di sini.
// ============================================================================
#include "UbidotsESPMQTT.h"
#include "actuators.h"
#include "sensors.h"
#include "time.h"
#include <Adafruit_AHT10.h>
#include <LiquidCrystal_I2C.h>
#include <NeoPixelBus.h>
#include <UniversalTelegramBot.h>
#include <WiFiClientSecure.h>
#include <Wire.h>

// ============================================================================
// SECTION 2: CONFIGURATION & CONSTANTS
// Definisi konfigurasi statis (tidak berubah) dan makro (#define).
// ============================================================================
#define SERIAL_BAUD_RATE 115200 // Kecepatan komunikasi serial

// Waktu Jeda (Non-blocking timing)
unsigned long pMil_1S = 0;            // Previous millis untuk interval 1 detik
const long INTERVAL_SENSOR_1S = 1000; // Baca sensor setiap 1 detik

unsigned long pMil_Display = 0;     // Previous millis untuk display
const long INTERVAL_DISPLAY = 8000; // Ganti halaman display setiap 3 detik

unsigned long pMil_5Min = 0; // Previous millis untuk kirim data 5 menit
const long INTERVAL_5MIN = 2 * 60000; // Kirim data setiap 5 menit

unsigned long pMil_30Min = 0; // Previous millis untuk kirim data 30 menit
const long INTERVAL_30MIN = 30 * 60000; // Kirim data setiap 30 menit

unsigned long pMil_Resubscribe = 0; // Previous millis untuk resubscribe
const long INTERVAL_RESUBSCRIBE = 60 * 60000; // Resubscribe setiap 1 jam

// --- Konstanta Suhu & Logika Kontrol ---
const float T_BAWAH = 33.0;
const float T_TENGAH = 39.0;
const float T_ATAS = 45.0;

// Variabel Global Control
bool isManualMode = false;           // false = Otomatis, true = Manual
bool isError = false;                // Global Error Flag
bool manualFanCmd = false;           // Command Fan dari MQTT (Manual Mode)
bool manualHeaterCmd = false;        // Command Heater dari MQTT (Manual Mode)
bool heaterProtectionActive = false; // Proteksi Heater di Manual Mode

// Variabel Global State
int currentDisplayPage = 1;
SystemMode currentSystemMode = MODE_STANDBY; // Default mode awal

// Shared Macros (copied from main.cpp so helper.c can use them)
// #define TOKEN "BBUS-LzSXTeqyDcrpmddmYdmhmQQT9XBcs9"
// #define WIFINAME "KosElisa"
// #define WIFIPASS "kosElisa123456"
// #define DEVICE_LABEL "garam-tunnel"

// Akun baru
#define TOKEN "BBUS-zU6tkuMbBfteQE6M1BOZCcD3sTqKHm"
#define WIFINAME "garam"
#define WIFIPASS "garamtunnel"
#define DEVICE_LABEL "garam-tunnel"

// ID variable ubidots
#define ID_SUHU_P "suhu"
#define ID_KELEMBABAN_P "kelembaban"
#define ID_CUACA_P "cuaca"
#define ID_CAHAYA_P "cahaya"
#define ID_FAN_STATE_P "fan_state"
#define ID_HEATER_STATE_P "heater_state"
#define ID_CURRENT_STATE_P "current_state"

#define ID_FAN_C "fan_control"
#define ID_HEATER_C "heater_control"
#define ID_MODE_C "mode_control"
#define ID_STATE_C "state_control"

#define MQTT_IGNORE_DURATION 10000 // Abaikan kontrol MQTT selama 10 detik awal
// ============================================================================
// SECTION 4: GLOBAL VARIABLES & OBJECTS
// Variabel yang bisa diakses di seluruh program dan inisialisasi objek.
// ============================================================================
Ubidots client(TOKEN);

// Telegram Bot
#define BOT_TOKEN "8781715102:AAHjpdZhySokoQAGli4dBnwbyr9Uzt9NRg4"
#define CHAT_ID "684783073"
WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);
bool errorNotified = false;

// wifi
bool fl_wifi_connected = false;

// Konfigurasi NTP
const char *ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600; // Untuk WIB (GMT+7), 7 jam * 3600 detik
const int daylightOffset_sec = 0; // Di Indonesia tidak ada Daylight Saving Time

// MQTT
unsigned long mqttIgnoreStartTime = 0;

// Prototype Function
void callback(char *topic, byte *payload, unsigned int length);
String stringWaktu();
void wifi_monitoring(unsigned long currentMillis);
void subscribe_topic();
void ubi_monitoring();
void sendDataToUbidots(unsigned long currentMillis);
void controlSystem();
void safetyReset();
void checkAndReportStateChanges();

//

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  Serial.println(F("--- System Starting ---"));
  initSensors();
  initActuators();

  lcd_boot(); // Tampilkan logo/boot screen di LCD

  // Telegram SSL/TLS config
  secured_client.setInsecure();

  // Ubidots
  client.setDebug(
      true); // Pass a true or false bool value to activate debug messages
  lcd_wifi_connecting_boot();
  fl_wifi_connected = client.wifiConnection(WIFINAME, WIFIPASS);
  if (fl_wifi_connected == true) {
    lcd_wifi_connected_boot(WIFINAME);

    // Test Telegram message on boot
    Serial.println("Mengirim test message ke Telegram...");
    bot.sendMessage(CHAT_ID,
                    "*Sistem Menyala*\nPerangkat Kristalisasi Garam berhasil "
                    "terhubung ke WiFi dan siap beroperasi.",
                    "Markdown");

    client.begin(callback);
    subscribe_topic();
    client.add(ID_MODE_C, 1);
    client.add(ID_STATE_C, 0);
    client.add(ID_FAN_C, 0);
    client.add(ID_HEATER_C, 0);
    client.ubidotsPublish(DEVICE_LABEL);
    mqttIgnoreStartTime = millis(); // Mulai timer ignore saat terhubung
    controlWifiLed(true);
  } else {
    Serial.println("Wifi TImeout, Tidak bisa terhubung");
    lcd_wifi_timeout_boot();
    controlWifiLed(false);
  }

  // waktu
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
}

void loop() {
  unsigned long crnMillis = millis();

  // Update status LED (untuk animasi blinking dan transisi warna)
  updateLedStatus();
  wifi_monitoring(crnMillis);
  ubi_monitoring();
  sendDataToUbidots(crnMillis);
  controlSystem();              // Jalankan logika FSM setiap loop
  checkAndReportStateChanges(); // Cek perubahan state fan/heater secara
                                // real-time

  // Resubscribe rutin setiap 1 jam untuk menjaga koneksi topik
  if (crnMillis - pMil_Resubscribe >= INTERVAL_RESUBSCRIBE) {
    pMil_Resubscribe = crnMillis;
    if (fl_wifi_connected && client.connected()) {
      Serial.println(F("Melakukan Resubscribe Topik Rutin (1 Jam)..."));
      subscribe_topic();
    }
  }

  if (crnMillis - pMil_1S >= INTERVAL_SENSOR_1S) {
    pMil_1S = crnMillis;
    readSensors();
    // PERBAIKAN: Update display disini (setiap 1 detik) agar tidak membanjiri
    // I2C
    updateDisplay(currentDisplayPage, currentSystemMode, stringWaktu());
  }

  // Logika Ganti Halaman LCD
  if (crnMillis - pMil_Display >= INTERVAL_DISPLAY) {
    pMil_Display = crnMillis;

    // Increment halaman (1-4)
    currentDisplayPage++;
    if (currentDisplayPage > 4)
      currentDisplayPage = 1;

    // PERBAIKAN: Force update saat ganti halaman agar responsif (langsung
    // berubah)
  }
}

void callback(char *topic, byte *payload, unsigned int length) {
  // Cek apakah masih dalam masa pengabaian (startup delay)
  if (millis() - mqttIgnoreStartTime < MQTT_IGNORE_DURATION) {
    Serial.println("MQTT Ignored: Startup Delay Protection");
    return;
  }

  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();

  // 1. Kontrol Mode (Manual / Otomatis)
  // Referensi: '1' = OTOMATIS, '0' = MANUAL
  if (strstr(topic, ID_MODE_C) != NULL) {
    if ((char)payload[0] == '1') {
      if (isManualMode) { // Jika sebelumnya Manual, ubah ke Otomatis
        isManualMode = false;
        safetyReset();
      }
    } else if ((char)payload[0] == '0') {
      if (!isManualMode) { // Jika sebelumnya Otomatis, ubah ke Manual
        isManualMode = true;
        safetyReset();
      }
    }
  }

  // 2. Kontrol State Otomatis (Standby/Running/Stop)
  else if (strstr(topic, ID_STATE_C) != NULL) {
    if (!isManualMode) {
      // Mapping Slider: 1=STANDBY, 2=RUNNING, 3=STOP
      char p[length + 1];
      memcpy(p, payload, length);
      p[length] = '\0';
      int val = atoi(p); // Mengubah payload ke int (misal "1.0" -> 1)

      if (val == 1)
        currentSystemMode = MODE_STANDBY;
      else if (val == 2)
        currentSystemMode = MODE_RUNNING;
      else if (val == 3)
        currentSystemMode = MODE_STOP;
    }
  }

  // 3. Kontrol Manual Fan
  else if (strstr(topic, ID_FAN_C) != NULL) {
    if (isManualMode) {
      if ((char)payload[0] == '1')
        manualFanCmd = true;
      else if ((char)payload[0] == '0')
        manualFanCmd = false;
    }
  }

  // 4. Kontrol Manual Heater
  else if (strstr(topic, ID_HEATER_C) != NULL) {
    if (isManualMode) {
      if ((char)payload[0] == '1')
        manualHeaterCmd = true;
      else if ((char)payload[0] == '0')
        manualHeaterCmd = false;
    }
  }
}

String stringWaktu() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Gagal mendapatkan waktu");
    return "N/A";
  }

  // 1. Menyiapkan buffer karakter
  char timeStringBuff[20];

  // 2. Mengatur format: %d (tgl), %m (bln angka), %Y (thn 4 digit), %H (jam),
  // %M (menit)
  strftime(timeStringBuff, sizeof(timeStringBuff), "%d/%m/%Y %H:%M", &timeinfo);

  // 3. Memasukkan ke dalam variabel String
  String jamSekarang = String(timeStringBuff);

  return jamSekarang;
}

void wifi_monitoring(unsigned long currentMillis) {
  if (WiFi.status() != WL_CONNECTED) {
    fl_wifi_connected = false;
    controlWifiLed(false);
    static unsigned long lastWifiReconnectAttempt = 0;
    if (currentMillis - lastWifiReconnectAttempt >= 10000) {
      lastWifiReconnectAttempt = currentMillis;
      Serial.println(F("Reconnecting to WiFi..."));
      WiFi.disconnect();
      WiFi.reconnect();
    }
  } else {
    fl_wifi_connected = true;
    controlWifiLed(true);
  }
}

void ubi_monitoring() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!client.connected()) {
      client.reconnect();

      subscribe_topic();
      mqttIgnoreStartTime = millis(); // Reset timer saat reconnect
    }
    client.loop();
  }
}

void subscribe_topic() {
  client.ubidotsSubscribe(DEVICE_LABEL, ID_MODE_C);
  client.ubidotsSubscribe(DEVICE_LABEL, ID_FAN_C);
  client.ubidotsSubscribe(DEVICE_LABEL, ID_HEATER_C);
  client.ubidotsSubscribe(DEVICE_LABEL, ID_STATE_C);
}

void sendDataToUbidots(unsigned long currentMillis) {
  if (currentMillis - pMil_5Min >= INTERVAL_5MIN) {
    pMil_5Min = currentMillis;

    if (fl_wifi_connected && client.connected()) {
      // Kirim Data Sensor
      client.add(ID_SUHU_P, getAvgTemperature());
      client.add(ID_KELEMBABAN_P, getAvgHumidity());

      char ctxRain[64];
      snprintf(ctxRain, sizeof(ctxRain), "\"kondisi\":\"%s\"",
               getRainContext());
      client.add(ID_CUACA_P, getRainRaw(), ctxRain);

      char ctxLdr[64];
      snprintf(ctxLdr, sizeof(ctxLdr), "\"kondisi\":\"%s\"", getLdrContext());
      client.add(ID_CAHAYA_P, getLdrRaw(), ctxLdr);
      client.ubidotsPublish(DEVICE_LABEL);

      // Kirim Status Aktuator & Mode
      client.add(ID_FAN_STATE_P, isFanOn() ? 1 : 0);
      client.add(ID_HEATER_STATE_P, isHeaterOn() ? 1 : 0);

      char ctxState[64];
      snprintf(ctxState, sizeof(ctxState), "\"kondisi\":\"%s\"",
               getSystemModeStr(currentSystemMode));
      client.add(ID_CURRENT_STATE_P, (int)currentSystemMode, ctxState);

      client.ubidotsPublish(DEVICE_LABEL);
      Serial.println(F("Data sensor & state terkirim ke Ubidots (5 Menit)"));
    }
  }
}

// --- Fungsi Safety Reset ---
void safetyReset() {
  controlFan(false);
  controlHeater(false);
  manualFanCmd = false;
  manualHeaterCmd = false;
  heaterProtectionActive = false;

  // Jika kembali ke Auto, default ke STANDBY
  if (!isManualMode) {
    currentSystemMode = MODE_STANDBY;
  } else {
    currentSystemMode = MODE_MANUAL;
  }
  Serial.println(F("Safety Reset Triggered"));
}

// --- Logika Utama Sistem (FSM) ---
void controlSystem() {
  float t = getAvgTemperature();
  float h = getAvgHumidity();

  // Variabel statis untuk menyimpan mode sebelum error terjadi
  static SystemMode lastValidMode = MODE_STANDBY;

  // --- TRIGGER ERROR OTOMATIS ---
  // Jika sensor tidak terbaca (NaN) atau suhu melebihi batas aman (misal 60°C)
  bool errorCondition = (isnan(t) || t > 65.0);

  // 1. GLOBAL ERROR STATE
  // Prioritas tertinggi, mengabaikan mode lain
  if (errorCondition) {
    if (!isError) {
      isError = true;
      // Simpan mode terakhir jika bukan error
      if (currentSystemMode != MODE_ERROR) {
        lastValidMode = currentSystemMode;
      }
      currentSystemMode = MODE_ERROR;
    }
    controlFan(false);
    controlHeater(false);
    setLedError(); // LED Merah Kedip

    // Kirim notifikasi Telegram sekali
    if (!errorNotified && fl_wifi_connected) {
      if (isnan(t)) {
        bot.sendMessage(
            CHAT_ID,
            "*ALARM SISTEM*\nSensor suhu tidak terbaca (Koneksi terputus atau "
            "perangkat rusak). Segera periksa perangkat keras sensor!",
            "Markdown");
      } else {
        bot.sendMessage(
            CHAT_ID,
            "*ALARM SISTEM*\nSuhu terdeteksi terlalu ekstrim (lebih dari 60 "
            "°C)!\nSuhu saat ini: 65°C.\nSistem dimatikan otomatis untuk "
            "mencegah kerusakan/kebakaran.",
            "Markdown");
      }
      errorNotified = true;
      Serial.println("Telegram: Notifikasi Error Terkirim");
    }

    return;
  } else {
    // Auto-Recovery: Jika sebelumnya error, kembalikan ke mode terakhir
    if (isError) {
      isError = false;
      errorNotified = false; // Reset notifikasi agar dapat mengirim kembali
                             // jika terjadi error lain waktu
      currentSystemMode = lastValidMode;

      if (fl_wifi_connected) {
        bot.sendMessage(CHAT_ID,
                        "*INFO SISTEM*\nSistem kembali normal. Sensor suhu "
                        "telah terdeteksi.",
                        "Markdown");
        Serial.println("Telegram: Notifikasi Recovery Terkirim");
      }
    }
  }

  // 2. MODE MANUAL
  if (isManualMode) {
    currentSystemMode = MODE_MANUAL;
    setLedManual(); // LED Biru

    // Kontrol Fan Manual
    controlFan(manualFanCmd);

    // Proteksi Heater Manual
    if (t > T_ATAS) {
      heaterProtectionActive = true; // Lock heater OFF
    } else if (t < T_TENGAH) {
      heaterProtectionActive = false; // Unlock heater
    }

    // Kontrol Heater Manual dengan Proteksi
    if (heaterProtectionActive) {
      controlHeater(false);
    } else {
      controlHeater(manualHeaterCmd);
    }
    return;
  }

  // 3. MODE OTOMATIS
  // State diatur via MQTT (ID_STATE_C) -> currentSystemMode
  switch (currentSystemMode) {
  case MODE_STANDBY:
    setLedStandby(); // LED Kuning
    controlFan(false);
    controlHeater(false);
    break;

  case MODE_STOP:
    setLedStop(); // LED Putih
    controlFan(false);
    controlHeater(false);
    break;

  case MODE_RUNNING:
    setLedRunning(); // LED Hijau

    // --- Logika Heater (Tetap) ---
    if (t > T_ATAS) {
      controlHeater(false);
    } else if (t < T_TENGAH) {
      controlHeater(true);
    }

    // --- Logika Fan (Baru) ---
    // ON: Suhu > 43 && Kelembaban > 70
    // OFF: Suhu <= 40 || Kelembaban < 60
    if (t > 43.0 && h > 70.0) {
      controlFan(true);
    } else if (t <= 40.0 || h < 60.0) {
      controlFan(false);
    }
    break;

  default:
    // Fallback safety
    controlFan(false);
    controlHeater(false);
    break;
  }
}

// --- Fungsi Cek Perubahan State (Event Based) ---
void checkAndReportStateChanges() {
  // Variabel statis untuk menyimpan status terakhir
  static bool lastFanState = false;
  static bool lastHeaterState = false;
  static SystemMode lastSystemModeState = MODE_STANDBY;

  bool currentFanState = isFanOn();
  bool currentHeaterState = isHeaterOn();

  bool stateChanged = false;

  // Cek perubahan Fan
  if (currentFanState != lastFanState) {
    lastFanState = currentFanState;
    stateChanged = true;
  }
  // Cek perubahan Heater
  if (currentHeaterState != lastHeaterState) {
    lastHeaterState = currentHeaterState;
    stateChanged = true;
  }
  // Cek perubahan Mode Sistem
  if (currentSystemMode != lastSystemModeState) {
    lastSystemModeState = currentSystemMode;
    stateChanged = true;
  }

  if (stateChanged && fl_wifi_connected && client.connected()) {
    client.add(ID_FAN_STATE_P, currentFanState ? 1 : 0);
    client.add(ID_HEATER_STATE_P, currentHeaterState ? 1 : 0);
    client.ubidotsPublish(DEVICE_LABEL);
    // Tambahkan data suhu dan kelembapan saat terjadi perubahan state
    client.add(ID_SUHU_P, getAvgTemperature());
    client.add(ID_KELEMBABAN_P, getAvgHumidity());

    char ctxState[64];
    snprintf(ctxState, sizeof(ctxState), "\"kondisi\":\"%s\"",
             getSystemModeStr(currentSystemMode));
    client.add(ID_CURRENT_STATE_P, (int)currentSystemMode, ctxState);
    client.ubidotsPublish(DEVICE_LABEL);
    Serial.println(F("State Change Detected: Data sent to Ubidots"));
  }
}