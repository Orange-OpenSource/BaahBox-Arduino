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

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h> // Hardware-specific library for ST7789 display
#include <SPI.h>
#include "Display/displayBase.hpp"

// Reverse TFT front buttons: D0 is active LOW (pull-up), D1/D2 are active HIGH (pull-down)
#define TFT_BUTTON_A 0
#define TFT_BUTTON_B 1
#define TFT_BUTTON_C 2

#define SCREEN_W 240
#define SCREEN_H 135
#define GRAPH_W2 118    // width of one graph when 2 sensors are displayed
#define GRAPH_W1 238    // width of the graph when 1 sensor is displayed
#define FRAME_DIVIDER 1 // SPI is fast: dynamic screens are pushed every tick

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
  bool batteryGaugeFound = false;
  void drawCurve(int type, int channel, int offsetX, uint16_t color);
};

#endif /* display_hpp */
