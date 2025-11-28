#include "button.h"

static unsigned long lastPressTime = 0;
static bool lastState = HIGH;

void Button_Init(int pin) {
    pinMode(pin, INPUT_PULLUP);
}

v_btn_t Button_GetAction(int pin) {
    bool current = digitalRead(pin);

    // Not pressed
    if (current == HIGH) {
        lastState = HIGH;
        return BTN_NONE;
    }

    // Button pressed
    if (lastState == HIGH && current == LOW) {
        lastPressTime = millis();
        lastState = LOW;
        return BTN_CLICK;
    }

    // Hold detection (optional)
    if (current == LOW && (millis() - lastPressTime) > 800) {
        return BTN_HOLD;
    }

    return BTN_NONE;
}
