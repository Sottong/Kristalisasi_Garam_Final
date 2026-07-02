// ============================================================================
// LAMPIRAN 2.5: File Pemetaan Pin Hardware (index.h)
// Deskripsi   : Definisi pin-pin GPIO mikrokontroler ESP32 untuk sensor (LDR,
//               Rain, I2C SDA/SCL) dan aktuator (Fan, Heater, RGB, LED Status)
//               agar pemetaan hardware modular dan mudah dikonfigurasi.
// Proyek      : Sistem Monitoring dan Kontrol Lingkungan Garam Tunnel berbasis IoT
// Programmer  : Syaiful Lutfi (NIM: 191220000202)
// ============================================================================

#ifndef INDEX_H
#define INDEX_H

#include <Arduino.h>


// ============================================================================
// SECTION 1: PIN DEFINITIONS
// Pemetaan pin hardware agar mudah diubah jika wiring berubah.
// ============================================================================
#define PIN_LED_STATUS 5 // Pin LED status - Aktif LOW
#define PIN_FAN 18       // Pin Fan - Aktif LOW
#define PIN_PEMANAS 19   // Pin Pemanas - Aktif LOW
#define PIN_LDR 32
#define PIN_RAIN 34
#define PIN_SDA 21
#define PIN_SCL 22
#define PIN_RGB 13

#endif // INDEX_H