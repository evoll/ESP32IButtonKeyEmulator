#ifndef JOYSTICK_H
#define JOYSTICK_H

#include <Arduino.h>

// GPIO pins of the 5D Rocker joystick + SET/RST buttons (active LOW, pull-up).
// Overridable via PlatformIO build flags.
#ifndef JOY_UP_PIN
#define JOY_UP_PIN 1
#endif
#ifndef JOY_DOWN_PIN
#define JOY_DOWN_PIN 6
#endif
#ifndef JOY_LEFT_PIN
#define JOY_LEFT_PIN 7
#endif
#ifndef JOY_RIGHT_PIN
#define JOY_RIGHT_PIN 8
#endif
#ifndef JOY_CENTER_PIN
#define JOY_CENTER_PIN 9
#endif
#ifndef SET_BTN_PIN
#define SET_BTN_PIN 16
#endif
#ifndef RST_BTN_PIN
#define RST_BTN_PIN 21
#endif

typedef enum {
    JOY_NONE = 0,
    JOY_UP,
    JOY_DOWN,
    JOY_LEFT,
    JOY_RIGHT,
    JOY_CENTER,
    JOY_SET,
    JOY_RST_SHORT,
    JOY_RST_LONG,
} joystick_event_t;

void joystick_init();
void joystick_loop();
joystick_event_t joystick_poll();
void joystick_rst_ignore_until(unsigned long until_ms);

#endif