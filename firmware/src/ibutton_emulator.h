#ifndef IBUTTON_EMULATOR_H
#define IBUTTON_EMULATOR_H

#include <stdint.h>
#include <stdbool.h>
#include "ibutton_reader.h"

#ifndef EMU_PIN
#define EMU_PIN 17
#endif

typedef struct {
    key_protocol_t protocol;
    uint8_t id[IBUTTON_ID_MAX_BYTES];
    uint8_t id_length;
} emu_key_t;

void emu_init(int gpio_pin);
void emu_set_key(const emu_key_t* key);
void emu_clear_key();
bool emu_has_key();
const emu_key_t* emu_get_key();
void emu_task();

#endif