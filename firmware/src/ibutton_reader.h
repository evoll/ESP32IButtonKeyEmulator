#ifndef IBUTTON_READER_H
#define IBUTTON_READER_H

#include <stdint.h>
#include <stdbool.h>

#define IBUTTON_ID_MAX_BYTES 8
#define IBUTTON_ID_STR_LEN 24

typedef enum {
    PROTOCOL_UNKNOWN = 0,
    PROTOCOL_DS1990A,
    PROTOCOL_CYFRAL,
    PROTOCOL_METAKOM,
} key_protocol_t;

typedef struct {
    key_protocol_t protocol;
    uint8_t id[IBUTTON_ID_MAX_BYTES];
    uint8_t id_length;
    bool valid;
    uint64_t timestamp;
    char id_str[IBUTTON_ID_STR_LEN];
} key_read_result_t;

const char* protocol_to_string(key_protocol_t protocol);

key_read_result_t read_ibutton();
key_read_result_t ibutton_get_last_result();
key_read_result_t ibutton_get_current_result();
void ibutton_update();
void ibutton_clear_last_result();

#endif