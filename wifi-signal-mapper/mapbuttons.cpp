#include "mapbuttons.h"

ButtonDebouncer::ButtonDebouncer(uint8_t gpioPin)
    : pin(gpioPin),
      lastSteadyState(HIGH),
      lastFlickerableState(HIGH),
      lastDebounceTime(0),
      pressStartTime(0),
      longPressTriggered(false) {}

void ButtonDebouncer::begin() {
    pinMode(pin, INPUT_PULLUP);
    lastSteadyState = digitalRead(pin);
    lastFlickerableState = lastSteadyState;
    lastDebounceTime = 0;
    pressStartTime = 0;
    longPressTriggered = false;
}

uint8_t ButtonDebouncer::update() {
    uint8_t event = 0;
    int currentState = digitalRead(pin);
    unsigned long now = millis();

    // Check if state changed due to noise or press
    if (currentState != lastFlickerableState) {
        lastDebounceTime = now;
        lastFlickerableState = currentState;
    }

    // If state stayed stable longer than debounce window
    if ((now - lastDebounceTime) >= DEBOUNCE_MS) {
        if (currentState != lastSteadyState) {
            lastSteadyState = currentState;

            if (lastSteadyState == LOW) {
                // Button just pressed down
                pressStartTime = now;
                longPressTriggered = false;
            } else {
                // Button just released
                if (!longPressTriggered) {
                    if ((now - pressStartTime) >= DEBOUNCE_MS) {
                        event = 1; // Short press
                    }
                }
                longPressTriggered = false;
            }
        }
    }

    // Check for long press while still held down
    if (lastSteadyState == LOW && !longPressTriggered) {
        if ((now - pressStartTime) >= LONG_PRESS_MS) {
            longPressTriggered = true;
            event = 2; // Long press triggered as soon as threshold is met
        }
    }

    return event;
}

ButtonManager::ButtonManager()
    : btnA(PIN_BUTTON_A),
      btnB(PIN_BUTTON_B) {}

void ButtonManager::begin() {
    btnA.begin();
    btnB.begin();
}

ButtonEvent ButtonManager::checkEvents() {
    uint8_t evtA = btnA.update();
    if (evtA == 1) return BTN_A_SHORT;
    if (evtA == 2) return BTN_A_LONG;

    uint8_t evtB = btnB.update();
    if (evtB == 1) return BTN_B_SHORT;
    if (evtB == 2) return BTN_B_LONG;

    return BTN_EVENT_NONE;
}
