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

#ifndef DISPLAY_BASE_HPP
#define DISPLAY_BASE_HPP

#include <Arduino.h>
#include "Sensors/genericSensor.hpp"
#include "Config/BBConfig.hpp"
#include "Display/commonDisplay.hpp"

// Display modes (state machine shared by every display)
enum DisplayMode
{
    MODE_IDLE = 0,
    MODE_BANNER = 1,
    MODE_CURVES_2_INIT = 20,
    MODE_CURVES_2 = 21,
    MODE_CURVE_1_INIT = 22,
    MODE_CURVE_1 = 23,
    MODE_CURVE_2_INIT = 24,
    MODE_CURVE_2 = 25,
    MODE_JOYSTICK_INIT = 26,
    MODE_JOYSTICK = 27,
    MODE_SETTINGS = 31,
    MODE_SETTINGS_SHOWN = 32,
    MODE_BATTERY = 33,
    MODE_BATTERY_SHOWN = 34,
    MODE_LICENCE = 35,
    MODE_LICENCE_SHOWN = 36
};

// Curve types
#define CURVES_BOTH 0
#define CURVE_SENSOR_1 1
#define CURVE_SENSOR_2 2

#define BATTERY_REFRESH_TICKS 50

// Generic display: owns navigation, buttons, translations and sensor history.
// A concrete display only implements the hardware hooks below.
class BBDisplayBase
{
public:
    // halfWidth: samples per graph when 2 sensors are shown, fullWidth: samples when 1 sensor is shown
    BBDisplayBase(int halfWidth, int fullWidth, int frameDivider);
    virtual ~BBDisplayBase();

    void init(void);
    void checkButtons(void);
    void update(void);
    BBScheduler *scheduler;

protected:
    // --- hardware hooks ---
    virtual void initHardware(void) = 0;
    // fill a/b/c with 1 when the matching button is currently pressed
    virtual void readButtons(int &a, int &b, int &c) = 0;
    virtual void clear(void) = 0;
    virtual void push(void) = 0;
    virtual void drawBanner(void) = 0;
    virtual void drawCurves(int type) = 0;
    virtual void drawJoystick(int up, int down, int left, int right) = 0;
    virtual void drawSettings(void) = 0;
    virtual void drawBattery(void) = 0;
    virtual void drawLicence(void) = 0;

    // --- helpers for subclasses ---
    const char *getTranslatedString(int key);
    // sample of the history for a channel (0 or 1); the 2-sensor view uses one buffer per channel
    int historyValue(int type, int channel, int index) const;
    int historySize(int type) const { return (type == CURVES_BOTH) ? halfWidth : fullWidth; }
    int historyIndex(void) const { return idxHistory; }

    const int halfWidth;
    const int fullWidth;

private:
    const int frameDivider;
    int *history1; // channel 1, 2-sensor view
    int *history2; // channel 2, 2-sensor view
    int *history;  // single-sensor view
    int idxHistory = 0;

    int displayMode = MODE_BANNER;
    int buttonA = 0, buttonB = 0, buttonC = 0;
    int buttonNotReleased = 0;
    int cptFrame = 0;
    int cptBattery = 0;
    bool dirty = false;

    void sampleSensors(int type);
    void resetHistory(void);
    void logButton(const char *name, int &state, int pressed);
};

#endif
