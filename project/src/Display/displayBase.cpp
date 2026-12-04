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

#include "Display/displayBase.hpp"

extern BBConfigClass config;
extern genericSensorClass genericSensor;

BBDisplayBase::BBDisplayBase(int halfWidth, int fullWidth, int frameDivider)
    : halfWidth(halfWidth), fullWidth(fullWidth), frameDivider(frameDivider)
{
    history1 = new int[halfWidth];
    history2 = new int[halfWidth];
    history = new int[fullWidth];
    scheduler = nullptr;
}

BBDisplayBase::~BBDisplayBase()
{
    delete[] history1;
    delete[] history2;
    delete[] history;
    delete scheduler;
}

void BBDisplayBase::init(void)
{
    initHardware();
    for (int i = 0; i < halfWidth; i++)
    {
        history1[i] = 0;
        history2[i] = 0;
    }
    for (int i = 0; i < fullWidth; i++)
    {
        history[i] = 0;
    }
    idxHistory = 0;
    displayMode = MODE_BANNER;
    scheduler = new BBScheduler(millis(), DISPLAY_DELAY);
}

//*********************************************
//*       Buttons
//*********************************************
void BBDisplayBase::logButton(const char *name, int &state, int pressed)
{
    if (pressed != state)
    {
        state = pressed;
        Serial.print("Button ");
        Serial.print(name);
        Serial.println(pressed ? " pressed" : " released");
    }
}

void BBDisplayBase::checkButtons(void)
{
    int a, b, c;
    readButtons(a, b, c);
    logButton("A", buttonA, a);
    logButton("B", buttonB, b);
    logButton("C", buttonC, c);

    if (!buttonA && !buttonB && !buttonC)
    {
        buttonNotReleased = 0;
        return;
    }
    if (buttonNotReleased)
    {
        return;
    }
    buttonNotReleased = 1;

    if (buttonA)
    {
        displayMode = MODE_BANNER;
    }
    if (buttonB)
    {
        switch (displayMode)
        {
        case MODE_CURVES_2:
            displayMode = MODE_CURVE_1_INIT;
            break;
        case MODE_CURVE_1:
            displayMode = MODE_CURVE_2_INIT;
            break;
        case MODE_CURVE_2:
            displayMode = MODE_JOYSTICK_INIT;
            break;
        default:
            displayMode = MODE_CURVES_2_INIT;
        }
    }
    if (buttonC)
    {
        switch (displayMode)
        {
        case MODE_SETTINGS: // transition in progress
        case MODE_BATTERY:
        case MODE_LICENCE:
            break;
        case MODE_SETTINGS_SHOWN:
            displayMode = MODE_BATTERY;
            break;
        case MODE_BATTERY_SHOWN:
            displayMode = MODE_LICENCE;
            break;
        default: // first press, or back from licence
            displayMode = MODE_SETTINGS;
        }
    }
}

//*********************************************
//*       Sensor history
//*********************************************
void BBDisplayBase::sampleSensors(int type)
{
    int value1, value2;
    genericSensor.getAnalogInputs(&value1, &value2);

    // wrap before writing to stay inside the buffers
    if (idxHistory >= historySize(type))
    {
        idxHistory = 0;
    }
    switch (type)
    {
    case CURVES_BOTH:
        history1[idxHistory] = value1;
        history2[idxHistory] = value2;
        break;
    case CURVE_SENSOR_1:
        history[idxHistory] = value1;
        break;
    case CURVE_SENSOR_2:
        history[idxHistory] = value2;
        break;
    }
    idxHistory++;
}

int BBDisplayBase::historyValue(int type, int channel, int index) const
{
    if (type == CURVES_BOTH)
    {
        return (channel == 0) ? history1[index] : history2[index];
    }
    return history[index];
}

void BBDisplayBase::resetHistory(void)
{
    idxHistory = 0;
}

//*********************************************
//*       update
//*       Static screens: drawn and pushed once.
//*       Dynamic screens: sampled every tick, drawn and pushed every frameDivider ticks.
//*********************************************
void BBDisplayBase::update(void)
{
    bool frameDue = false;
    if (++cptFrame >= frameDivider)
    {
        cptFrame = 0;
        frameDue = true;
    }

    switch (displayMode)
    {
    case MODE_IDLE:
    case MODE_SETTINGS_SHOWN:
    case MODE_LICENCE_SHOWN:
        break;
    case MODE_BANNER:
        clear();
        drawBanner();
        dirty = true;
        displayMode = MODE_IDLE;
        break;
    case MODE_CURVES_2_INIT:
    case MODE_CURVE_1_INIT:
    case MODE_CURVE_2_INIT:
        resetHistory();
        displayMode++;
        break;
    case MODE_CURVES_2:
    case MODE_CURVE_1:
    case MODE_CURVE_2:
    {
        int type = (displayMode - MODE_CURVES_2) / 2; // 21 -> 0, 23 -> 1, 25 -> 2
        sampleSensors(type);
        if (frameDue)
        {
            clear();
            drawCurves(type);
            dirty = true;
        }
        break;
    }
    case MODE_JOYSTICK_INIT:
        displayMode = MODE_JOYSTICK;
        break;
    case MODE_JOYSTICK:
        if (frameDue)
        {
            // inputs are active LOW
            int right = digitalRead(config.digitalInput[0]) == LOW;
            int left = digitalRead(config.digitalInput[1]) == LOW;
            int down = digitalRead(config.digitalInput[2]) == LOW;
            int up = digitalRead(config.digitalInput[3]) == LOW;
            clear();
            drawJoystick(up, down, left, right);
            dirty = true;
        }
        break;
    case MODE_SETTINGS:
        clear();
        drawSettings();
        dirty = true;
        displayMode = MODE_SETTINGS_SHOWN;
        break;
    case MODE_BATTERY:
        cptBattery = BATTERY_REFRESH_TICKS + 1; // force an immediate draw
        displayMode = MODE_BATTERY_SHOWN;
        // fall through
    case MODE_BATTERY_SHOWN:
        if (cptBattery++ > BATTERY_REFRESH_TICKS)
        {
            clear();
            drawBattery();
            dirty = true;
            cptBattery = 0;
        }
        break;
    case MODE_LICENCE:
        clear();
        drawLicence();
        dirty = true;
        displayMode = MODE_LICENCE_SHOWN;
        break;
    default:
        Serial.println("Unknown display mode");
        displayMode = MODE_IDLE;
    }

    if (dirty)
    {
        push();
        dirty = false;
    }
}

//*********************************************
//*       getTranslatedString
//*********************************************
const char *BBDisplayBase::getTranslatedString(int key)
{
    if (config.language.equals("FR"))
    {
        return FR_Strings[key];
    }
    if (config.language.equals("ES"))
    {
        return ES_Strings[key];
    }
    return EN_Strings[key];
}
