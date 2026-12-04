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

#ifndef __DISPLAY_HPP
#define __DISPLAY_HPP

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Display/displayBase.hpp"

#include "tools.hpp"

#if defined(ESP8266)
#define BUTTON_A 0
#define BUTTON_B 16
#define BUTTON_C 2
#define LED 0

#elif defined(ESP32)
#define BUTTON_A 15
#define BUTTON_B 32
#define BUTTON_C 14
#define LED 13
#elif defined(ARDUINO_STM32F2_FEATHER)
#define BUTTON_A PA15
#define BUTTON_B PC7
#define BUTTON_C PC5
#define LED PB5
#elif defined(TEENSYDUINO)
#define BUTTON_A 4
#define BUTTON_B 3
#define BUTTON_C 8
#define LED 13
#elif defined(ARDUINO_FEATHER52)
#define BUTTON_A 31
#define BUTTON_B 30
#define BUTTON_C 27
#define LED 17
#else // 32u4, M0, M4, and 328p
#define BUTTON_A 9
#define BUTTON_B 6
#define BUTTON_C 5
#define LED 13
#endif

#define WIRE Wire
#define OLED_WIDTH 128
#define OLED_HEIGHT 32
#define GRAPH_W2 62     // width of one graph when 2 sensors are displayed
#define GRAPH_W1 126    // width of the graph when 1 sensor is displayed
#define FRAME_DIVIDER 6 // I2C is slow: dynamic screens are pushed every 6 ticks

class BBDisplay : public BBDisplayBase
{
public:
  BBDisplay(void);

protected:
  void initHardware(void) override;
  void readButtons(int &a, int &b, int &c) override;
  void clear(void) override;
  void push(void) override;
  void drawBanner(void) override;
  void drawCurves(int type) override;
  void drawJoystick(int up, int down, int left, int right) override;
  void drawSettings(void) override;
  void drawBattery(void) override;
  void drawLicence(void) override;

private:
  Adafruit_SSD1306 oled;
  void drawCurve(int type, int channel, int offsetX);
};

#endif /* display_hpp */
