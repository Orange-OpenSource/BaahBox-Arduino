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
#include <Wire.h>

#define GRAPH_OFFSET 64 // x of the second graph in 2-sensor view

extern BBConfigClass config;

BBDisplay::BBDisplay()
    : BBDisplayBase(GRAPH_W2, GRAPH_W1, FRAME_DIVIDER), oled(OLED_WIDTH, OLED_HEIGHT, &WIRE)
{
}

void BBDisplay::initHardware(void)
{
    Serial.println("OLED FeatherWing init");
    oled.begin(SSD1306_SWITCHCAPVCC, 0x3C); // Address 0x3C for 128x32
    // SSD1306 supports fast mode: a full frame push drops from ~45 ms to ~12 ms
    WIRE.setClock(400000);
    oled.clearDisplay();
    oled.display();

    pinMode(BUTTON_A, INPUT_PULLUP);
    pinMode(BUTTON_B, INPUT_PULLUP);
    pinMode(BUTTON_C, INPUT_PULLUP);
}

void BBDisplay::readButtons(int &a, int &b, int &c)
{
    // FeatherWing buttons are active LOW
    a = digitalRead(BUTTON_A) == LOW;
    b = digitalRead(BUTTON_B) == LOW;
    c = digitalRead(BUTTON_C) == LOW;
}

void BBDisplay::clear(void)
{
    oled.clearDisplay();
}

void BBDisplay::push(void)
{
    oled.display();
}

void BBDisplay::drawBanner(void)
{
    oled.setTextSize(2);
    oled.setTextColor(WHITE);
    oled.setCursor(10, 1);
    oled.println(APPLICATION_NAME);
    oled.setTextSize(1);
    oled.setCursor(10, 24);
    oled.println(config.copyright);
}

void BBDisplay::drawCurve(int type, int channel, int offsetX)
{
    int size = historySize(type);
    for (int index = 0; index < size; index++)
    {
        int posY = map(historyValue(type, channel, index), 0, 1023, 22, 0);
        oled.drawPixel(offsetX + index + 1, posY, WHITE);
    }
}

void BBDisplay::drawCurves(int type)
{
    const int captionY = 25;
    const int axisY = 23;
    oled.setTextSize(1);
    oled.setTextColor(WHITE);

    if (type == CURVES_BOTH)
    {
        oled.setCursor(5, captionY);
        oled.print(getTranslatedString(KEY_SENSOR));
        oled.print("1");
        oled.setCursor(GRAPH_OFFSET + 5, captionY);
        oled.print(getTranslatedString(KEY_SENSOR));
        oled.print("2");

        oled.drawFastVLine(0, 0, axisY + 1, WHITE);
        oled.drawFastHLine(0, axisY, GRAPH_OFFSET - 1, WHITE);
        oled.drawFastVLine(GRAPH_OFFSET, 0, axisY + 1, WHITE);
        oled.drawFastHLine(GRAPH_OFFSET, axisY, GRAPH_OFFSET - 1, WHITE);

        drawCurve(type, 0, 0);
        drawCurve(type, 1, GRAPH_OFFSET);
    }
    else
    {
        oled.setCursor(50, captionY);
        oled.print(getTranslatedString(KEY_SENSOR));
        oled.print(type);
        oled.drawFastVLine(0, 0, axisY + 1, WHITE);
        oled.drawFastHLine(0, axisY, OLED_WIDTH - 1, WHITE);
        drawCurve(type, 0, 0);
    }
}

void BBDisplay::drawJoystick(int up, int down, int left, int right)
{
    const char *blancs = "           ";
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(0, 0);

    oled.print(blancs);
    oled.print("   [");
    oled.print(up ? "*" : " ");
    oled.println("]");

    oled.print(" Joystick  [");
    oled.print(left ? "*" : " ");
    oled.print("]   [");
    oled.print(right ? "*" : " ");
    oled.println("]");

    oled.print(blancs);
    oled.print("   [");
    oled.print(down ? "*" : " ");
    oled.print("]");
}

void BBDisplay::drawSettings(void)
{
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(0, 0);
    oled.println(getTranslatedString(KEY_SETTINGS));
    oled.println("BTLE Name : ");
    oled.println(config.btleDeviceName);
    oled.print(getTranslatedString(KEY_VERSION));
    oled.println(VERSION_BBox);
}

void BBDisplay::drawBattery(void)
{
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(0, 0);
    oled.print(getTranslatedString(KEY_BATTERY));
    float vbat = getVbat();
    // map battery level between 3.7V and 4.2V to %
    int charge = constrain(map(vbat * 100, 370, 420, 0, 100), 0, 100);
    oled.print("Vbat = ");
    oled.print(vbat);
    oled.print("V (");
    oled.print(charge);
    oled.println("%)");
    oled.print("[");
    for (int i = 0; i <= 95; i += 12)
    {
        oled.print(i <= charge ? "*" : " ");
    }
    oled.println("]");
}

void BBDisplay::drawLicence(void)
{
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(0, 0);
    oled.println(getTranslatedString(KEY_LICENCE));
}
