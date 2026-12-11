#include "key_storage.h"

#include <Arduino.h>
#include <string.h>
#include <SD.h>
#include <SPI.h>

static bool sd_available = false;
// FNK0104B on-board microSD slot is wired to the ESP32-S3 SDMMC lines.
// It is driven here in SPI mode (SD.h) on the same physical lines:
//   CLK -> SCK, CMD -> MOSI, DAT0 -> MISO, DAT3 -> CS.
// (GPIO33-37 are reserved for the octal PSRAM and must not be used.)
static int sd_cs = 47;
static int sd_mosi = 40;
static int sd_miso = 39;
static int sd_sck = 38;

void key_storage_set_pins(int cs, int mosi, int miso, int sck) {
    sd_cs = cs;
    sd_mosi = mosi;
    sd_miso = miso;
    sd_sck = sck;
}

bool key_storage_init() {
    SPI.begin(sd_sck, sd_miso, sd_mosi, sd_cs);

    if (!SD.begin(sd_cs, SPI)) {
        Serial.println("SD card init failed");
        sd_available = false;
        return false;
    }

    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
        Serial.println("No SD card attached");
        sd_available = false;
        return false;
    }

    sd_available = true;
    Serial.printf("SD card initialized, type: %d, size: %llu MB\n",
                  cardType, SD.cardSize() / (1024 * 1024));

    if (!SD.exists(KEY_STORAGE_FILE)) {
        File f = SD.open(KEY_STORAGE_FILE, FILE_WRITE);
        if (f) {
            f.println("index;name;protocol;id_hex;id_length;timestamp");
            f.close();
            Serial.println("Created " KEY_STORAGE_FILE);
        }
    }

    return true;
}

bool key_storage_available() {
    return sd_available;
}

static void bytes_to_hex(const uint8_t* bytes, uint8_t len, char* out) {
    char* p = out;
    for (uint8_t i = 0; i < len; i++) {
        p += sprintf(p, "%02X", bytes[i]);
    }
    *p = '\0';
}

static int hex_to_byte(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static int hex_to_bytes(const char* hex, uint8_t* out, uint8_t max_len) {
    int len = strlen(hex);
    if (len % 2 != 0) return 0;
    int byte_count = len / 2;
    if (byte_count > max_len) byte_count = max_len;
    for (int i = 0; i < byte_count; i++) {
        int hi = hex_to_byte(hex[i * 2]);
        int lo = hex_to_byte(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) return 0;
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return byte_count;
}

static void timestamp_to_date(uint32_t ts, char* out, size_t out_size) {
    if (ts == 0) {
        snprintf(out, out_size, "unknown");
        return;
    }
    unsigned long days = ts / 86400UL;
    int y = 1970;
    while (true) {
        int days_in_year = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 366 : 365;
        if (days < (unsigned long)days_in_year) break;
        days -= days_in_year;
        y++;
    }
    static const int mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int m = 0;
    for (int i = 0; i < 12; i++) {
        int dim = mdays[i];
        if (i == 1 && (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0))) dim = 29;
        if (days < (unsigned long)dim) break;
        days -= dim;
        m++;
    }
    snprintf(out, out_size, "%04d-%02d-%02d", y, m + 1, (int)(days + 1));
}

bool key_storage_save(const char* name, key_protocol_t protocol, const uint8_t* id, uint8_t id_length) {
    if (!sd_available || name == nullptr || id == nullptr ||
        name[0] == '\0' || strlen(name) >= KEY_STORAGE_MAX_NAME ||
        id_length == 0 || id_length > IBUTTON_ID_MAX_BYTES ||
        strchr(name, ';') != nullptr || strchr(name, '\n') != nullptr ||
        strchr(name, '\r') != nullptr) {
        return false;
    }

    uint32_t idx = key_storage_next_index();
    char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
    bytes_to_hex(id, id_length, id_hex);

    uint32_t ts = (uint32_t)(millis() / 1000);

    File f = SD.open(KEY_STORAGE_FILE, FILE_APPEND);
    if (!f) {
        Serial.println("Failed to open keys file for append");
        return false;
    }

    f.printf("%u;%s;%d;%s;%u;%u\n", idx, name, (int)protocol, id_hex, id_length, ts);
    f.close();

    Serial.printf("Key saved: idx=%u, name=%s, protocol=%d, id=%s\n", idx, name, protocol, id_hex);
    return true;
}

int key_storage_load_all(key_storage_entry_t* entries, int max_entries) {
    if (!sd_available) return 0;

    File f = SD.open(KEY_STORAGE_FILE, FILE_READ);
    if (!f) return 0;

    int count = 0;
    bool first_line = true;

    while (f.available() && count < max_entries) {
        String line = f.readStringUntil('\n');
        line.trim();

        if (line.length() == 0) continue;
        if (first_line) {
            if (line.startsWith("index")) {
                first_line = false;
                continue;
            }
        }
        first_line = false;

        key_storage_entry_t entry;
        memset(&entry, 0, sizeof(entry));

        int p1 = line.indexOf(';');
        int p2 = line.indexOf(';', p1 + 1);
        int p3 = line.indexOf(';', p2 + 1);
        int p4 = line.indexOf(';', p3 + 1);
        int p5 = line.indexOf(';', p4 + 1);

        if (p1 < 0 || p2 < 0 || p3 < 0 || p4 < 0 || p5 < 0) continue;

        String idx_str = line.substring(0, p1);
        String name_str = line.substring(p1 + 1, p2);
        String proto_str = line.substring(p2 + 1, p3);
        String id_hex_str = line.substring(p3 + 1, p4);
        String id_len_str = line.substring(p4 + 1, p5);
        String ts_str = line.substring(p5 + 1);

        entry.index = (uint32_t)idx_str.toInt();
        strncpy(entry.name, name_str.c_str(), KEY_STORAGE_MAX_NAME - 1);
        entry.name[KEY_STORAGE_MAX_NAME - 1] = '\0';

        int proto = proto_str.toInt();
        if (proto >= PROTOCOL_UNKNOWN && proto <= PROTOCOL_METAKOM) {
            entry.protocol = (key_protocol_t)proto;
        } else {
            entry.protocol = PROTOCOL_UNKNOWN;
        }

        entry.id_length = (uint8_t)id_len_str.toInt();
        if (entry.id_length > IBUTTON_ID_MAX_BYTES) entry.id_length = IBUTTON_ID_MAX_BYTES;

        int decoded = hex_to_bytes(id_hex_str.c_str(), entry.id, entry.id_length);
        if (decoded > 0) entry.id_length = (uint8_t)decoded;

        entry.timestamp = (uint32_t)ts_str.toInt();

        memcpy(&entries[count], &entry, sizeof(key_storage_entry_t));
        count++;
    }

    f.close();
    return count;
}

bool key_storage_delete(uint32_t index) {
    if (!sd_available) return false;

    key_storage_entry_t entries[KEY_STORAGE_MAX_KEYS];
    int count = key_storage_load_all(entries, KEY_STORAGE_MAX_KEYS);

    File f = SD.open(KEY_STORAGE_FILE, FILE_WRITE);
    if (!f) return false;

    f.println("index;name;protocol;id_hex;id_length;timestamp");

    int saved = 0;
    for (int i = 0; i < count; i++) {
        if (entries[i].index == index) continue;

        char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
        bytes_to_hex(entries[i].id, entries[i].id_length, id_hex);
        f.printf("%u;%s;%d;%s;%u;%u\n",
                 entries[i].index, entries[i].name,
                 (int)entries[i].protocol, id_hex,
                 entries[i].id_length, entries[i].timestamp);
        saved++;
    }

    f.close();

    Serial.printf("Key deleted: idx=%u, remaining=%d\n", index, saved);
    return true;
}

int key_storage_count() {
    key_storage_entry_t entries[KEY_STORAGE_MAX_KEYS];
    return key_storage_load_all(entries, KEY_STORAGE_MAX_KEYS);
}

uint32_t key_storage_next_index() {
    key_storage_entry_t entries[KEY_STORAGE_MAX_KEYS];
    int count = key_storage_load_all(entries, KEY_STORAGE_MAX_KEYS);

    uint32_t max_idx = 0;
    for (int i = 0; i < count; i++) {
        if (entries[i].index >= max_idx) {
            max_idx = entries[i].index + 1;
        }
    }
    return max_idx;
}