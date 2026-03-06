#ifndef ACTUATORS_H
#define ACTUATORS_H

#include <Arduino.h>

// Definisi Mode Sistem untuk Display
enum SystemMode {
    MODE_STANDBY,
    MODE_RUNNING,
    MODE_ERROR,
    MODE_STOP,
    MODE_MANUAL
};

void initActuators();
const char* getSystemModeStr(SystemMode mode);

// --- API Kontrol Relay ---
void controlHeater(bool turnOn);
bool isHeaterOn();

void controlFan(bool turnOn);
bool isFanOn();

// --- API Kontrol LED RGB ---
// Panggil fungsi ini di dalam void loop() utama agar animasi berjalan
void updateLedStatus();

void setLedManual();   // Mode Manual: Biru
void setLedStandby();  // Mode Otomasi: Kuning
void setLedRunning();  // Mode Otomasi: Hijau
void setLedStop();     // Mode Otomasi: Putih
void setLedError();    // Mode Otomasi: Merah Kedip

// --- API Kontrol LED Status (Wi-Fi) ---
void controlWifiLed(bool turnOn);
bool isWifiLedOn();

// --- API LCD Display ---
void lcd_boot();
void lcd_wifi_connecting_boot();
void lcd_wifi_connected_boot(const char* wifiName);
void lcd_wifi_timeout_boot();
void updateDisplay(int displayPage, SystemMode currentMode, String currentTime);

#endif // ACTUATORS_H