#include "ibutton_writer.h"
#include "ibutton_reader.h"

#include <Arduino.h>
#include <OneWire.h>
#include <string.h>

#ifndef DS9092_PIN
#define DS9092_PIN 18
#endif

#define WRITE_CONFIRM_TIMEOUT_MS 50
#define WRITE_VERIFY_DELAY_MS    50
#define MAX_WRITE_RETRIES        2
#define PROGRAMMING_TIMEOUT_MS   5000

static write_result_t current_write = { WRITE_IDLE, PROTOCOL_UNKNOWN, BLANK_RW1990, {0}, 0, "", 0 };
static uint32_t write_start_ms = 0;
static uint32_t programming_start_ms = 0;

static factorial_result_t current_factorial = { FACTORIAL_IDLE, {0}, 0, "" };
#if !defined(FNK0104B_USB_CDC_DIAGNOSTICS)
#ifndef FACTORIAL_READER_PIN
#define FACTORIAL_READER_PIN 19
#endif
static uint32_t factorial_read_start_ms = 0;
static int factorial_bit_count = 0;
static uint32_t factorial_bits = 0;
#endif

static const blank_info_t BLANK_INFO[BLANK_COUNT] = {
    { BLANK_RW1990,              "RW1990",              PROTOCOL_DS1990A, 60,  10,  15, true,  false },
    { BLANK_RW1990_SHORT_TPDL,   "RW1990 (tPDL<100)",   PROTOCOL_DS1990A, 30,  5,   10, true,  false },
    { BLANK_TM08V2,              "TM08V2",              PROTOCOL_CYFRAL,  60,  10,  20, false, false },
    { BLANK_TM1990A_F5,          "TM1990A-F5",          PROTOCOL_DS1990A, 60,  10,  15, true,  false },
    { BLANK_RW2004,              "RW2004",              PROTOCOL_DS1990A, 60,  10,  25, true,  true  },
    { BLANK_IK23_VI,             "iK23-VI",             PROTOCOL_DS1990A, 60,  10,  30, true,  true  },
    { BLANK_TM01A,               "TM01A",               PROTOCOL_DS1990A, 60,  10,  15, true,  false },
    { BLANK_RW15,                "RW15",                PROTOCOL_DS1990A, 55,  8,   20, true,  true  },
    { BLANK_RW2000,              "RW2000",              PROTOCOL_DS1990A, 55,  8,   20, true,  true  },
    { BLANK_RW1_1,               "RW1.1",               PROTOCOL_DS1990A, 60,  10,  15, true,  false },
    { BLANK_RW2017,              "RW2017",              PROTOCOL_DS1990A, 60,  10,  15, true,  false },
    { BLANK_RW07,                "RW07 (RW2007)",       PROTOCOL_DS1990A, 50,  5,   20, true,  true  },
    { BLANK_TM2002_METAKOM,      "TM2002 МЕТАКОМ",      PROTOCOL_METAKOM, 120, 20,  20, false, false },
    { BLANK_CYFRAL_DC2000,       "CYFRAL DC2000",       PROTOCOL_CYFRAL,  60,  10,  20, false, false },
    { BLANK_DS1961S_F5,          "DS1961S-F5",          PROTOCOL_DS1990A, 60,  10,  50, true,  true  },
    { BLANK_DS1996L,             "DS1996L",             PROTOCOL_DS1990A, 60,  10,  50, true,  true  },
    { BLANK_DS1991L_F5,          "DS1991L-F5",          PROTOCOL_DS1990A, 60,  10,  60, true,  true  },
    { BLANK_DS1971_F5,           "DS1971-F5",           PROTOCOL_DS1990A, 60,  10,  30, true,  true  },
    { BLANK_TM08_VI2,            "TM08 Vi-2",           PROTOCOL_CYFRAL,  60,  10,  20, false, false },
    { BLANK_RW2004_3,            "RW2004(3)",           PROTOCOL_DS1990A, 60,  10,  25, true,  true  },
    { BLANK_RW99,                "RW99",                PROTOCOL_DS1990A, 60,  10,  15, true,  false },
    { BLANK_TM08VF,              "TM08VF",              PROTOCOL_CYFRAL,  60,  10,  20, false, false },
    { BLANK_RW2004_I,            "RW2004(i)",           PROTOCOL_DS1990A, 60,  10,  25, true,  true  },
    { BLANK_KS07,                "КС-07(KC-7TM)",       PROTOCOL_DS1990A, 60,  10,  20, true,  false },
    { BLANK_ELTIS_TM,            "ELTIS TM",            PROTOCOL_METAKOM, 120, 20,  20, false, false },
};

static OneWire ds(DS9092_PIN);

static void pull_low() {
    pinMode(DS9092_PIN, OUTPUT);
    digitalWrite(DS9092_PIN, LOW);
}

static void release_line() {
    pinMode(DS9092_PIN, INPUT_PULLUP);
}

static bool verify_write(const uint8_t* expected, uint8_t len) {
    key_read_result_t verify = read_ibutton();
    if (!verify.valid) return false;
    if (verify.id_length < len) return false;
    return memcmp(expected, verify.id, len) == 0;
}

static bool write_scratchpad_generic(const uint8_t* id, uint8_t len,
                                     uint8_t ta1, uint8_t ta2,
                                     uint8_t t_slot_us, uint16_t t_prog_ms,
                                     bool strong_pullup) {
    if (len > 8) len = 8;

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Нет ответа от таблетки");
        return false;
    }

    ds.write(SKIP_ROM_CMD);
    ds.write(WRITE_SCRATCHPAD_CMD);
    ds.write(ta1);
    ds.write(ta2);

    for (uint8_t i = 0; i < len; i++) {
        ds.write(id[i]);
    }

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Нет подтверждения записи scratchpad");
        return false;
    }

    ds.write(SKIP_ROM_CMD);
    ds.write(COPY_SCRATCHPAD_CMD);
    ds.write(ta1);
    ds.write(ta2);
    if (strong_pullup) {
        ds.write(0xFF);
    } else {
        ds.write(0xFF);
    }

    if (strong_pullup) {
        pull_low();
        delay(t_prog_ms);
        release_line();
    } else {
        delay(t_prog_ms);
    }

    return true;
}

static bool write_scratchpad_ds1990a(const uint8_t* id, uint8_t len) {
    return write_scratchpad_generic(id, len, 0x00, 0x00, 60, 15, false);
}

static bool write_scratchpad_short_tpdl(const uint8_t* id, uint8_t len) {
    return write_scratchpad_generic(id, len, 0x00, 0x00, 30, 10, false);
}

static bool write_scratchpad_ds1996l(const uint8_t* id, uint8_t len) {
    return write_scratchpad_generic(id, len, 0x00, 0x80, 60, 50, true);
}

static bool write_scratchpad_ds1971(const uint8_t* id, uint8_t len) {
    return write_scratchpad_generic(id, len, 0x00, 0x00, 60, 30, true);
}

static bool write_scratchpad_ds1961s(const uint8_t* id, uint8_t len) {
    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Нет ответа от DS1961S");
        return false;
    }
    ds.write(SKIP_ROM_CMD);
    ds.write(0x33);
    ds.write(0x00);
    ds.write(0x00);
    delay(10);
    ds.reset();
    ds.write(SKIP_ROM_CMD);
    ds.write(WRITE_SCRATCHPAD_CMD);
    ds.write(0x00);
    ds.write(0x00);
    for (uint8_t i = 0; i < len && i < 8; i++) {
        ds.write(id[i]);
    }
    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Ошибка подтверждения scratchpad DS1961S");
        return false;
    }
    ds.write(SKIP_ROM_CMD);
    ds.write(COPY_SCRATCHPAD_CMD);
    ds.write(0x00);
    ds.write(0x00);
    ds.write(0xFF);
    pull_low();
    delay(50);
    release_line();
    return true;
}

static bool write_scratchpad_ds1991l(const uint8_t* id, uint8_t len) {
    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Нет ответа от DS1991L");
        return false;
    }
    ds.write(SKIP_ROM_CMD);
    ds.write(0x5A);
    ds.write(0x00);
    ds.write(0x00);
    ds.write(0xFF);
    delay(10);
    ds.reset();
    ds.write(SKIP_ROM_CMD);
    ds.write(WRITE_SCRATCHPAD_CMD);
    ds.write(0x00);
    ds.write(0x00);
    for (uint8_t i = 0; i < len && i < 8; i++) {
        ds.write(id[i]);
    }
    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Ошибка подтверждения DS1991L");
        return false;
    }
    ds.write(SKIP_ROM_CMD);
    ds.write(COPY_SCRATCHPAD_CMD);
    ds.write(0x00);
    ds.write(0x00);
    ds.write(0xFF);
    pull_low();
    delay(60);
    release_line();
    return true;
}

static bool write_rw2000_family(const uint8_t* id, uint8_t len, uint8_t t_slot_us) {
    if (len > 8) len = 8;

    pull_low();
    delayMicroseconds(800);
    release_line();
    delayMicroseconds(400);

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Нет ответа от RW2000/RW15");
        return false;
    }

    ds.write(SKIP_ROM_CMD);
    ds.write(WRITE_SCRATCHPAD_CMD);
    ds.write(0x00);
    ds.write(0x00);

    for (uint8_t i = 0; i < len; i++) {
        ds.write(id[i]);
    }

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Ошибка подтверждения RW2000");
        return false;
    }

    ds.write(SKIP_ROM_CMD);
    ds.write(COPY_SCRATCHPAD_CMD);
    ds.write(0x00);
    ds.write(0x00);
    ds.write(0xFF);

    pull_low();
    delay(20);
    release_line();

    return true;
}

static bool write_rw2004_family(const uint8_t* id, uint8_t len) {
    if (len > 8) len = 8;

    pull_low();
    delayMicroseconds(1000);
    release_line();
    delayMicroseconds(500);

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Нет ответа от RW2004");
        return false;
    }

    ds.write(SKIP_ROM_CMD);
    ds.write(WRITE_SCRATCHPAD_CMD);
    ds.write(0x00);
    ds.write(0x00);

    for (uint8_t i = 0; i < len; i++) {
        ds.write(id[i]);
    }

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Ошибка подтверждения RW2004");
        return false;
    }

    ds.write(SKIP_ROM_CMD);
    ds.write(0x55);
    ds.write(0x00);
    ds.write(0x00);
    ds.write(0xFF);

    pull_low();
    delay(25);
    release_line();

    return true;
}

static bool write_rw2004_3(const uint8_t* id, uint8_t len) {
    uint8_t buf[3] = {id[0], id[1], id[2]};
    return write_rw2004_family(buf, 3);
}

static bool write_rw2004_i(const uint8_t* id, uint8_t len) {
    if (len > 8) len = 8;
    uint8_t inverted[8];
    for (uint8_t i = 0; i < len; i++) {
        inverted[i] = ~id[i];
    }
    return write_rw2004_family(inverted, len);
}

static bool write_cyfral_timing(const uint8_t* id, uint8_t len, uint8_t t_slot_us) {
    if (len < 3) len = 3;

    pull_low();
    delayMicroseconds(t_slot_us * 10);
    release_line();
    delayMicroseconds(t_slot_us * 5);

    for (uint8_t byte_idx = 0; byte_idx < len; byte_idx++) {
        for (int bit_idx = 0; bit_idx < 8; bit_idx++) {
            int bit = (id[byte_idx] >> bit_idx) & 1;
            pull_low();
            delayMicroseconds(bit ? t_slot_us / 2 : t_slot_us);
            release_line();
            delayMicroseconds(bit ? t_slot_us : t_slot_us / 2);
        }
    }

    delay(5);
    return true;
}

static bool write_tm08v2(const uint8_t* id, uint8_t len) {
    return write_cyfral_timing(id, len, 60);
}

static bool write_tm08_vi2(const uint8_t* id, uint8_t len) {
    return write_cyfral_timing(id, len, 55);
}

static bool write_tm08vf(const uint8_t* id, uint8_t len) {
    return write_cyfral_timing(id, len, 50);
}

static bool write_cyfral_dc2000(const uint8_t* id, uint8_t len) {
    return write_cyfral_timing(id, len, 60);
}

static bool write_metakom_timing(const uint8_t* id, uint8_t len, uint8_t t_slot_us) {
    if (len < 4) len = 4;

    pull_low();
    delayMicroseconds(t_slot_us * 10);
    release_line();
    delayMicroseconds(t_slot_us * 4);

    for (uint8_t byte_idx = 0; byte_idx < len; byte_idx++) {
        for (int bit_idx = 0; bit_idx < 8; bit_idx++) {
            int bit = (id[byte_idx] >> bit_idx) & 1;
            pull_low();
            delayMicroseconds(bit ? t_slot_us / 2 : t_slot_us);
            release_line();
            delayMicroseconds(bit ? t_slot_us : t_slot_us / 2);
        }
    }

    delay(5);
    return true;
}

static bool write_tm2002_metakom(const uint8_t* id, uint8_t len) {
    return write_metakom_timing(id, len, 120);
}

static bool write_eltis_tm(const uint8_t* id, uint8_t len) {
    return write_metakom_timing(id, len, 110);
}

static bool write_ik23_vi(const uint8_t* id, uint8_t len) {
    if (len > 8) len = 8;

    pull_low();
    delay(1);
    release_line();
    delay(1);

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Нет ответа от iK23-VI");
        return false;
    }

    ds.write(0xCC);
    ds.write(0xD1);
    ds.write(0x00);
    ds.write(0x00);

    for (uint8_t i = 0; i < len; i++) {
        ds.write(id[i]);
    }

    pull_low();
    delay(30);
    release_line();

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Ошибка подтверждения iK23-VI");
        return false;
    }

    ds.write(0xCC);
    ds.write(0xD2);
    ds.write(0x00);
    ds.write(0x00);
    ds.write(0xFF);

    pull_low();
    delay(10);
    release_line();

    return true;
}

static bool write_ks07(const uint8_t* id, uint8_t len) {
    if (len > 8) len = 8;

    pull_low();
    delayMicroseconds(500);
    release_line();
    delayMicroseconds(300);

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Нет ответа от КС-07");
        return false;
    }

    ds.write(SKIP_ROM_CMD);
    ds.write(0x3C);
    ds.write(0x00);
    ds.write(0x00);

    for (uint8_t i = 0; i < len; i++) {
        ds.write(id[i]);
    }

    if (!ds.reset()) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Ошибка подтверждения КС-07");
        return false;
    }

    ds.write(SKIP_ROM_CMD);
    ds.write(0x55);
    ds.write(0x00);
    ds.write(0x00);
    ds.write(0xFF);

    delay(20);
    return true;
}

static bool write_program_blank(const uint8_t* id, uint8_t len, blank_type_t blank) {
    switch (blank) {
        case BLANK_RW1990:
        case BLANK_TM1990A_F5:
        case BLANK_TM01A:
        case BLANK_RW1_1:
        case BLANK_RW2017:
        case BLANK_RW99:
            return write_scratchpad_ds1990a(id, len);

        case BLANK_RW1990_SHORT_TPDL:
            return write_scratchpad_short_tpdl(id, len);

        case BLANK_RW2004:
            return write_rw2004_family(id, len);

        case BLANK_RW2004_3:
            return write_rw2004_3(id, len);

        case BLANK_RW2004_I:
            return write_rw2004_i(id, len);

        case BLANK_RW15:
        case BLANK_RW2000:
            return write_rw2000_family(id, len, 55);

        case BLANK_RW07:
            return write_rw2000_family(id, len, 50);

        case BLANK_TM08V2:
            return write_tm08v2(id, len);

        case BLANK_TM08_VI2:
            return write_tm08_vi2(id, len);

        case BLANK_TM08VF:
            return write_tm08vf(id, len);

        case BLANK_CYFRAL_DC2000:
            return write_cyfral_dc2000(id, len);

        case BLANK_TM2002_METAKOM:
            return write_tm2002_metakom(id, len);

        case BLANK_ELTIS_TM:
            return write_eltis_tm(id, len);

        case BLANK_DS1996L:
            return write_scratchpad_ds1996l(id, len);

        case BLANK_DS1971_F5:
            return write_scratchpad_ds1971(id, len);

        case BLANK_DS1961S_F5:
            return write_scratchpad_ds1961s(id, len);

        case BLANK_DS1991L_F5:
            return write_scratchpad_ds1991l(id, len);

        case BLANK_IK23_VI:
            return write_ik23_vi(id, len);

        case BLANK_KS07:
            return write_ks07(id, len);

        default:
            snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                     "Неизвестный тип болванки: %d", (int)blank);
            return false;
    }
}

const blank_info_t* blank_type_get_info(blank_type_t type) {
    const int value = static_cast<int>(type);
    if (value < 0 || value >= BLANK_COUNT) return nullptr;
    return &BLANK_INFO[value];
}

const char* blank_type_to_string(blank_type_t type) {
    const blank_info_t* info = blank_type_get_info(type);
    if (info == NULL) return "Неизвестная";
    return info->name;
}

blank_type_t blank_type_from_string(const char* name) {
    if (name == nullptr || name[0] == '\0') return BLANK_UNKNOWN;
    for (int i = 0; i < BLANK_COUNT; i++) {
        if (strcmp(BLANK_INFO[i].name, name) == 0) {
            return (blank_type_t)i;
        }
    }
    return BLANK_UNKNOWN;
}

blank_type_t blank_type_for_protocol(key_protocol_t protocol) {
    switch (protocol) {
        case PROTOCOL_DS1990A: return BLANK_RW1990;
        case PROTOCOL_CYFRAL: return BLANK_TM08V2;
        case PROTOCOL_METAKOM: return BLANK_TM2002_METAKOM;
        default: return BLANK_UNKNOWN;
    }
}

void writer_init() {
    current_write.state = WRITE_IDLE;
    factorial_init();
}

const write_result_t* writer_get_result() {
    return &current_write;
}

void writer_reset() {
    current_write.state = WRITE_IDLE;
    current_write.protocol = PROTOCOL_UNKNOWN;
    current_write.blank_type = BLANK_RW1990;
    memset(current_write.id, 0, IBUTTON_ID_MAX_BYTES);
    current_write.id_length = 0;
    current_write.error_msg[0] = '\0';
    current_write.retry_count = 0;
}

bool writer_is_busy() {
    return (current_write.state == WRITE_PROGRAMMING ||
            current_write.state == WRITE_VERIFYING);
}

bool writer_start(const uint8_t* id, uint8_t id_length, key_protocol_t protocol) {
    blank_type_t blank = blank_type_for_protocol(protocol);
    return writer_start_with_blank(id, id_length, protocol, blank);
}

bool writer_start_with_blank(const uint8_t* id, uint8_t id_length,
                              key_protocol_t protocol, blank_type_t blank) {
    const blank_info_t* info = blank_type_get_info(blank);
    const uint8_t expected_length = protocol == PROTOCOL_METAKOM ? 4 : 8;
    if (writer_is_busy() || id == nullptr || id_length != expected_length ||
        info == nullptr || info->protocol != protocol) return false;

    current_write.state = WRITE_PROGRAMMING;
    current_write.protocol = protocol;
    current_write.blank_type = blank;
    current_write.id_length = id_length;
    memcpy(current_write.id, id, id_length);
    current_write.retry_count = 0;
    current_write.error_msg[0] = '\0';
    write_start_ms = millis();
    programming_start_ms = 0;

    return true;
}

void writer_update() {
    if (!writer_is_busy()) return;

    if (millis() - write_start_ms > PROGRAMMING_TIMEOUT_MS) {
        snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                 "Таймаут программирования");
        current_write.state = WRITE_ERROR;
        return;
    }

    if (current_write.state == WRITE_PROGRAMMING) {
        bool program_ok = write_program_blank(current_write.id, current_write.id_length,
                                              current_write.blank_type);

        if (program_ok) {
            current_write.state = WRITE_VERIFYING;
            programming_start_ms = millis();
        } else {
            current_write.state = WRITE_ERROR;
        }
        return;
    }

    if (current_write.state == WRITE_VERIFYING) {
        if (millis() - programming_start_ms < WRITE_VERIFY_DELAY_MS) {
            return;
        }

        bool verified = verify_write(current_write.id, current_write.id_length);

        if (verified) {
            current_write.state = WRITE_SUCCESS;
        } else {
            if (current_write.retry_count < MAX_WRITE_RETRIES) {
                current_write.retry_count++;
                current_write.state = WRITE_PROGRAMMING;
            } else {
                snprintf(current_write.error_msg, sizeof(current_write.error_msg),
                         "Верификация не пройдена после %d попыток",
                         current_write.retry_count + 1);
                current_write.state = WRITE_ERROR;
            }
        }
    }
}

// Factorial reader is intentionally disabled while the FNK0104B pin mapping is
// unresolved. Keep the public API as inert stubs so existing UI/application
// call sites remain link-compatible and GPIO19 (native USB D-) is never touched.
#if defined(FNK0104B_USB_CDC_DIAGNOSTICS)
// Native USB CDC uses GPIO19/20 on ESP32-S3; keep the optional reader inert
// only in the dedicated diagnostic build so USB logging remains reliable.
void factorial_init() {
    current_factorial.state = FACTORIAL_IDLE;
    current_factorial.code_length = 0;
    current_factorial.error_msg[0] = '\0';
    Serial.println("[BOOT] Factorial reader disabled in USB CDC diagnostics build");
}
const factorial_result_t* factorial_get_result() {
    return &current_factorial;
}
void factorial_start_read() {
    current_factorial.state = FACTORIAL_READ_ERROR;
    current_factorial.code_length = 0;
    memset(current_factorial.code, 0, FACTORIAL_CODE_BYTES);
    snprintf(current_factorial.error_msg, sizeof(current_factorial.error_msg),
             "Считыватель Факториал недоступен в диагностической сборке");
}
void factorial_update() {}
bool factorial_is_busy() { return false; }
bool factorial_code_to_ibutton(const uint8_t* factorial_code, uint8_t code_len,
                                uint8_t* out_id, uint8_t* out_len,
                                key_protocol_t* out_proto) {
    (void)factorial_code;
    (void)code_len;
    (void)out_id;
    (void)out_len;
    (void)out_proto;
    return false;
}
#else
void factorial_init() {
    current_factorial.state = FACTORIAL_IDLE;
    current_factorial.code_length = 0;
    current_factorial.error_msg[0] = '\0';
    pinMode(FACTORIAL_READER_PIN, INPUT_PULLUP);
}

const factorial_result_t* factorial_get_result() {
    return &current_factorial;
}

void factorial_start_read() {
    current_factorial.state = FACTORIAL_WAITING_READER;
    current_factorial.code_length = 0;
    memset(current_factorial.code, 0, FACTORIAL_CODE_BYTES);
    current_factorial.error_msg[0] = '\0';
    factorial_read_start_ms = millis();
    factorial_bit_count = 0;
    factorial_bits = 0;
}

void factorial_update() {
    if (current_factorial.state == FACTORIAL_IDLE) return;

    if (current_factorial.state == FACTORIAL_WAITING_READER) {
        if (millis() - factorial_read_start_ms > 30000) {
            snprintf(current_factorial.error_msg, sizeof(current_factorial.error_msg),
                     "Таймаут ожидания ключа");
            current_factorial.state = FACTORIAL_READ_ERROR;
            return;
        }

        int reader_level = digitalRead(FACTORIAL_READER_PIN);
        if (reader_level == LOW) {
            current_factorial.state = FACTORIAL_READING;
            factorial_bit_count = 0;
            factorial_bits = 0;
            factorial_read_start_ms = millis();
        }
        return;
    }

    if (current_factorial.state == FACTORIAL_READING) {
        static int last_level = HIGH;
        static uint32_t last_edge_ms = 0;

        int level = digitalRead(FACTORIAL_READER_PIN);

        if (level != last_level) {
            uint32_t now = millis();
            uint32_t dt = now - last_edge_ms;
            last_edge_ms = now;

            if (level == LOW && dt > 100 && dt < 3000) {
                factorial_bits = (factorial_bits << 1) | 0;
                factorial_bit_count++;
            } else if (level == HIGH && dt > 100 && dt < 3000) {
                factorial_bits = (factorial_bits << 1) | 1;
                factorial_bit_count++;
            }

            last_level = level;
        }

        if (factorial_bit_count >= 32) {
            current_factorial.code_length = 4;
            current_factorial.code[0] = (factorial_bits >> 24) & 0xFF;
            current_factorial.code[1] = (factorial_bits >> 16) & 0xFF;
            current_factorial.code[2] = (factorial_bits >> 8) & 0xFF;
            current_factorial.code[3] = factorial_bits & 0xFF;
            current_factorial.state = FACTORIAL_READ_SUCCESS;
            return;
        }

        if (millis() - factorial_read_start_ms > 5000) {
            if (factorial_bit_count > 0) {
                current_factorial.code_length = (factorial_bit_count + 7) / 8;
                for (int i = 0; i < current_factorial.code_length && i < FACTORIAL_CODE_BYTES; i++) {
                    current_factorial.code[i] = (factorial_bits >> ((current_factorial.code_length - 1 - i) * 8)) & 0xFF;
                }
                current_factorial.state = FACTORIAL_READ_SUCCESS;
            } else {
                snprintf(current_factorial.error_msg, sizeof(current_factorial.error_msg),
                         "Таймаут чтения кода");
                current_factorial.state = FACTORIAL_READ_ERROR;
            }
        }
    }
}

bool factorial_is_busy() {
    return (current_factorial.state == FACTORIAL_WAITING_READER ||
            current_factorial.state == FACTORIAL_READING);
}

bool factorial_code_to_ibutton(const uint8_t* factorial_code, uint8_t code_len,
                                uint8_t* out_id, uint8_t* out_len,
                                key_protocol_t* out_proto) {
    if (factorial_code == NULL || out_id == NULL || out_len == NULL || out_proto == NULL) {
        return false;
    }

    if (code_len < 2 || code_len > 4) return false;

    *out_proto = PROTOCOL_DS1990A;
    *out_len = 8;
    memset(out_id, 0, 8);

    out_id[0] = 0x01;
    out_id[1] = factorial_code[0];
    if (code_len >= 2) out_id[2] = factorial_code[1];
    if (code_len >= 3) out_id[3] = factorial_code[2];
    if (code_len >= 4) out_id[4] = factorial_code[3];

    uint8_t crc = 0;
    for (int i = 0; i < 7; i++) {
        uint8_t byte = out_id[i];
        for (int j = 0; j < 8; j++) {
            uint8_t mix = (crc ^ byte) & 0x01;
            crc >>= 1;
            if (mix) crc ^= 0x8C;
            byte >>= 1;
        }
    }
    out_id[7] = crc;

    return true;
}
#endif
