#ifndef IBUTTON_WRITER_H
#define IBUTTON_WRITER_H

#include <stdint.h>
#include <stdbool.h>
#include "ibutton_reader.h"

#define WRITE_SCRATCHPAD_CMD  0x0F
#define COPY_SCRATCHPAD_CMD   0x55
#define READ_MEMORY_CMD       0xF0
#define SKIP_ROM_CMD          0xCC
#define READ_ROM_CMD          0x33
#define MATCH_ROM_CMD         0x55

#define FACTORIAL_CODE_BYTES  4

typedef enum {
    BLANK_RW1990 = 0,
    BLANK_RW1990_SHORT_TPDL,
    BLANK_TM08V2,
    BLANK_TM1990A_F5,
    BLANK_RW2004,
    BLANK_IK23_VI,
    BLANK_TM01A,
    BLANK_RW15,
    BLANK_RW2000,
    BLANK_RW1_1,
    BLANK_RW2017,
    BLANK_RW07,
    BLANK_TM2002_METAKOM,
    BLANK_CYFRAL_DC2000,
    BLANK_DS1961S_F5,
    BLANK_DS1996L,
    BLANK_DS1991L_F5,
    BLANK_DS1971_F5,
    BLANK_TM08_VI2,
    BLANK_RW2004_3,
    BLANK_RW99,
    BLANK_TM08VF,
    BLANK_RW2004_I,
    BLANK_KS07,
    BLANK_ELTIS_TM,
    BLANK_COUNT,
    BLANK_UNKNOWN = 0xFF,
} blank_type_t;

typedef struct {
    blank_type_t type;
    const char* name;
    key_protocol_t protocol;
    uint8_t t_slot_us;
    uint8_t t_rec_us;
    uint16_t t_prog_ms;
    bool use_scratchpad;
    bool require_strong_pullup;
} blank_info_t;

typedef enum {
    WRITE_IDLE = 0,
    WRITE_PROGRAMMING,
    WRITE_VERIFYING,
    WRITE_SUCCESS,
    WRITE_ERROR,
} write_state_t;

typedef struct {
    write_state_t state;
    key_protocol_t protocol;
    blank_type_t blank_type;
    uint8_t id[IBUTTON_ID_MAX_BYTES];
    uint8_t id_length;
    char error_msg[80];
    uint8_t retry_count;
} write_result_t;

typedef enum {
    FACTORIAL_IDLE = 0,
    FACTORIAL_WAITING_READER,
    FACTORIAL_READING,
    FACTORIAL_READ_SUCCESS,
    FACTORIAL_READ_ERROR,
} factorial_state_t;

typedef struct {
    factorial_state_t state;
    uint8_t code[FACTORIAL_CODE_BYTES];
    uint8_t code_length;
    char error_msg[48];
} factorial_result_t;

const blank_info_t* blank_type_get_info(blank_type_t type);
const char* blank_type_to_string(blank_type_t type);
blank_type_t blank_type_from_string(const char* name);
blank_type_t blank_type_for_protocol(key_protocol_t protocol);

void writer_init();
const write_result_t* writer_get_result();
bool writer_start(const uint8_t* id, uint8_t id_length, key_protocol_t protocol);
bool writer_start_with_blank(const uint8_t* id, uint8_t id_length, key_protocol_t protocol, blank_type_t blank);
void writer_update();
void writer_reset();
bool writer_is_busy();

void factorial_init();
const factorial_result_t* factorial_get_result();
void factorial_start_read();
void factorial_update();
bool factorial_is_busy();
bool factorial_code_to_ibutton(const uint8_t* factorial_code, uint8_t code_len, uint8_t* out_id, uint8_t* out_len, key_protocol_t* out_proto);

#endif