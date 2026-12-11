#include "ibutton_reader.h"

#include <Arduino.h>
#include <OneWire.h>

#ifndef DS9092_PIN
#define DS9092_PIN 2
#endif

const char* protocol_to_string(key_protocol_t protocol) {
    switch (protocol) {
        case PROTOCOL_DS1990A: return "DS1990A";
        case PROTOCOL_CYFRAL:  return "Cyfral";
        case PROTOCOL_METAKOM: return "Metakom";
        default:               return "Unknown";
    }
}

static key_read_result_t last_result = { PROTOCOL_UNKNOWN, {0}, 0, false, 0, "" };
static key_read_result_t current_result = { PROTOCOL_UNKNOWN, {0}, 0, false, 0, "" };

static void format_id(const uint8_t* id, uint8_t len, char* out) {
    char* p = out;
    for (uint8_t i = 0; i < len; i++) {
        if (i > 0) *p++ = ':';
        p += sprintf(p, "%02X", id[i]);
    }
    *p = '\0';
}

static bool try_ds1990a(uint8_t* id_out) {
    OneWire ds(DS9092_PIN);

    if (!ds.reset()) {
        return false;
    }

    ds.write(0x33);

    for (int i = 0; i < 8; i++) {
        id_out[i] = ds.read();
    }

    if (id_out[0] != 0x01) {
        return false;
    }

    if (OneWire::crc8(id_out, 7) != id_out[7]) {
        return false;
    }

    return true;
}

static bool try_cyfral(uint8_t* id_out) {
    pinMode(DS9092_PIN, OUTPUT);
    digitalWrite(DS9092_PIN, LOW);
    delayMicroseconds(400);
    pinMode(DS9092_PIN, INPUT_PULLUP);
    delayMicroseconds(200);

    if (digitalRead(DS9092_PIN) == HIGH) {
        return false;
    }

    for (int byte_idx = 0; byte_idx < 8; byte_idx++) {
        id_out[byte_idx] = 0;
        for (int bit_idx = 0; bit_idx < 8; bit_idx++) {
            unsigned long timeout = micros();
            while (digitalRead(DS9092_PIN) == LOW) {
                if (micros() - timeout > 500) return false;
            }

            delayMicroseconds(40);

            if (digitalRead(DS9092_PIN) == HIGH) {
                id_out[byte_idx] |= (1 << bit_idx);
            }

            timeout = micros();
            while (digitalRead(DS9092_PIN) == HIGH) {
                if (micros() - timeout > 500) return false;
            }
        }
    }

    return true;
}

static bool try_metakom(uint8_t* id_out) {
    pinMode(DS9092_PIN, OUTPUT);
    digitalWrite(DS9092_PIN, LOW);
    delayMicroseconds(1000);
    pinMode(DS9092_PIN, INPUT_PULLUP);
    delayMicroseconds(300);

    if (digitalRead(DS9092_PIN) == HIGH) {
        return false;
    }

    for (int byte_idx = 0; byte_idx < 4; byte_idx++) {
        id_out[byte_idx] = 0;
        for (int bit_idx = 0; bit_idx < 8; bit_idx++) {
            unsigned long timeout = micros();
            while (digitalRead(DS9092_PIN) == LOW) {
                if (micros() - timeout > 1000) return false;
            }

            delayMicroseconds(80);

            if (digitalRead(DS9092_PIN) == HIGH) {
                id_out[byte_idx] |= (1 << bit_idx);
            }

            timeout = micros();
            while (digitalRead(DS9092_PIN) == HIGH) {
                if (micros() - timeout > 1000) return false;
            }
        }
    }

    return true;
}

key_read_result_t read_ibutton() {
    key_read_result_t result = { PROTOCOL_UNKNOWN, {0}, 0, false, 0, "" };

    if (try_ds1990a(result.id)) {
        result.protocol = PROTOCOL_DS1990A;
        result.id_length = 8;
        result.valid = true;
        result.timestamp = millis();
        format_id(result.id, result.id_length, result.id_str);
        return result;
    }

    uint8_t cyfral_buf[8] = {0};
    if (try_cyfral(cyfral_buf)) {
        result.protocol = PROTOCOL_CYFRAL;
        result.id_length = 8;
        result.valid = true;
        result.timestamp = millis();
        memcpy(result.id, cyfral_buf, 8);
        format_id(result.id, result.id_length, result.id_str);
        return result;
    }

    uint8_t metakom_buf[4] = {0};
    if (try_metakom(metakom_buf)) {
        result.protocol = PROTOCOL_METAKOM;
        result.id_length = 4;
        result.valid = true;
        result.timestamp = millis();
        memcpy(result.id, metakom_buf, 4);
        format_id(result.id, result.id_length, result.id_str);
        return result;
    }

    return result;
}

key_read_result_t ibutton_get_last_result() {
    return last_result;
}

key_read_result_t ibutton_get_current_result() {
    return current_result;
}

void ibutton_update() {
    // Limit active protocol probing to 20 Hz. Cyfral/Metakom detection emits
    // reset pulses on the bus; doing this every 5 ms from loop() is needless
    // bus activity and can disturb a key that is being presented.
    static uint32_t last_scan_ms = 0;
    const uint32_t now = millis();
    if (now - last_scan_ms < 50) return;
    last_scan_ms = now;
    current_result = read_ibutton();
    if (current_result.valid) {
        last_result = current_result;
    }
}

void ibutton_clear_last_result() {
    last_result = {};
    last_result.protocol = PROTOCOL_UNKNOWN;
    current_result = {};
    current_result.protocol = PROTOCOL_UNKNOWN;
}
