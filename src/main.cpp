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


// ============================================================================
// SECTION 2: CONFIGURATION & CONSTANTS
// Definisi konfigurasi statis (tidak berubah) dan makro (#define).
// ============================================================================
#define SERIAL_BAUD_RATE 115200 // Kecepatan komunikasi serial

// Waktu Jeda (Non-blocking timing)
unsigned long pMil_1S = 0; // Previous millis untuk interval 1 detik
const long INTERVAL_SENSOR_1S = 1000;          // Baca sensor setiap 1 detik

unsigned long pMil_10S = 0; // Previous millis untuk interval 10 detik
const long INTERVAL_10S = 10000;       // Update display setiap 10 detik

const long INTERVAL_5MIN = 5 * 60000;  // Kirim data setiap 5 menit
const long INTERVAL_30MIN = 30 * 60000;// Kirim data setiap 30 menit

void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  Serial.println(F("--- System Starting ---"));
  initSensors();
}


void loop() {
  unsigned long crnMillis = millis();


  if (crnMillis - pMil_1S >= INTERVAL_SENSOR_1S)
  {
    pMil_1S = crnMillis;
    readSensors();
  }

  if (crnMillis - pMil_10S >= INTERVAL_10S){
    pMil_10S = crnMillis;
    Serial.print("Temperature: ");
    Serial.print(getAvgTemperature());
    Serial.println("°C");
    Serial.print("Humidity: ");
    Serial.print(getAvgHumidity());
    Serial.println("%");
    Serial.print("LDR Raw: ");
    Serial.println(getLdrRaw());
    Serial.print("LDR Context: ");
    Serial.println(getLdrContext());
    Serial.print("Rain Raw: ");
    Serial.println(getRainRaw());
    Serial.print("Rain Context: ");
    Serial.println(getRainContext());
    
  }
}