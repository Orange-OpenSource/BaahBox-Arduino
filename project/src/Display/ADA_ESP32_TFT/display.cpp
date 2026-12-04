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

Adafruit_MAX17048 lipo;
int decalage = 120;
int cptDisplayBatt = 0;

extern BBConfigClass config;
Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);
// Off-screen RGB565 framebuffer (240*135*2 = ~64 KB): everything is drawn here, then pushed in one SPI transfer
GFXcanvas16 canvas(SCREEN_W, SCREEN_H);

BBDisplay::BBDisplay()
{
}

BBDisplay::~BBDisplay()
{
}

//*********************************************
//*       Init
//*********************************************
void BBDisplay::init(void)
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

    for (int index = 0; index < GRAPH_W2; index++)
    {
        tblCapteur1[index] = 0;
        tblCapteur2[index] = 0;
    }
    for (int index = 0; index < GRAPH_W1; index++)
    {
        tblCapteur[index] = 0;
    }
    idxTblCapteur = 0;

    displayMode = 1;

    pinMode(TFT_BUTTON_A, INPUT_PULLUP);
    pinMode(TFT_BUTTON_B, INPUT_PULLDOWN);
    pinMode(TFT_BUTTON_C, INPUT_PULLDOWN);

    button_A_pressed = 0;
    button_B_pressed = 0;
    button_C_pressed = 0;
    buttonNotReleased = 0;

    scheduler = new BBScheduler(millis(), DISPLAY_DELAY);
}

//*********************************************
//*       clearDisplay / refreshDisplay
//*       (same semantic as Adafruit_SSD1306)
//*********************************************
void BBDisplay::clearDisplay(void)
{
    canvas.fillScreen(ST77XX_BLACK);
}

void BBDisplay::refreshDisplay(void)
{
    tft.drawRGBBitmap(0, 0, canvas.getBuffer(), SCREEN_W, SCREEN_H);
}

//*********************************************
//*       Display banner
//*********************************************
void BBDisplay::DisplayBanner(void)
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

//*********************************************
//*       isButtonPressed
//*********************************************
int BBDisplay::isButtonPressed(void)
{
    int button_A = (digitalRead(TFT_BUTTON_A) == LOW);
    int button_B = (digitalRead(TFT_BUTTON_B) == HIGH);
    int button_C = (digitalRead(TFT_BUTTON_C) == HIGH);

    if (button_A != button_A_pressed)
    {
        button_A_pressed = button_A;
        Serial.println(button_A ? "Button A pressed" : "Button A released");
    }
    if (button_B != button_B_pressed)
    {
        button_B_pressed = button_B;
        Serial.println(button_B ? "Button B pressed" : "Button B released");
    }
    if (button_C != button_C_pressed)
    {
        button_C_pressed = button_C;
        Serial.println(button_C ? "Button C pressed" : "Button C released");
    }

    return (button_A_pressed || button_B_pressed || button_C_pressed) ? 1 : 0;
}

//*********************************************
//*       displayAxes
//*********************************************
void BBDisplay::displayAxes(int type)
{
    // type => 0 : 2 sensors, 1 : sensor 1 only, 2 : sensor 2 only
    canvas.setTextSize(2);
    int x0 = 0;
    int x1 = GRAPH_W2 + 1;

    switch (type)
    {
    case 0:
        canvas.setTextColor(COLOR_SENSOR1);
        canvas.setCursor(5, CAPTION_Y);
        canvas.print(getTranslatedString(KEY_SENSOR));
        canvas.print("1");
        canvas.setTextColor(COLOR_SENSOR2);
        canvas.setCursor(decalage + 5, CAPTION_Y);
        canvas.print(getTranslatedString(KEY_SENSOR));
        canvas.print("2");

        canvas.drawFastVLine(x0, GRAPH_TOP, GRAPH_BOTTOM - GRAPH_TOP, COLOR_AXES);
        canvas.drawFastHLine(x0, GRAPH_BOTTOM, x1 - x0, COLOR_AXES);
        canvas.drawFastVLine(x0 + decalage, GRAPH_TOP, GRAPH_BOTTOM - GRAPH_TOP, COLOR_AXES);
        canvas.drawFastHLine(x0 + decalage, GRAPH_BOTTOM, x1 - x0, COLOR_AXES);
        break;
    case 1:
    case 2:
        canvas.setTextColor(type == 1 ? COLOR_SENSOR1 : COLOR_SENSOR2);
        canvas.setCursor(80, CAPTION_Y);
        canvas.print(getTranslatedString(KEY_SENSOR));
        canvas.print(type);
        canvas.drawFastVLine(x0, GRAPH_TOP, GRAPH_BOTTOM - GRAPH_TOP, COLOR_AXES);
        canvas.drawFastHLine(x0, GRAPH_BOTTOM, SCREEN_W - x0, COLOR_AXES);
        break;
    }
}

//*********************************************
//*       capteurs
//*********************************************
void BBDisplay::capteurs(int type)
{
    genericSensor.getAnalogInputs(&capteur1, &capteur2);
    displayAxes(type);

    // wrap before writing to stay inside the buffers
    int size = (type == 0) ? GRAPH_W2 : GRAPH_W1;
    if (idxTblCapteur >= size)
    {
        idxTblCapteur = 0;
    }

    switch (type)
    {
    case 0:
        tblCapteur1[idxTblCapteur] = capteur1;
        tblCapteur2[idxTblCapteur] = capteur2;
        displayAnalogInputs(0, type);
        displayAnalogInputs(1, type);
        break;
    case 1:
        tblCapteur[idxTblCapteur] = capteur1;
        displayAnalogInputs(0, type);
        break;
    case 2:
        tblCapteur[idxTblCapteur] = capteur2;
        displayAnalogInputs(1, type);
        break;
    }
    idxTblCapteur++;
}

//*********************************************
//*       displayAnalogInputs
//*********************************************
void BBDisplay::displayAnalogInputs(int channel, int type)
{
    uint16_t color = (channel == 0) ? COLOR_SENSOR1 : COLOR_SENSOR2;
    int offsetX = (type == 0 && channel == 1) ? decalage : 0;
    int size = (type == 0) ? GRAPH_W2 : GRAPH_W1;
    int *values = (type == 0) ? (channel == 0 ? tblCapteur1 : tblCapteur2) : tblCapteur;

    int prevY = -1;
    for (int index = 0; index < size; index++)
    {
        int value = constrain(values[index], 0, 1023);
        int posY = map(value, 0, 1023, GRAPH_BOTTOM - 1, GRAPH_TOP);
        int posX = offsetX + index + 1;
        // join consecutive samples to get a continuous curve
        if (prevY >= 0 && index != idxTblCapteur)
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
    canvas.drawFastVLine(offsetX + idxTblCapteur + 1, GRAPH_TOP, GRAPH_BOTTOM - GRAPH_TOP, 0x4208);
}

//*********************************************
//*       joystick
//*********************************************
void BBDisplay::joystick()
{
    int btGauche = digitalRead(config.digitalInput[1]);
    int btDroit = digitalRead(config.digitalInput[0]);
    int btBas = digitalRead(config.digitalInput[2]);
    int btHaut = digitalRead(config.digitalInput[3]);

    canvas.setTextSize(2);
    canvas.setTextColor(ST77XX_WHITE);
    canvas.setCursor(5, 60);
    canvas.print("Joystick");

    // cross of 4 squares, filled when the input is active (LOW)
    const int size = 30;
    const int cx = 170;
    const int cy = 67;
    struct
    {
        int x, y, state;
    } keys[4] = {
        {cx - size / 2, cy - size / 2 - size - 4, btHaut},
        {cx - size / 2 - size - 4, cy - size / 2, btGauche},
        {cx + size / 2 + 4, cy - size / 2, btDroit},
        {cx - size / 2, cy + size / 2 + 4, btBas},
    };
    for (int i = 0; i < 4; i++)
    {
        if (keys[i].state == 0)
        {
            canvas.fillRect(keys[i].x, keys[i].y, size, size, ST77XX_GREEN);
        }
        canvas.drawRect(keys[i].x, keys[i].y, size, size, ST77XX_WHITE);
    }
}

//*********************************************
//*       displayConfig
//*********************************************
void BBDisplay::displayConfig()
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

//*********************************************
//*       displayBattery
//*********************************************
void BBDisplay::displayBattery()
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

//*********************************************
//*       displayLicences
//*********************************************
void BBDisplay::displayLicences()
{
    canvas.setTextSize(2);
    canvas.setTextColor(ST77XX_WHITE);
    canvas.setCursor(0, 20);
    canvas.println(getTranslatedString(KEY_LICENCE));
}

//*********************************************
//*       update
//*       Same state machine as ADA_OLED_FEATHERWING
//*********************************************
void BBDisplay::update(void)
{
    switch (displayMode)
    {
    case 0:
    case 30:
    case 32:
    case 36:
        // static screen already displayed
        return;
    case 1:
        clearDisplay();
        DisplayBanner();
        displayMode = 0;
        break;
    case 20:
        idxTblCapteur = 0;
        displayMode = 21;
        return;
    case 21:
        clearDisplay();
        capteurs(0); // 2 analog inputs
        break;
    case 22:
        idxTblCapteur = 0;
        displayMode = 23;
        return;
    case 23:
        clearDisplay();
        capteurs(1); // first analog input
        break;
    case 24:
        idxTblCapteur = 0;
        displayMode = 25;
        return;
    case 25:
        clearDisplay();
        capteurs(2); // second analog input
        break;
    case 26:
        displayMode = 27;
        return;
    case 27:
        clearDisplay();
        joystick(); // 4 digital inputs
        break;
    case 31:
        clearDisplay();
        displayConfig();
        displayMode = 32;
        break;
    case 33:
        clearDisplay();
        displayBattery();
        cptDisplayBatt = 0;
        displayMode = 34;
        break;
    case 34:
        if (cptDisplayBatt++ <= 50)
        {
            return;
        }
        clearDisplay();
        displayBattery();
        cptDisplayBatt = 0;
        break;
    case 35:
        clearDisplay();
        displayLicences();
        displayMode = 36;
        break;
    default:
        Serial.println("Unknown display mode");
        displayMode = 0;
        return;
    }
    refreshDisplay();
}

//*********************************************
//*       checkButtons
//*********************************************
void BBDisplay::checkButtons(void)
{
    int buttonPressed = isButtonPressed();

    if (buttonPressed == 0)
    {
        buttonNotReleased = 0;
        return;
    }
    if (buttonNotReleased != 0)
    {
        return;
    }
    buttonNotReleased = 1;

    if (button_A_pressed == 1)
    {
        displayMode = 1;
        Serial.println("Banner screen");
    }
    if (button_B_pressed == 1)
    {
        switch (displayMode)
        {
        case 21: // Display capteur 1 curve
            displayMode = 22;
            break;
        case 23: // Display capteur 2 curve
            displayMode = 24;
            break;
        case 25: // Display joystick
            displayMode = 26;
            break;
        default: // Display 2 capteurs curves
            displayMode = 20;
        }
    }
    if (button_C_pressed == 1)
    {
        switch (displayMode)
        {
        case 31: // nothing to do
        case 33:
        case 35:
            break;
        case 32: // display 2nd screen (Battery)
            displayMode = 33;
            break;
        case 34: // display 3rd screen (Licences)
            displayMode = 35;
            break;
        case 36: // back to 1st screen (Parameters)
            displayMode = 31;
            break;
        default: // first press of C button
            displayMode = 31;
            break;
        }
    }
}

//*********************************************
//*       getTranslatedString
//*********************************************
const char *BBDisplay::getTranslatedString(int key)
{
    String language = config.language;
    if (language.equals("FR"))
    {
        return FR_Strings[key];
    }
    else if (language.equals("ES"))
    {
        return ES_Strings[key];
    }
    return EN_Strings[key];
}
