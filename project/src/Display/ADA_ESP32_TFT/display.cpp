// ******************************************
// * Baah Box Arduino : Sensor BTLE gateway *
// ******************************************

// Copyright (C) 2017 – 2026 Orange SA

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
#include <Adafruit_MAX1704X.h>

#define COLOR_SENSOR1 ST77XX_CYAN
#define COLOR_SENSOR2 ST77XX_MAGENTA
#define COLOR_AXES ST77XX_WHITE
#define GRAPH_TOP 2
#define GRAPH_BOTTOM 110 // y of the X axis
#define CAPTION_Y 117
#define GRAPH_OFFSET 120 // x of the second graph in 2-sensor view

Adafruit_MAX17048 lipo;

extern BBConfigClass config;
Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
// Off-screen RGB565 framebuffer (240*135*2 = ~64 KB): everything is drawn here, then pushed in one SPI transfer
GFXcanvas16 canvas(SCREEN_W, SCREEN_H);

BBDisplay::BBDisplay() : BBDisplayBase(GRAPH_W2, GRAPH_W1, FRAME_DIVIDER)
{
}

void BBDisplay::initHardware(void)
{
    Serial.println("ESP32S3 reverse TFT init");

    pinMode(TFT_BACKLITE, OUTPUT);
    digitalWrite(TFT_BACKLITE, HIGH);

    // TFT and I2C (MAX17048) share this power rail
    pinMode(TFT_I2C_POWER, OUTPUT);
    digitalWrite(TFT_I2C_POWER, HIGH);
    delay(10);

    tft.init(135, 240); // native ST7789 orientation is portrait 135x240
    tft.setRotation(3); // landscape, buttons on the left
    tft.fillScreen(ST77XX_BLACK);

    canvas.setTextWrap(false);
    canvas.setFont(); // built-in 6x8 font: cursor is the top-left corner, like on the OLED

    batteryGaugeFound = lipo.begin();
    if (!batteryGaugeFound)
    {
        Serial.println(F("MAX17048 not found (no battery?)"));
    }

    pinMode(TFT_BUTTON_A, INPUT_PULLUP);
    pinMode(TFT_BUTTON_B, INPUT_PULLDOWN);
    pinMode(TFT_BUTTON_C, INPUT_PULLDOWN);
}

void BBDisplay::readButtons(int &a, int &b, int &c)
{
    a = digitalRead(TFT_BUTTON_A) == LOW;
    b = digitalRead(TFT_BUTTON_B) == HIGH;
    c = digitalRead(TFT_BUTTON_C) == HIGH;
}

void BBDisplay::clear(void)
{
    canvas.fillScreen(ST77XX_BLACK);
}

void BBDisplay::push(void)
{
    tft.drawRGBBitmap(0, 0, canvas.getBuffer(), SCREEN_W, SCREEN_H);
}

void BBDisplay::drawBanner(void)
{
    canvas.setTextColor(ST77XX_ORANGE);
    canvas.setTextSize(4);
    canvas.setCursor(24, 30);
    canvas.println(APPLICATION_NAME);
    canvas.setTextColor(ST77XX_WHITE);
    canvas.setTextSize(2);
    canvas.setCursor(15, 95);
    canvas.println(config.copyright);
}

void BBDisplay::drawCurve(int type, int channel, int offsetX, uint16_t color)
{
    int size = historySize(type);
    int current = historyIndex();
    int prevY = -1;
    for (int index = 0; index < size; index++)
    {
        int value = constrain(historyValue(type, channel, index), 0, 1023);
        int posY = map(value, 0, 1023, GRAPH_BOTTOM - 1, GRAPH_TOP);
        int posX = offsetX + index + 1;
        // join consecutive samples, except across the write position
        if (prevY >= 0 && index != current)
        {
            canvas.drawLine(posX - 1, prevY, posX, posY, color);
        }
        else
        {
            canvas.drawPixel(posX, posY, color);
        }
        prevY = posY;
    }
    // current write position marker
    canvas.drawFastVLine(offsetX + current + 1, GRAPH_TOP, GRAPH_BOTTOM - GRAPH_TOP, 0x4208);
}

void BBDisplay::drawCurves(int type)
{
    canvas.setTextSize(2);
    if (type == CURVES_BOTH)
    {
        canvas.setTextColor(COLOR_SENSOR1);
        canvas.setCursor(5, CAPTION_Y);
        canvas.print(getTranslatedString(KEY_SENSOR));
        canvas.print("1");
        canvas.setTextColor(COLOR_SENSOR2);
        canvas.setCursor(GRAPH_OFFSET + 5, CAPTION_Y);
        canvas.print(getTranslatedString(KEY_SENSOR));
        canvas.print("2");

        canvas.drawFastVLine(0, GRAPH_TOP, GRAPH_BOTTOM - GRAPH_TOP, COLOR_AXES);
        canvas.drawFastHLine(0, GRAPH_BOTTOM, GRAPH_W2 + 1, COLOR_AXES);
        canvas.drawFastVLine(GRAPH_OFFSET, GRAPH_TOP, GRAPH_BOTTOM - GRAPH_TOP, COLOR_AXES);
        canvas.drawFastHLine(GRAPH_OFFSET, GRAPH_BOTTOM, GRAPH_W2 + 1, COLOR_AXES);

        drawCurve(type, 0, 0, COLOR_SENSOR1);
        drawCurve(type, 1, GRAPH_OFFSET, COLOR_SENSOR2);
    }
    else
    {
        uint16_t color = (type == CURVE_SENSOR_1) ? COLOR_SENSOR1 : COLOR_SENSOR2;
        canvas.setTextColor(color);
        canvas.setCursor(80, CAPTION_Y);
        canvas.print(getTranslatedString(KEY_SENSOR));
        canvas.print(type);
        canvas.drawFastVLine(0, GRAPH_TOP, GRAPH_BOTTOM - GRAPH_TOP, COLOR_AXES);
        canvas.drawFastHLine(0, GRAPH_BOTTOM, SCREEN_W, COLOR_AXES);
        drawCurve(type, 0, 0, color);
    }
}

void BBDisplay::drawJoystick(int up, int down, int left, int right)
{
    canvas.setTextSize(2);
    canvas.setTextColor(ST77XX_WHITE);
    canvas.setCursor(5, 60);
    canvas.print("Joystick");

    // cross of 4 squares, filled when the input is active
    const int size = 30;
    const int cx = 170;
    const int cy = 67;
    struct
    {
        int x, y, active;
    } keys[4] = {
        {cx - size / 2, cy - size / 2 - size - 4, up},
        {cx - size / 2 - size - 4, cy - size / 2, left},
        {cx + size / 2 + 4, cy - size / 2, right},
        {cx - size / 2, cy + size / 2 + 4, down},
    };
    for (int i = 0; i < 4; i++)
    {
        if (keys[i].active)
        {
            canvas.fillRect(keys[i].x, keys[i].y, size, size, ST77XX_GREEN);
        }
        canvas.drawRect(keys[i].x, keys[i].y, size, size, ST77XX_WHITE);
    }
}

void BBDisplay::drawSettings(void)
{
    canvas.setTextSize(2);
    canvas.setCursor(0, 5);
    canvas.setTextColor(ST77XX_ORANGE);
    canvas.println(getTranslatedString(KEY_SETTINGS));
    canvas.setTextColor(ST77XX_WHITE);
    canvas.println();
    canvas.println("BTLE Name : ");
    canvas.println(config.btleDeviceName);
    canvas.println();
    canvas.print(getTranslatedString(KEY_VERSION));
    canvas.println(VERSION_BBox);
}

void BBDisplay::drawBattery(void)
{
    canvas.setTextSize(2);
    canvas.setCursor(0, 5);
    canvas.setTextColor(ST77XX_ORANGE);
    canvas.println(getTranslatedString(KEY_BATTERY));
    canvas.setTextColor(ST77XX_WHITE);
    canvas.setCursor(0, 35);

    if (!batteryGaugeFound)
    {
        canvas.println("N/A");
        return;
    }

    float vbat = lipo.cellVoltage();
    int charge = constrain((int)lipo.cellPercent(), 0, 100);
    canvas.print("Vbat = ");
    canvas.print(vbat, 2);
    canvas.print("V (");
    canvas.print(charge);
    canvas.println("%)");

    uint16_t color = ST77XX_GREEN;
    if (charge < 20)
    {
        color = ST77XX_RED;
    }
    else if (charge < 50)
    {
        color = ST77XX_YELLOW;
    }
    const int x = 10, y = 70, w = 200, h = 40;
    canvas.drawRect(x, y, w, h, ST77XX_WHITE);
    canvas.fillRect(x + w, y + h / 4, 8, h / 2, ST77XX_WHITE); // battery terminal
    canvas.fillRect(x + 3, y + 3, (w - 6) * charge / 100, h - 6, color);
}

void BBDisplay::drawLicence(void)
{
    canvas.setTextSize(2);
    canvas.setTextColor(ST77XX_WHITE);
    canvas.setCursor(0, 20);
    canvas.println(getTranslatedString(KEY_LICENCE));
}
