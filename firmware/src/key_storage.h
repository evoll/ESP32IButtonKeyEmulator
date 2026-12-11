#ifndef KEY_STORAGE_H
#define KEY_STORAGE_H

#include <stdint.h>
#include <stdbool.h>
#include "ibutton_reader.h"

#define KEY_STORAGE_MAX_NAME 32
#define KEY_STORAGE_MAX_KEYS 100
#define KEY_STORAGE_FILE "/ibutton_keys.csv"
#define KEY_STORAGE_TEMP_FILE "/ibutton_keys.tmp"
#define KEY_STORAGE_BACKUP_FILE "/ibutton_keys.bak"

typedef struct {
    uint32_t index;
    char name[KEY_STORAGE_MAX_NAME];
    key_protocol_t protocol;
    uint8_t id[IBUTTON_ID_MAX_BYTES];
    uint8_t id_length;
    uint32_t timestamp;
} key_storage_entry_t;

bool key_storage_init();
bool key_storage_available();
const char* key_storage_backend();
bool key_storage_save(const char* name, key_protocol_t protocol, const uint8_t* id, uint8_t id_length, uint32_t* saved_index = nullptr);
int key_storage_load_all(key_storage_entry_t* entries, int max_entries);
bool key_storage_delete(uint32_t index);
int key_storage_count();
uint32_t key_storage_next_index();

#endif