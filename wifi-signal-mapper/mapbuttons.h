#ifndef MAPBUTTONS_H
#define MAPBUTTONS_H

#pragma once

#include <Arduino.h>

// Button hardware configuration
#define PIN_BUTTON_A 4    // NEXT / CYCLE (Active LOW, INPUT_PULLUP)
#define PIN_BUTTON_B 5    // SELECT / SAVE / CLEAR (Active LOW, INPUT_PULLUP)

#define DEBOUNCE_MS      40   // Minimum time in ms to debounce switch bounces
#define LONG_PRESS_MS    700  // Minimum hold time in ms for a long-press event

enum ButtonEvent {
    BTN_EVENT_NONE = 0,
    BTN_A_SHORT,
    BTN_A_LONG,
    BTN_B_SHORT,
    BTN_B_LONG
};

class ButtonDebouncer {
private:
    uint8_t pin;
    bool lastSteadyState;
    bool lastFlickerableState;
    unsigned long lastDebounceTime;
    unsigned long pressStartTime;
    bool longPressTriggered;

public:
    explicit ButtonDebouncer(uint8_t gpioPin);
    void begin();
    uint8_t update();
};

class ButtonManager {
private:
    ButtonDebouncer btnA;
    ButtonDebouncer btnB;

public:
    ButtonManager();
    void begin();
    ButtonEvent checkEvents();
};

#endif // MAPBUTTONS_H
