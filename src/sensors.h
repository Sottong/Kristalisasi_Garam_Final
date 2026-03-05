#ifndef SENSORS_MODULE_H
#define SENSORS_MODULE_H

#include <Arduino.h>

void initSensors();
void readSensors();

// API untuk mendapatkan data sensor (Moving Average)
float getAvgTemperature();
float getAvgHumidity();

// API untuk mendapatkan data sensor Cahaya (LDR)
int getLdrRaw();
const char* getLdrContext();

// API untuk mendapatkan data sensor Cuaca (Rain)
int getRainRaw();
const char* getRainContext();

#endif
