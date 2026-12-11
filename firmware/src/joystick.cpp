#include <Arduino.h>
#include "joystick.h"

// Debounce interval for all inputs
#ifndef JOY_DEBOUNCE_MS
#define JOY_DEBOUNCE_MS 30
#endif

// Hold RST this long to enter deep sleep (replaces the old power button)
#ifndef JOY_RST_LONG_MS
#define JOY_RST_LONG_MS 5000
#endif

typedef struct {
    int pin;
    joystick_event_t ev;
    bool raw_last;   // last raw reading
    bool stable;     // debounced state (true = pressed)
    unsigned long last_change;
} joy_input_t;

static joy_input_t inputs[] = {
    { JOY_UP_PIN,     JOY_UP,     true, true, 0 },
    { JOY_DOWN_PIN,   JOY_DOWN,   true, true, 0 },
    { JOY_LEFT_PIN,   JOY_LEFT,   true, true, 0 },
    { JOY_RIGHT_PIN,  JOY_RIGHT,  true, true, 0 },
    { JOY_CENTER_PIN, JOY_CENTER, true, true, 0 },
    { SET_BTN_PIN,    JOY_SET,    true, true, 0 },
};
static const int INPUT_COUNT = sizeof(inputs) / sizeof(inputs[0]);

// ─── RST state machine ──────────────────────────────────────────────
static bool rst_raw_last = true;
static bool rst_stable = true;
static unsigned long rst_last_change = 0;
static unsigned long rst_press_start = 0;
static bool rst_long_emitted = false;
static bool rst_ignore_active = false;
static unsigned long rst_ignore_until = 0;

// ─── Event queue ────────────────────────────────────────────────────
#define JOY_QUEUE_SIZE 16
static joystick_event_t queue[JOY_QUEUE_SIZE];
static int q_head = 0;
static int q_tail = 0;

static void q_push(joystick_event_t e) {
    int next = (q_tail + 1) % JOY_QUEUE_SIZE;
    if (next == q_head) return;  // queue full, drop
    queue[q_tail] = e;
    q_tail = next;
}

static void scan_inputs() {
    for (int i = 0; i < INPUT_COUNT; i++) {
        joy_input_t* in = &inputs[i];
        bool raw = (digitalRead(in->pin) == LOW);

        if (raw != in->raw_last) {
            in->raw_last = raw;
            in->last_change = millis();
        }

        if (millis() - in->last_change >= JOY_DEBOUNCE_MS) {
            if (raw != in->stable) {
                in->stable = raw;
                if (raw) {  // rising edge: pressed
                    q_push(in->ev);
                }
            }
        }
    }
}

static void scan_rst() {
    bool raw = (digitalRead(RST_BTN_PIN) == LOW);

    // While the device just woke from deep sleep the RST button is still
    // held low. Suppress interpreting that as a fresh press.
    if (rst_ignore_active && millis() < rst_ignore_until) {
        rst_raw_last = raw;
        rst_stable = raw;
        rst_last_change = millis();
        rst_press_start = millis();
        rst_long_emitted = false;
        return;
    }
    rst_ignore_active = false;

    if (raw != rst_raw_last) {
        rst_raw_last = raw;
        rst_last_change = millis();
    }

    if (millis() - rst_last_change < JOY_DEBOUNCE_MS) return;
    if (raw == rst_stable) {
        // Still held long enough → deep sleep
        if (rst_stable && !rst_long_emitted &&
            (millis() - rst_press_start >= JOY_RST_LONG_MS)) {
            rst_long_emitted = true;
            q_push(JOY_RST_LONG);
        }
        return;
    }

    rst_stable = raw;
    if (raw) {
        rst_press_start = millis();
        rst_long_emitted = false;
    } else {
        // Released: short press (cancel) unless a long press already fired
        if (!rst_long_emitted) {
            q_push(JOY_RST_SHORT);
        }
        rst_long_emitted = false;
    }
}

void joystick_init() {
    for (int i = 0; i < INPUT_COUNT; i++) {
        pinMode(inputs[i].pin, INPUT_PULLUP);
    }
    pinMode(RST_BTN_PIN, INPUT_PULLUP);
    q_head = 0;
    q_tail = 0;
}

void joystick_loop() {
    scan_inputs();
    scan_rst();
}

joystick_event_t joystick_poll() {
    if (q_head == q_tail) return JOY_NONE;
    joystick_event_t e = queue[q_head];
    q_head = (q_head + 1) % JOY_QUEUE_SIZE;
    return e;
}

void joystick_rst_ignore_until(unsigned long until_ms) {
    rst_ignore_until = until_ms;
    rst_ignore_active = true;
}