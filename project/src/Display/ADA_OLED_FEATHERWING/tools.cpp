// ******************************************
// * Baah Box Arduino : Sensor BTLE gateway *
// ******************************************

// Copyright (C) 2017 – 2025 Orange SA

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program. If not, see <http://www.gnu.org/licenses/>.
#include <Arduino.h>
#include "display.hpp"

//*********************************************
//*
//*       getVbat
//*
//*********************************************
#if defined(PIN_VBAT) // nRF52840 Feather: dedicated VBAT pin, 3.6V internal reference
#define VBATPIN PIN_VBAT
#define VBAT_REF 3.6
#else // Feather M0: VBAT on A7 (shared with BUTTON_A / D9), 3.3V reference
#define VBATPIN A7
#define VBAT_REF 3.3
#endif

float getVbat(void)
{
  float measuredvbat = analogRead(VBATPIN);
  measuredvbat *= 2;        // divided by 2 on the board, multiply back
  measuredvbat *= VBAT_REF; // reference voltage
  measuredvbat /= 1024;     // 10-bit ADC

  solveButtonConflict();
  return measuredvbat;
}

void solveButtonConflict(void)
{
#if !defined(PIN_VBAT)
  // A7 and BUTTON_A share the same pin on the M0: restore the button input
  pinMode(BUTTON_A, OUTPUT);
  digitalWrite(BUTTON_A, HIGH);
  pinMode(BUTTON_A, INPUT_PULLUP);
#endif
}
