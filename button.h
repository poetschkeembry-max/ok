#pragma once
#include <Arduino.h>

typedef enum {
    BTN_NONE = 0,
    BTN_CLICK,
    BTN_HOLD
} v_btn_t;

void Button_Init(int pin);
v_btn_t Button_GetAction(int pin);
