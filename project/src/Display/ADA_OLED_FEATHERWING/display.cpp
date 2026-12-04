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

int decalage = 64;
int cptDisplayBatt = 0;

extern BBConfigClass config;

BBDisplay::BBDisplay() : oled(OLED_WIDTH, OLED_HEIGHT, &WIRE)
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
    Serial.println("OLED FeatherWing init");
    oled.begin(SSD1306_SWITCHCAPVCC, 0x3C); // Address 0x3C for 128x32
    // SSD1306 supports fast mode: a full frame push drops from ~45 ms to ~12 ms
    WIRE.setClock(400000);

    oled.clearDisplay();
    oled.display();

    pinMode(BUTTON_A, INPUT_PULLUP);
    pinMode(BUTTON_B, INPUT_PULLUP);
    pinMode(BUTTON_C, INPUT_PULLUP);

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

    button_A_pressed = 0;
    button_B_pressed = 0;
    button_C_pressed = 0;
    buttonNotReleased = 0;

    scheduler = new BBScheduler(millis(), DISPLAY_DELAY);
}

//*********************************************
//*       Display banner
//*********************************************
void BBDisplay::DisplayBanner(void)
{
    oled.setTextSize(2);
    oled.setTextColor(WHITE);
    oled.setCursor(10, 1);
    oled.println(APPLICATION_NAME);
    oled.setTextSize(1);
    oled.setCursor(10, 24);
    oled.println(config.copyright);
}

//*********************************************
//*       isButtonPressed
//*       FeatherWing buttons are active LOW
//*********************************************
int BBDisplay::isButtonPressed(void)
{
    int button_A = (digitalRead(BUTTON_A) == LOW);
    int button_B = (digitalRead(BUTTON_B) == LOW);
    int button_C = (digitalRead(BUTTON_C) == LOW);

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
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    int PosLegende = 25;
    int x0 = 0;
    int y0 = 0;
    int x1 = 64;
    int y1 = 23;

    switch (type)
    {
    case 0:
        oled.setCursor(5, PosLegende);
        oled.print(getTranslatedString(KEY_SENSOR));
        oled.print("1");
        oled.setCursor(64 + 5, PosLegende);
        oled.print(getTranslatedString(KEY_SENSOR));
        oled.print("2");

        oled.drawLine(x0, y0, x0, y1, WHITE);
        oled.drawLine(x0, y1, x1 - 2, y1, WHITE);

        oled.drawLine(x0 + decalage, y0, x0 + decalage, y1, WHITE);
        oled.drawLine(x0 + decalage, y1, x1 + decalage - 2, y1, WHITE);
        break;
    case 1:
    case 2:
        x1 = 64 + decalage;
        oled.setCursor(50, PosLegende);
        oled.print(getTranslatedString(KEY_SENSOR));
        oled.print(type);
        oled.drawLine(x0, y0, x0, y1, WHITE);
        oled.drawLine(x0, y1, x1 - 2, y1, WHITE);
        break;
    }
}

//*********************************************
//*       sampleSensors
//*       Called on every tick so the curve speed does not depend on the push rate
//*********************************************
void BBDisplay::sampleSensors(int type)
{
    genericSensor.getAnalogInputs(&capteur1, &capteur2);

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
        break;
    case 1:
        tblCapteur[idxTblCapteur] = capteur1;
        break;
    case 2:
        tblCapteur[idxTblCapteur] = capteur2;
        break;
    }
    idxTblCapteur++;
}

//*********************************************
//*       capteurs
//*********************************************
void BBDisplay::capteurs(int type)
{
    displayAxes(type);
    switch (type)
    {
    case 0:
        displayAnalogInputs(0, type);
        displayAnalogInputs(1, type);
        break;
    case 1:
        displayAnalogInputs(0, type);
        break;
    case 2:
        displayAnalogInputs(1, type);
        break;
    }
}

//*********************************************
//*       displayAnalogInputs
//*********************************************
void BBDisplay::displayAnalogInputs(int channel, int type)
{
    int size = (type == 0) ? GRAPH_W2 : GRAPH_W1;
    int offsetX = (type == 0 && channel == 1) ? decalage : 0;
    int *values = (type == 0) ? (channel == 0 ? tblCapteur1 : tblCapteur2) : tblCapteur;

    for (int index = 0; index < size; index++)
    {
        int posY = map(values[index], 0, 1023, 22, 0);
        oled.drawPixel(offsetX + index + 1, posY, WHITE);
    }
}

//*********************************************
//*       refreshDisplay
//*       Push the buffer over I2C only when it has changed
//*********************************************
void BBDisplay::refreshDisplay()
{
    if (dirty)
    {
        oled.display();
        dirty = false;
    }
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

    const char *blancs = "           ";
    const char *titre = " Joystick  ";

    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(0, 0);

    oled.print(blancs);
    oled.print("   [");
    oled.print(btHaut == 0 ? "*" : " ");
    oled.println("]");

    oled.print(titre);
    oled.print("[");
    oled.print(btGauche == 0 ? "*" : " ");
    oled.print("]   [");
    oled.print(btDroit == 0 ? "*" : " ");
    oled.println("]");

    oled.print(blancs);
    oled.print("   [");
    oled.print(btBas == 0 ? "*" : " ");
    oled.print("]");
}

//*********************************************
//*       displayConfig
//*********************************************
void BBDisplay::displayConfig()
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

//*********************************************
//*       displayBattery
//*********************************************
void BBDisplay::displayBattery()
{
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(0, 0);
    oled.print(getTranslatedString(KEY_BATTERY));
    float tmp = getVbat();
    // map battery level between 3.7V and 4.2V to %
    int charge = constrain(map(tmp * 100, 370, 420, 0, 100), 0, 100);
    oled.print("Vbat = ");
    oled.print(tmp);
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

//*********************************************
//*       displayLicences
//*********************************************
void BBDisplay::displayLicences()
{
    oled.setTextSize(1);
    oled.setTextColor(WHITE);
    oled.setCursor(0, 0);
    oled.println(getTranslatedString(KEY_LICENCE));
}

//*********************************************
//*       update
//*       Static screens are drawn and pushed once.
//*       Dynamic screens are sampled every tick but drawn/pushed every FRAME_DIVIDER ticks.
//*********************************************
void BBDisplay::update(void)
{
    bool frameDue = false;
    if (++cptRefresh >= FRAME_DIVIDER)
    {
        cptRefresh = 0;
        frameDue = true;
    }

    switch (displayMode)
    {
    case 0:
    case 30:
    case 32:
    case 36:
        // static screen already displayed
        break;
    case 1:
        oled.clearDisplay();
        DisplayBanner();
        dirty = true;
        displayMode = 0;
        break;
    case 20:
    case 22:
    case 24:
        idxTblCapteur = 0;
        displayMode++;
        break;
    case 21:
    case 23:
    case 25:
    {
        int type = (displayMode - 21) / 2; // 21 -> 0 (2 inputs), 23 -> 1, 25 -> 2
        sampleSensors(type);
        if (frameDue)
        {
            oled.clearDisplay();
            capteurs(type);
            dirty = true;
        }
        break;
    }
    case 26:
        displayMode = 27;
        break;
    case 27:
        if (frameDue)
        {
            oled.clearDisplay();
            joystick(); // 4 digital inputs
            dirty = true;
        }
        break;
    case 31:
        oled.clearDisplay();
        displayConfig();
        dirty = true;
        displayMode = 32;
        break;
    case 33:
        oled.clearDisplay();
        displayBattery();
        dirty = true;
        cptDisplayBatt = 0;
        displayMode = 34;
        break;
    case 34:
        if (cptDisplayBatt++ > 50)
        {
            oled.clearDisplay();
            displayBattery();
            dirty = true;
            cptDisplayBatt = 0;
        }
        break;
    case 35:
        oled.clearDisplay();
        displayLicences();
        dirty = true;
        displayMode = 36;
        break;
    default:
        Serial.println("Unknown display mode");
        displayMode = 0;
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
