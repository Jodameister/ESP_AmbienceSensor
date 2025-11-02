#pragma once

#include <Arduino.h>
#include "bsec.h"

extern Bsec iaqSensor;

void bme680Setup();
uint8_t homekitIAQ(int score);
void checkIaqSensorStatus();
void errLeds();
