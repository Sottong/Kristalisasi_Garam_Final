#include <Arduino.h>
/*
 *****************************************************************************
 * PROJECT NAME: Alat pengkristal garam
 * AUTHOR      : Syaiful lutfi
 * DATE        : 30 januari 2026
 * VERSION     : 1.0.0
 * DESCRIPTION :
 * Memonitor garam tunnel secara real-time menggunakan sensor
 *****************************************************************************
 */

// ============================================================================
// SECTION 1: LIBRARIES
// Masukkan semua library yang dibutuhkan di sini.
// ============================================================================
#include <Adafruit_AHT10.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include "UbidotsESPMQTT.h"
#include "time.h"
#include <NeoPixelBus.h>
#include "sensors.h"
#include "actuators.h"


// ============================================================================
// SECTION 2: CONFIGURATION & CONSTANTS
// Definisi konfigurasi statis (tidak berubah) dan makro (#define).
// ============================================================================
#define SERIAL_BAUD_RATE 115200 // Kecepatan komunikasi serial

// Waktu Jeda (Non-blocking timing)
unsigned long pMil_1S = 0; // Previous millis untuk interval 1 detik
const long INTERVAL_SENSOR_1S = 1000;          // Baca sensor setiap 1 detik

unsigned long pMil_Display = 0; // Previous millis untuk display
const long INTERVAL_DISPLAY = 8000;    // Ganti halaman display setiap 3 detik

unsigned long pMil_5Min = 0;           // Previous millis untuk kirim data 5 menit
const long INTERVAL_5MIN = 5 * 60000;  // Kirim data setiap 5 menit

unsigned long pMil_30Min = 0;          // Previous millis untuk kirim data 30 menit
const long INTERVAL_30MIN = 30 * 60000;// Kirim data setiap 30 menit

// Variabel Global State
int currentDisplayPage = 1;
SystemMode currentSystemMode = MODE_STANDBY; // Default mode awal

// Shared Macros (copied from main.cpp so helper.c can use them)
#define TOKEN "BBUS-LzSXTeqyDcrpmddmYdmhmQQT9XBcs9"
#define WIFINAME "KosElisa"
#define WIFIPASS "kosElisa123456"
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

// wifi
bool fl_wifi_connected = false;

// Konfigurasi NTP
const char *ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600; // Untuk WIB (GMT+7), 7 jam * 3600 detik
const int daylightOffset_sec = 0;    // Di Indonesia tidak ada Daylight Saving Time

//MQTT
unsigned long mqttIgnoreStartTime = 0;


// Prototype Function
void callback(char *topic, byte *payload, unsigned int length);
String stringWaktu();
void wifi_monitoring(unsigned long currentMillis);
void subscribe_topic();
void ubi_monitoring();
void sendDataToUbidots(unsigned long currentMillis);

//


void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  Serial.println(F("--- System Starting ---"));
  initSensors();
  initActuators();
  
  lcd_boot(); // Tampilkan logo/boot screen di LCD

  // Ubidots
  client.setDebug(true); // Pass a true or false bool value to activate debug messages
  lcd_wifi_connecting_boot();
  fl_wifi_connected = client.wifiConnection(WIFINAME, WIFIPASS);
  if (fl_wifi_connected == true)
  {
    lcd_wifi_connected_boot(WIFINAME);
    client.begin(callback);
    subscribe_topic();
    client.add(ID_MODE_C, 1);
    client.add(ID_STATE_C, 0);
    client.add(ID_FAN_C, 0);
    client.add(ID_HEATER_C, 0);
    client.ubidotsPublish(DEVICE_LABEL);
    mqttIgnoreStartTime = millis(); // Mulai timer ignore saat terhubung
    controlWifiLed(true);
  }
  else
  {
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

  if (crnMillis - pMil_1S >= INTERVAL_SENSOR_1S)
  {
    pMil_1S = crnMillis;
    readSensors();
    // PERBAIKAN: Update display disini (setiap 1 detik) agar tidak membanjiri I2C
    updateDisplay(currentDisplayPage, currentSystemMode, stringWaktu());
  }

  // Logika Ganti Halaman LCD
  if (crnMillis - pMil_Display >= INTERVAL_DISPLAY){
    pMil_Display = crnMillis;
    
    // Increment halaman (1-4)
    currentDisplayPage++;
    if (currentDisplayPage > 4) currentDisplayPage = 1;
    
    // PERBAIKAN: Force update saat ganti halaman agar responsif (langsung berubah)
  }
}

void callback(char *topic, byte *payload, unsigned int length){
  if (millis() - mqttIgnoreStartTime < MQTT_IGNORE_DURATION) {
    Serial.println("MQTT Ignored: Startup Delay Protection");
    return;
  }

  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
}

String stringWaktu()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    Serial.println("Gagal mendapatkan waktu");
    return "N/A";
  }

  // 1. Menyiapkan buffer karakter
  char timeStringBuff[20];

  // 2. Mengatur format: %d (tgl), %m (bln angka), %Y (thn 4 digit), %H (jam), %M (menit)
  strftime(timeStringBuff, sizeof(timeStringBuff), "%d/%m/%Y %H:%M", &timeinfo);

  // 3. Memasukkan ke dalam variabel String
  String jamSekarang = String(timeStringBuff);

  return jamSekarang;
}

void wifi_monitoring(unsigned long currentMillis)
{
  if (WiFi.status() != WL_CONNECTED)
  {
    fl_wifi_connected = false;
    controlWifiLed(false);
    static unsigned long lastWifiReconnectAttempt = 0;
    if (currentMillis - lastWifiReconnectAttempt >= 10000)
    {
      lastWifiReconnectAttempt = currentMillis;
      Serial.println(F("Reconnecting to WiFi..."));
      WiFi.disconnect();
      WiFi.reconnect();
    }
  } else{
    fl_wifi_connected = true;
    controlWifiLed(true);
  }
}

void ubi_monitoring(){
  if (WiFi.status() == WL_CONNECTED)
  {
    if (!client.connected())
    {
      client.reconnect();
      
      subscribe_topic();
      mqttIgnoreStartTime = millis(); // Reset timer saat reconnect
    }
    client.loop();
  }
}

void subscribe_topic(){
  client.ubidotsSubscribe(DEVICE_LABEL, ID_MODE_C);
  client.ubidotsSubscribe(DEVICE_LABEL, ID_FAN_C);
  client.ubidotsSubscribe(DEVICE_LABEL, ID_HEATER_C);
  client.ubidotsSubscribe(DEVICE_LABEL, ID_STATE_C);
}

void sendDataToUbidots(unsigned long currentMillis)
{
  if (currentMillis - pMil_5Min >= INTERVAL_5MIN)
  {
    pMil_5Min = currentMillis;

    if (fl_wifi_connected && client.connected())
    {
      // Kirim Data Sensor
      client.add(ID_SUHU_P, getAvgTemperature());
      client.add(ID_KELEMBABAN_P, getAvgHumidity());
      
      char ctxRain[64];
      snprintf(ctxRain, sizeof(ctxRain), "\"kondisi\":\"%s\"", getRainContext());
      client.add(ID_CUACA_P, getRainRaw(), ctxRain);

      char ctxLdr[64];
      snprintf(ctxLdr, sizeof(ctxLdr), "\"kondisi\":\"%s\"", getLdrContext());
      client.add(ID_CAHAYA_P, getLdrRaw(), ctxLdr);
      client.ubidotsPublish(DEVICE_LABEL);

      // Kirim Status Aktuator & Mode
      client.add(ID_FAN_STATE_P, isFanOn() ? 1 : 0);
      client.add(ID_HEATER_STATE_P, isHeaterOn() ? 1 : 0);
      client.add(ID_CURRENT_STATE_P, (int)currentSystemMode);

      client.ubidotsPublish(DEVICE_LABEL);
      Serial.println(F("Data sensor & state terkirim ke Ubidots (5 Menit)"));
    }
  }
}