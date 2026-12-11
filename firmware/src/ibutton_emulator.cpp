#include "ibutton_emulator.h"

#include <Arduino.h>

static int emu_pin = EMU_PIN;
static bool has_key = false;
static emu_key_t current_key = { PROTOCOL_UNKNOWN, {0}, 0 };

void emu_init(int gpio_pin) {
    emu_pin = gpio_pin;
    pinMode(emu_pin, INPUT_PULLUP);
}

void emu_set_key(const emu_key_t* key) {
    if (key == nullptr || key->id_length == 0 ||
        key->id_length > IBUTTON_ID_MAX_BYTES ||
        (key->protocol != PROTOCOL_DS1990A &&
         key->protocol != PROTOCOL_CYFRAL &&
         key->protocol != PROTOCOL_METAKOM)) {
        emu_clear_key();
        return;
    }
    current_key = *key;
    has_key = true;
}

void emu_clear_key() {
    current_key.protocol = PROTOCOL_UNKNOWN;
    memset(current_key.id, 0, IBUTTON_ID_MAX_BYTES);
    current_key.id_length = 0;
    has_key = false;
    pinMode(emu_pin, INPUT_PULLUP);
}

bool emu_has_key() {
    return has_key;
}

const emu_key_t* emu_get_key() {
    return &current_key;
}

static void emu_pull_low() {
    pinMode(emu_pin, OUTPUT);
    digitalWrite(emu_pin, LOW);
}

static void emu_release() {
    pinMode(emu_pin, INPUT_PULLUP);
}

static int emu_read_bit_ds() {
    unsigned long timeout = micros();
    while (digitalRead(emu_pin) == HIGH) {
        if (micros() - timeout > 300) return -1;
    }
    delayMicroseconds(15);
    int bit = (digitalRead(emu_pin) == HIGH) ? 1 : 0;
    timeout = micros();
    while (digitalRead(emu_pin) == LOW) {
        if (micros() - timeout > 300) return -1;
    }
    return bit;
}

static uint8_t emu_read_byte_ds() {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) {
        int bit = emu_read_bit_ds();
        if (bit < 0) return 0;
        if (bit) byte |= (1 << i);
    }
    return byte;
}

static void emu_write_bit_ds(int bit) {
    emu_pull_low();
    if (bit) {
        delayMicroseconds(5);
        emu_release();
        delayMicroseconds(60);
    } else {
        delayMicroseconds(60);
        emu_release();
        delayMicroseconds(5);
    }
}

static void emu_write_byte_ds(uint8_t byte) {
    for (int i = 0; i < 8; i++) {
        emu_write_bit_ds((byte >> i) & 1);
    }
}

static bool detect_reset_ds() {
    if (digitalRead(emu_pin) == HIGH) return false;

    unsigned long start = micros();
    while (digitalRead(emu_pin) == LOW) {
        if (micros() - start > 1000) return false;
    }

    unsigned long low_us = micros() - start - 1;
    return (low_us >= 400);
}

static bool detect_reset_cyfral() {
    if (digitalRead(emu_pin) == HIGH) return false;

    unsigned long start = micros();
    while (digitalRead(emu_pin) == LOW) {
        if (micros() - start > 2000) return false;
    }

    unsigned long low_us = micros() - start;
    return (low_us >= 300 && low_us <= 800);
}

static bool detect_reset_metakom() {
    if (digitalRead(emu_pin) == HIGH) return false;

    unsigned long start = micros();
    while (digitalRead(emu_pin) == LOW) {
        if (micros() - start > 2500) return false;
    }

    unsigned long low_us = micros() - start;
    return (low_us >= 800 && low_us <= 1800);
}

static void send_presence_ds() {
    emu_pull_low();
    delayMicroseconds(120);
    emu_release();
    delayMicroseconds(100);
}

static void emulate_ds1990a() {
    if (!detect_reset_ds()) return;

    send_presence_ds();

    uint8_t cmd = emu_read_byte_ds();
    if (cmd == 0x33) {
        for (int i = 0; i < 8; i++) {
            emu_write_byte_ds(current_key.id[i]);
        }
    }
    emu_release();
}

static void emulate_cyfral() {
    if (!detect_reset_cyfral()) return;

    delayMicroseconds(100);

    for (int byte_idx = 0; byte_idx < 8; byte_idx++) {
        for (int bit_idx = 0; bit_idx < 8; bit_idx++) {
            int bit = (current_key.id[byte_idx] >> bit_idx) & 1;

            emu_pull_low();
            delayMicroseconds(bit ? 30 : 60);
            emu_release();
            delayMicroseconds(bit ? 60 : 30);

            unsigned long timeout = micros();
            while (digitalRead(emu_pin) == HIGH) {
                if (micros() - timeout > 200) return;
            }
            delayMicroseconds(30);
            timeout = micros();
            while (digitalRead(emu_pin) == LOW) {
                if (micros() - timeout > 200) return;
            }
        }
    }
}

static void emulate_metakom() {
    if (!detect_reset_metakom()) return;

    delayMicroseconds(200);

    for (int byte_idx = 0; byte_idx < 4; byte_idx++) {
        for (int bit_idx = 0; bit_idx < 8; bit_idx++) {
            int bit = (current_key.id[byte_idx] >> bit_idx) & 1;

            emu_pull_low();
            delayMicroseconds(bit ? 60 : 120);
            emu_release();
            delayMicroseconds(bit ? 120 : 60);

            unsigned long timeout = micros();
            while (digitalRead(emu_pin) == HIGH) {
                if (micros() - timeout > 400) return;
            }
            delayMicroseconds(60);
            timeout = micros();
            while (digitalRead(emu_pin) == LOW) {
                if (micros() - timeout > 400) return;
            }
        }
    }
}

static uint8_t calc_crc8(const uint8_t* data, uint8_t len) {
    uint8_t crc = 0;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ 0x8C;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

void emu_task() {
    if (!has_key) return;

    int pin_state = digitalRead(emu_pin);

    if (current_key.protocol == PROTOCOL_DS1990A) {
        if (pin_state == LOW) {
            // The master owns the bus during the reset pulse; only observe it here.
            emulate_ds1990a();
        }
    } else if (current_key.protocol == PROTOCOL_CYFRAL) {
        if (pin_state == LOW) {
            emulate_cyfral();
        }
    } else if (current_key.protocol == PROTOCOL_METAKOM) {
        if (pin_state == LOW) {
            emulate_metakom();
        }
    }
}