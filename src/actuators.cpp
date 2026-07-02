// ============================================================================
// LAMPIRAN 2.4: File Implementasi Aktuator (actuators.cpp)
// Deskripsi   : Implementasi kontrol relay pemanas dan kipas (aktif low), transisi
//               warna LED RGB NeoPixel (WS2812B) untuk penunjuk status, serta
//               logika rotasi tampilan menu monitor (4 halaman) pada layar LCD.
// Proyek      : Sistem Monitoring dan Kontrol Lingkungan Garam Tunnel berbasis IoT
// Programmer  : Syaiful Lutfi (NIM: 191220000202)
// ============================================================================

#include "actuators.h"
#include "index.h"
#include "sensors.h" 
#include <NeoPixelBus.h>
#include <LiquidCrystal_I2C.h>

// --- Konfigurasi NeoPixel ---
const uint16_t PIXEL_COUNT = 1; // Jumlah LED
NeoPixelBus<NeoGrbFeature, Neo800KbpsMethod> strip(PIXEL_COUNT, PIN_RGB);

// --- Konfigurasi LCD ---
// Alamat I2C biasanya 0x27 atau 0x3F. Sesuaikan jika tidak tampil.
LiquidCrystal_I2C lcd(0x27, 16, 2);

// --- Variabel Status LED ---
RgbColor currentColor(0, 0, 0); // Warna saat ini (untuk transisi)
RgbColor targetColor(0, 0, 0);  // Warna tujuan

bool isErrorMode = false;       // Flag mode error
unsigned long lastBlinkTime = 0;
const int BLINK_INTERVAL = 500; // Kecepatan kedip (ms)
bool blinkState = false;        // Status nyala/mati untuk kedip

void initActuators() {
    // Inisialisasi pin relay sebagai OUTPUT
    pinMode(PIN_PEMANAS, OUTPUT);
    pinMode(PIN_FAN, OUTPUT);
    pinMode(PIN_LED_STATUS, OUTPUT);

    // Set kondisi awal relay ke OFF (HIGH karena active low)
    digitalWrite(PIN_PEMANAS, HIGH);
    digitalWrite(PIN_FAN, HIGH);
    digitalWrite(PIN_LED_STATUS, HIGH);

    // Inisialisasi LED RGB
    strip.Begin();
    setLedStandby();
    strip.Show(); // Matikan LED saat awal
}

const char* getSystemModeStr(SystemMode mode) {
    switch (mode) {
        case MODE_STANDBY: return "STANDBY";
        case MODE_RUNNING: return "RUNNING";
        case MODE_ERROR:   return "ERROR";
        case MODE_STOP:    return "STOP";
        case MODE_MANUAL:  return "MANUAL";
        default:           return "UNKNOWN";
    }
}

// --- Implementasi Kontrol Relay ---

void controlHeater(bool turnOn) {
    if (turnOn) {
        digitalWrite(PIN_PEMANAS, LOW); // Active low: LOW untuk ON
    } else {
        digitalWrite(PIN_PEMANAS, HIGH); // Active low: HIGH untuk OFF
    }
}

bool isHeaterOn() {
    // Membaca status pin langsung. Karena Active LOW: Jika LOW (0) berarti ON (true)
    return digitalRead(PIN_PEMANAS) == LOW;
}

void controlFan(bool turnOn) {
    if (turnOn) {
        digitalWrite(PIN_FAN, LOW); // Active low: LOW untuk ON
    } else {
        digitalWrite(PIN_FAN, HIGH); // Active low: HIGH untuk OFF
    }
}

bool isFanOn() {
    // Membaca status pin langsung. Karena Active LOW: Jika LOW (0) berarti ON (true)
    return digitalRead(PIN_FAN) == LOW;
}

// --- Implementasi Kontrol LED RGB ---

// Fungsi helper untuk transisi halus (menggeser nilai current ke target)
uint8_t smoothStep(uint8_t current, uint8_t target) {
    const uint8_t step = 5; // Kecepatan transisi (semakin besar semakin cepat)
    if (current < target) {
        return (target - current < step) ? target : current + step;
    } else if (current > target) {
        return (current - target < step) ? target : current - step;
    }
    return current;
}

void updateLedStatus() {
    // 1. Logika Blinking Khusus Mode Error
    if (isErrorMode) {
        if (millis() - lastBlinkTime >= BLINK_INTERVAL) {
            lastBlinkTime = millis();
            blinkState = !blinkState;
            
            if (blinkState) {
                targetColor = RgbColor(255, 0, 0); // Merah
            } else {
                targetColor = RgbColor(0, 0, 0);   // Mati
            }
        }
    }

    // 2. Logika Smooth Transition (Fading)
    // Mengupdate warna saat ini mendekati warna target secara bertahap
    RgbColor nextColor(
        smoothStep(currentColor.R, targetColor.R),
        smoothStep(currentColor.G, targetColor.G),
        smoothStep(currentColor.B, targetColor.B)
    );

    // Hanya kirim data ke LED jika ada perubahan warna
    if (nextColor.R != currentColor.R || nextColor.G != currentColor.G || nextColor.B != currentColor.B) {
        currentColor = nextColor;
        strip.SetPixelColor(0, currentColor);
        strip.Show();
    }
}

void setLedManual() {
    isErrorMode = false;
    targetColor = RgbColor(0, 0, 255); // Biru
}

void setLedStandby() {
    isErrorMode = false;
    targetColor = RgbColor(255, 255, 0); // Kuning (Merah + Hijau)
}

void setLedRunning() {
    isErrorMode = false;
    targetColor = RgbColor(0, 255, 0); // Hijau
}

void setLedStop() {
    isErrorMode = false;
    targetColor = RgbColor(255, 255, 255); // Putih
}

void setLedError() {
    isErrorMode = true; // Mengaktifkan logika blinking di updateLedStatus
}

// --- Implementasi Kontrol LED Status (Wi-Fi) ---

void controlWifiLed(bool turnOn) {
    if (turnOn) {
        digitalWrite(PIN_LED_STATUS, LOW); // Active low: LOW untuk ON
    } else {
        digitalWrite(PIN_LED_STATUS, HIGH); // Active low: HIGH untuk OFF
    }
}

bool isWifiLedOn() {
    // Membaca status pin langsung. Karena Active LOW: Jika LOW (0) berarti ON (true)
    return digitalRead(PIN_LED_STATUS) == LOW;
}

// --- Implementasi LCD Display ---

void lcd_boot() {
    // Inisialisasi LCD dengan pin SDA SCL kustom (sesuai library LiquidCrystal_I2C_ESP32)
    lcd.init(PIN_SDA, PIN_SCL);
    lcd.backlight();
    
    lcd.setCursor(1, 0);
    lcd.print("Monitoring IoT");
    lcd.setCursor(2, 1);
    lcd.print("Garam Tunnel");
    delay(2000); // Dipercepat sedikit agar boot tidak terlalu lama
    
    lcd.clear();
    lcd.setCursor(1, 0);
    lcd.print("Syaiful Lutfi");
    lcd.setCursor(2, 1);
    lcd.print("191220000202");
    delay(2000);
    lcd.clear();
}

void lcd_wifi_connecting_boot() {
    lcd.clear();
    lcd.setCursor(1, 0);
    lcd.print("Menghubungkan");
    lcd.setCursor(3, 1);
    lcd.print("ke Wifi...");
    delay(1000);
}

void lcd_wifi_connected_boot(const char* wifiName) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Terhubung ke");
    lcd.setCursor(0, 1);
    lcd.print("Wifi:");
    lcd.setCursor(6, 1); // Geser sedikit agar muat
    lcd.print(wifiName);
    delay(2000);
    lcd.clear();
}

void lcd_wifi_timeout_boot() {
    lcd.clear();
    lcd.setCursor(2, 0);
    lcd.print("Wifi Timeout");
    lcd.setCursor(0, 1);
    lcd.print("Gagal Terhubung");
    delay(2000);
    lcd.clear();
}

void updateDisplay(int displayPage, SystemMode currentMode, String currentTime) {
    static int lastDisplayPage = 0;
    if (displayPage != lastDisplayPage) {
        lcd.clear();
        lastDisplayPage = displayPage;
    }

    switch (displayPage) {
    case 1: {
        // Display 1: Suhu & Humidity (Ambil dari API sensors.h)
        char lineBuffer[20]; // Perbesar buffer agar aman dari overflow

        // Baris 0: Suhu
        snprintf(lineBuffer, sizeof(lineBuffer), "Suhu: %.1f%cC", getAvgTemperature(), (char)223);
        lcd.setCursor(0, 0);
        lcd.print(lineBuffer);
        // Hapus sisa karakter dari tulisan sebelumnya dengan spasi
        for (int i = strlen(lineBuffer); i < 16; i++) { lcd.print(" "); }

        // Baris 1: Kelembaban
        // "Kelembaban: " terlalu panjang (12 char). Gunakan "RH" agar muat di 16 char.
        snprintf(lineBuffer, sizeof(lineBuffer), "RH  : %.1f%%", getAvgHumidity());
        lcd.setCursor(0, 1);
        lcd.print(lineBuffer);
        // Hapus sisa karakter dari tulisan sebelumnya dengan spasi
        for (int i = strlen(lineBuffer); i < 16; i++) { lcd.print(" "); }
        break;
    }
    case 2: {
        // Display 2: Mode & Jam
        char lineBuffer[20];
        const char* modeStr = getSystemModeStr(currentMode);
        
        // Baris 0: Mode
        snprintf(lineBuffer, sizeof(lineBuffer), "Mode: %s", modeStr);
        lcd.setCursor(0, 0);
        lcd.print(lineBuffer);
        for (int i = strlen(lineBuffer); i < 16; i++) { lcd.print(" "); }

        // Baris 1: Jam
        snprintf(lineBuffer, sizeof(lineBuffer), "Date: %s", currentTime.c_str());
        lcd.setCursor(0, 1);
        lcd.print(lineBuffer);
        for (int i = strlen(lineBuffer); i < 16; i++) { lcd.print(" "); }
        break;
    }
    case 3:
        // Display 3: Status Aktuator (Panjang teks "ON "/"OFF" tetap, tidak perlu clear)
        lcd.setCursor(0, 0);
        lcd.print("Kipas  : ");
        lcd.print(isFanOn() ? "ON " : "OFF");

        lcd.setCursor(0, 1);
        lcd.print("Heater : ");
        lcd.print(isHeaterOn() ? "ON " : "OFF");
        break;
    case 4: {
        // Display 4: Cahaya & Hujan
        char lineBuffer[20];

        snprintf(lineBuffer, sizeof(lineBuffer), "Cuaca : %s", getRainContext());
        lcd.setCursor(0, 0);
        lcd.print(lineBuffer);
        for (int i = strlen(lineBuffer); i < 16; i++) { lcd.print(" "); }

        snprintf(lineBuffer, sizeof(lineBuffer), "Cahaya: %s", getLdrContext());
        lcd.setCursor(0, 1);
        lcd.print(lineBuffer);
        for (int i = strlen(lineBuffer); i < 16; i++) { lcd.print(" "); }
        break;
    }
    }
}