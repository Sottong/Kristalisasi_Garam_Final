// ============================================================================
// LAMPIRAN 2.2: File Implementasi Sensor (sensors.cpp)
// Deskripsi   : Implementasi pembacaan sensor AHT10 menggunakan filter rata-rata
//               bergerak (Moving Average), serta pembacaan analog sensor LDR
//               dan pendeteksi hujan beserta klasifikasi status lingkungannya.
// Proyek      : Sistem Monitoring dan Kontrol Lingkungan Garam Tunnel berbasis IoT
// Programmer  : Syaiful Lutfi (NIM: 191220000202)
// ============================================================================

#include "index.h"
#include "sensors.h"
#include <Adafruit_AHT10.h>

// ============================================================================
// GLOBAL VARIABLES & OBJECTS
// Variabel yang bisa diakses di seluruh program dan inisialisasi objek.
// ============================================================================
Adafruit_AHT10 aht;

// Variabel Moving Average
const int MA_WINDOW = 20;       // Jumlah sampel moving average
float tempBuffer[MA_WINDOW];    // Buffer suhu
float humBuffer[MA_WINDOW];     // Buffer kelembapan
int maIndex = 0;                // Indeks buffer saat ini
int maCount = 0;                // Jumlah data yang sudah masuk (untuk awal start)
float currentAvgTemp = 0.0;     // Hasil rata-rata suhu
float currentAvgHum = 0.0;      // Hasil rata-rata kelembapan

// --- LDR & Rain Sensor ---
static int currentLdrRaw = 0;
static const char* currentLdrContext = "Gelap";
static int currentRainRaw = 0;
static const char* currentRainContext = "Cerah";

// Thresholds (dapat disesuaikan/dikalibrasi)
const int LDR_TERANG_THRESHOLD = 200;
const int LDR_REDUP_THRESHOLD = 20;
const int RAIN_THRESHOLD = 2000; // Nilai ADC di bawah ini dianggap hujan


void initSensors() {
    aht.begin();
    pinMode(PIN_LDR, INPUT);
    pinMode(PIN_RAIN, INPUT);
}

void readSensors() {
  // AHT10
  sensors_event_t humidity, temp;
  aht.getEvent(&humidity, &temp); // populate temp and humidity objects with fresh data
  
  // --- Logika Moving Average ---
  // Masukkan data baru ke buffer
  tempBuffer[maIndex] = temp.temperature;
  humBuffer[maIndex] = humidity.relative_humidity;
  
  // Update index dan count
  maIndex = (maIndex + 1) % MA_WINDOW;
  if (maCount < MA_WINDOW) maCount++;

  // Hitung rata-rata
  float tempSum = 0;
  float humSum = 0;
  for (int i = 0; i < maCount; i++) {
    tempSum += tempBuffer[i];
    humSum += humBuffer[i];
  }
  
  currentAvgTemp = tempSum / maCount;
  currentAvgHum = humSum / maCount;

  // --- LDR Sensor ---
  currentLdrRaw = analogRead(PIN_LDR);
  if (currentLdrRaw >= LDR_TERANG_THRESHOLD) {
      currentLdrContext = "Terang";
  } else if (currentLdrRaw >= LDR_REDUP_THRESHOLD) {
      currentLdrContext = "Redup";
  } else {
      currentLdrContext = "Gelap";
  }

  // --- Rain Sensor ---
  currentRainRaw = analogRead(PIN_RAIN);
  if (currentRainRaw < RAIN_THRESHOLD) {
      currentRainContext = "Hujan";
  } else {
      currentRainContext = "Cerah";
  }
}

// ============================================================================
// API FUNCTIONS
// ============================================================================
float getAvgTemperature() {
    return currentAvgTemp;
}

float getAvgHumidity() {
    return currentAvgHum;
}

int getLdrRaw() {
    return currentLdrRaw;
}

const char* getLdrContext() {
    return currentLdrContext;
}

int getRainRaw() {
    return currentRainRaw;
}

const char* getRainContext() {
    return currentRainContext;
}