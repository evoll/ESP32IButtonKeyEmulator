#include "web_server.h"
#include "web_content.h"
#include "key_storage.h"
#include "ibutton_reader.h"
#include "ibutton_emulator.h"
#include "ibutton_writer.h"
#include "ui_screens.h"

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#include <string.h>
#include <esp_heap_caps.h>

static AsyncWebServer server(80);
static bool wifi_connected = false;
static bool server_started = false;
static uint32_t last_wifi_health_check_ms = 0;
static uint32_t last_wifi_diag_ms = 0;
static uint32_t wifi_recovery_count = 0;
static char wifi_ip[16] = "0.0.0.0";

static portMUX_TYPE api_state_mux = portMUX_INITIALIZER_UNLOCKED;
static volatile bool pending_read_start = false;
static volatile bool read_start_processing = false;
static volatile bool pending_write_start = false;
static volatile bool write_start_processing = false;
static volatile bool pending_write_error = false;
static uint8_t pending_write_id[IBUTTON_ID_MAX_BYTES] = {0};
static uint8_t pending_write_id_length = 0;
static key_protocol_t pending_write_protocol = PROTOCOL_UNKNOWN;
static blank_type_t pending_write_blank = BLANK_UNKNOWN;

static const char* AP_SSID = "iButton-Emulator";
static const char* AP_PASS = "12345678";

static void send_json(AsyncWebServerRequest* request, int code, const char* json) {
    AsyncResponseStream* response = request->beginResponseStream("application/json");
    response->setCode(code);
    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Access-Control-Allow-Methods", "GET,POST,DELETE,OPTIONS");
    response->addHeader("Access-Control-Allow-Headers", "Content-Type");
    response->print(json);
    request->send(response);
}

static void send_cors(AsyncWebServerRequest* request) {
    AsyncWebServerResponse* response = request->beginResponse(204);
    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Access-Control-Allow-Methods", "GET,POST,DELETE,OPTIONS");
    response->addHeader("Access-Control-Allow-Headers", "Content-Type");
    request->send(response);
}

// ─── Battery ──────────────────────────────────────────────────────

static void handle_battery(AsyncWebServerRequest* request) {
    int percentage = read_battery_percentage();
    char json[128];
    snprintf(json, sizeof(json),
        "{\"percentage\":%d}", percentage);
    send_json(request, 200, json);
}

static void handle_health(AsyncWebServerRequest* request) {
    char json[256];
    snprintf(json, sizeof(json),
        "{\"status\":\"ok\",\"database\":\"%s\",\"mode\":\"%s\",\"ip\":\"%s\",\"timestamp\":%lu}",
        key_storage_available() ? "connected" : "disconnected",
        key_storage_available() ? "sd-or-flash" : "unavailable",
        key_storage_available() ? "fullstack" : "static",
        wifi_ip,
        millis() / 1000);
    send_json(request, 200, json);
}

static void handle_read_start(AsyncWebServerRequest* request) {
    bool accepted = false;
    portENTER_CRITICAL(&api_state_mux);
    if (!writer_is_busy() && !pending_write_start && !write_start_processing &&
        !pending_read_start && !read_start_processing) {
        pending_read_start = true;
        accepted = true;
    }
    portEXIT_CRITICAL(&api_state_mux);

    if (!accepted) {
        send_json(request, 503, "{\"error\":\"Устройство занято\"}");
        return;
    }
    // UI and reader state are changed by web_server_loop(), never by the async task.
    send_json(request, 202, "{\"success\":true,\"status\":\"queued\"}");
}

static void handle_read(AsyncWebServerRequest* request) {
    bool start_pending = false;
    portENTER_CRITICAL(&api_state_mux);
    start_pending = pending_read_start || read_start_processing;
    portEXIT_CRITICAL(&api_state_mux);
    if (start_pending) {
        send_json(request, 200, "{\"valid\":false,\"pending\":true}");
        return;
    }

    key_read_result_t result = ibutton_get_current_result();
    char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
    char* p = id_hex;
    for (uint8_t i = 0; i < result.id_length; i++) {
        p += sprintf(p, "%02X", result.id[i]);
    }

    char json[512];
    if (result.valid) {
        snprintf(json, sizeof(json),
            "{\"valid\":true,\"protocol\":%d,\"protocol_name\":\"%s\",\"id_hex\":\"%s\",\"id_str\":\"%s\"}",
            (int)result.protocol,
            protocol_to_string(result.protocol),
            id_hex,
            result.id_str);
    } else {
        snprintf(json, sizeof(json), "{\"valid\":false}");
    }
    send_json(request, 200, json);
}

static void handle_keys_get(AsyncWebServerRequest* request) {
    if (!key_storage_available()) {
        send_json(request, 200, "[]");
        return;
    }

    auto* entries = static_cast<key_storage_entry_t*>(
        malloc(sizeof(key_storage_entry_t) * KEY_STORAGE_MAX_KEYS));
    if (entries == nullptr) {
        send_json(request, 503, "{\"error\":\"Недостаточно памяти\"}");
        return;
    }
    int count = key_storage_load_all(entries, KEY_STORAGE_MAX_KEYS);

    String json = "[";
    for (int i = 0; i < count; i++) {
        if (i > 0) json += ",";

        char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
        char* p = id_hex;
        for (uint8_t j = 0; j < entries[i].id_length; j++) {
            p += sprintf(p, "%02X", entries[i].id[j]);
        }

        const char* proto_name = protocol_to_string(entries[i].protocol);

        char id_str[32];
        snprintf(id_str, sizeof(id_str), "idx_%lu", (unsigned long)entries[i].index);

        json += "{\"id\":\"";
        json += id_str;
        json += "\",\"name\":\"";
        json += entries[i].name;
        json += "\",\"protocol\":\"";
        json += proto_name;
        json += "\",\"keyId\":\"";
        json += id_hex;
        json += "\",\"createdAt\":null,\"uptimeSeconds\":";
        json += String((unsigned long)entries[i].timestamp);
        json += "}";
    }
    json += "]";
    free(entries);
    send_json(request, 200, json.c_str());
}

static void handle_keys_recent(AsyncWebServerRequest* request) {
    if (!key_storage_available()) {
        send_json(request, 200, "[]");
        return;
    }

    auto* entries = static_cast<key_storage_entry_t*>(
        malloc(sizeof(key_storage_entry_t) * KEY_STORAGE_MAX_KEYS));
    if (entries == nullptr) {
        send_json(request, 503, "{\"error\":\"Недостаточно памяти\"}");
        return;
    }
    int count = key_storage_load_all(entries, KEY_STORAGE_MAX_KEYS);

    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (entries[j].timestamp < entries[j + 1].timestamp) {
                key_storage_entry_t tmp = entries[j];
                entries[j] = entries[j + 1];
                entries[j + 1] = tmp;
            }
        }
    }

    int limit = count < 3 ? count : 3;
    String json = "[";
    for (int i = 0; i < limit; i++) {
        if (i > 0) json += ",";

        char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
        char* p = id_hex;
        for (uint8_t j = 0; j < entries[i].id_length; j++) {
            p += sprintf(p, "%02X", entries[i].id[j]);
        }

        const char* proto_name = protocol_to_string(entries[i].protocol);

        char id_str[32];
        snprintf(id_str, sizeof(id_str), "idx_%lu", (unsigned long)entries[i].index);

        json += "{\"id\":\"";
        json += id_str;
        json += "\",\"name\":\"";
        json += entries[i].name;
        json += "\",\"protocol\":\"";
        json += proto_name;
        json += "\",\"keyId\":\"";
        json += id_hex;
        json += "\"}";
    }
    json += "]";
    free(entries);
    send_json(request, 200, json.c_str());
}

static void handle_keys_post(AsyncWebServerRequest* request) {
    if (!request->hasParam("body", true)) {
        send_json(request, 400, "{\"error\":\"Некорректные данные\"}");
        return;
    }

    String body = request->getParam("body", true)->value();

    int name_start = body.indexOf("\"name\"");
    int protocol_start = body.indexOf("\"protocol\"");
    int keyid_start = body.indexOf("\"keyId\"");

    if (name_start < 0 || protocol_start < 0 || keyid_start < 0) {
        send_json(request, 400, "{\"error\":\"Некорректные данные\"}");
        return;
    }

    auto extract_string = [](const String& src, int pos) -> String {
        int colon = src.indexOf(':', pos);
        if (colon < 0) return "";
        int q1 = src.indexOf('"', colon + 1);
        if (q1 < 0) return "";
        int q2 = src.indexOf('"', q1 + 1);
        if (q2 < 0) return "";
        return src.substring(q1 + 1, q2);
    };

    String name = extract_string(body, name_start);
    String protocol_str = extract_string(body, protocol_start);
    String key_id = extract_string(body, keyid_start);

    if (name.length() == 0 || name.length() >= KEY_STORAGE_MAX_NAME ||
        name.indexOf(';') >= 0 || name.indexOf(10) >= 0 ||
        name.indexOf(13) >= 0 || name.indexOf('"') >= 0 ||
        name.indexOf(92) >= 0) {
        send_json(request, 400, "{\"error\":\"Некорректное название ключа\"}");
        return;
    }

    key_protocol_t protocol = PROTOCOL_UNKNOWN;
    if (protocol_str == "DS1990A") protocol = PROTOCOL_DS1990A;
    else if (protocol_str == "Cyfral") protocol = PROTOCOL_CYFRAL;
    else if (protocol_str == "Metakom") protocol = PROTOCOL_METAKOM;
    if (protocol == PROTOCOL_UNKNOWN) {
        send_json(request, 400, "{\"error\":\"Неизвестный протокол\"}");
        return;
    }

    if (key_id.length() == 0 || key_id.length() > IBUTTON_ID_MAX_BYTES * 2 ||
        (key_id.length() % 2) != 0) {
        send_json(request, 400, "{\"error\":\"Некорректная длина ID\"}");
        return;
    }

    uint8_t id_bytes[IBUTTON_ID_MAX_BYTES] = {0};
    uint8_t id_len = 0;
    size_t hex_len = key_id.length();
    for (size_t i = 0; i < hex_len; i += 2) {
        char hi_c = key_id[i];
        char lo_c = key_id[i + 1];
        auto hex_val = [](char ch) -> uint8_t {
            if (ch >= '0' && ch <= '9') return ch - '0';
            if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
            if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
            return 0xFF;
        };
        uint8_t hi = hex_val(hi_c);
        uint8_t lo = hex_val(lo_c);
        if (hi == 0xFF || lo == 0xFF) {
            send_json(request, 400, "{\"error\":\"ID содержит не hex-символы\"}");
            return;
        }
        id_bytes[id_len++] = (hi << 4) | lo;
    }

    const uint8_t expected_length = protocol == PROTOCOL_METAKOM ? 4 : 8;
    if (id_len != expected_length) {
        send_json(request, 400, "{\"error\":\"Длина ID не соответствует протоколу\"}");
        return;
    }

    uint32_t saved_index = 0;
    bool ok = key_storage_save(name.c_str(), protocol, id_bytes, id_len, &saved_index);
    if (!ok) {
        send_json(request, 503, "{\"error\":\"Не удалось сохранить ключ на microSD\"}");
        return;
    }

    char id_str[32];
    snprintf(id_str, sizeof(id_str), "idx_%lu", static_cast<unsigned long>(saved_index));

    char json[512];
    snprintf(json, sizeof(json),
        "{\"id\":\"%s\",\"name\":\"%s\",\"protocol\":\"%s\",\"keyId\":\"%s\"}",
        id_str, name.c_str(), protocol_str.c_str(), key_id.c_str());
    send_json(request, 201, json);
}

static bool parse_key_index(const String& id_str, uint32_t* index_out) {
    if (index_out == nullptr || !id_str.startsWith("idx_")) return false;
    String numeric = id_str.substring(4);
    if (numeric.length() == 0) return false;

    uint64_t parsed = 0;
    for (size_t i = 0; i < numeric.length(); ++i) {
        char ch = numeric[i];
        if (ch < '0' || ch > '9') return false;
        parsed = parsed * 10U + static_cast<uint32_t>(ch - '0');
        if (parsed > UINT32_MAX) return false;
    }
    // idx_0 is valid for compatibility with databases created by early builds.
    *index_out = static_cast<uint32_t>(parsed);
    return true;
}

static void handle_keys_get_one(AsyncWebServerRequest* request) {
    String id_str = request->pathArg(0);
    uint32_t idx = 0;
    if (!parse_key_index(id_str, &idx)) {
        send_json(request, 400, "{\"error\":\"Некорректный ID записи\"}");
        return;
    }
    auto* entries = static_cast<key_storage_entry_t*>(
        malloc(sizeof(key_storage_entry_t) * KEY_STORAGE_MAX_KEYS));
    if (entries == nullptr) {
        send_json(request, 503, "{\"error\":\"Недостаточно памяти\"}");
        return;
    }
    int count = key_storage_load_all(entries, KEY_STORAGE_MAX_KEYS);
    for (int i = 0; i < count; ++i) {
        if (entries[i].index == idx) {
            char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
            char* p = id_hex;
            for (uint8_t j = 0; j < entries[i].id_length; j++) p += sprintf(p, "%02X", entries[i].id[j]);
            char json[512];
            snprintf(json, sizeof(json),
                "{\"id\":\"idx_%lu\",\"name\":\"%s\",\"protocol\":\"%s\",\"keyId\":\"%s\"}",
                static_cast<unsigned long>(entries[i].index), entries[i].name,
                protocol_to_string(entries[i].protocol), id_hex);
            free(entries);
            send_json(request, 200, json);
            return;
        }
    }
    free(entries);
    send_json(request, 404, "{\"error\":\"Ключ не найден\"}");
}
static void handle_keys_delete(AsyncWebServerRequest* request) {
    if (!key_storage_available()) {
        send_json(request, 503, "{\"error\":\"SD-карта недоступна\"}");
        return;
    }

    String id_str = request->pathArg(0);
    uint32_t idx = 0;
    if (!parse_key_index(id_str, &idx)) {
        send_json(request, 400, "{\"error\":\"Некорректный ID записи\"}");
        return;
    }

    bool ok = key_storage_delete(idx);
    if (ok) {
        send_json(request, 200, "{\"success\":true}");
    } else {
        send_json(request, 500, "{\"error\":\"Ошибка удаления\"}");
    }
}

static void handle_emulate_post(AsyncWebServerRequest* request) {
    if (!request->hasParam("body", true)) {
        send_json(request, 400, "{\"error\":\"Некорректные данные\"}");
        return;
    }

    String body = request->getParam("body", true)->value();
    int keyid_start = body.indexOf("\"keyId\"");
    int protocol_start = body.indexOf("\"protocol\"");

    if (keyid_start < 0 || protocol_start < 0) {
        send_json(request, 400, "{\"error\":\"Некорректные данные\"}");
        return;
    }

    auto extract_string = [](const String& src, int pos) -> String {
        int colon = src.indexOf(':', pos);
        if (colon < 0) return "";
        int q1 = src.indexOf('"', colon + 1);
        if (q1 < 0) return "";
        int q2 = src.indexOf('"', q1 + 1);
        if (q2 < 0) return "";
        return src.substring(q1 + 1, q2);
    };

    String key_id = extract_string(body, keyid_start);
    String protocol_str = extract_string(body, protocol_start);

    if (key_id.length() == 0 || key_id.length() > IBUTTON_ID_MAX_BYTES * 2 ||
        (key_id.length() % 2) != 0) {
        send_json(request, 400, "{\"error\":\"Некорректная длина ID\"}");
        return;
    }

    uint8_t id_bytes[IBUTTON_ID_MAX_BYTES] = {0};
    uint8_t id_len = 0;
    for (size_t i = 0; i < key_id.length(); i += 2) {
        char hi_c = key_id[i];
        char lo_c = key_id[i + 1];
        auto hex_val = [](char c) -> uint8_t {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            return 0xFF;
        };
        uint8_t hi = hex_val(hi_c);
        uint8_t lo = hex_val(lo_c);
        if (hi == 0xFF || lo == 0xFF) {
            send_json(request, 400, "{\"error\":\"ID содержит не hex-символы\"}");
            return;
        }
        id_bytes[id_len++] = (hi << 4) | lo;
    }

    key_protocol_t protocol = PROTOCOL_UNKNOWN;
    if (protocol_str == "DS1990A") protocol = PROTOCOL_DS1990A;
    else if (protocol_str == "Cyfral") protocol = PROTOCOL_CYFRAL;
    else if (protocol_str == "Metakom") protocol = PROTOCOL_METAKOM;
    if (protocol == PROTOCOL_UNKNOWN) {
        send_json(request, 400, "{\"error\":\"Неизвестный протокол\"}");
        return;
    }

    const uint8_t expected_id_length = protocol == PROTOCOL_METAKOM ? 4 : 8;
    if (id_len != expected_id_length) {
        send_json(request, 400, "{\"error\":\"Длина ID не соответствует протоколу\"}");
        return;
    }

    emu_key_t emu_key;
    emu_key.protocol = protocol;
    emu_key.id_length = id_len;
    memcpy(emu_key.id, id_bytes, id_len);
    emu_set_key(&emu_key);

    send_json(request, 200, "{\"success\":true,\"status\":\"emulating\"}");
}

static void handle_emulate_delete(AsyncWebServerRequest* request) {
    emu_clear_key();
    send_json(request, 200, "{\"success\":true,\"status\":\"stopped\"}");
}

static void handle_emulate_get(AsyncWebServerRequest* request) {
    bool active = emu_has_key();
    char json[256];
    if (active) {
        const emu_key_t* key = emu_get_key();
        const char* proto_name = protocol_to_string(key->protocol);
        snprintf(json, sizeof(json),
            "{\"active\":true,\"protocol\":\"%s\",\"id_length\":%u}",
            proto_name, key->id_length);
    } else {
        snprintf(json, sizeof(json), "{\"active\":false}");
    }
    send_json(request, 200, json);
}

static void handle_write_post(AsyncWebServerRequest* request) {
    if (!request->hasParam("body", true)) {
        send_json(request, 400, "{\"error\":\"Некорректные данные\"}");
        return;
    }

    String body = request->getParam("body", true)->value();
    int keyid_start = body.indexOf("\"keyId\"");
    int protocol_start = body.indexOf("\"protocol\"");
    int blank_start = body.indexOf("\"blankType\"");

    if (keyid_start < 0 || protocol_start < 0) {
        send_json(request, 400, "{\"error\":\"Некорректные данные\"}");
        return;
    }

    auto extract_string = [](const String& src, int pos) -> String {
        int colon = src.indexOf(':', pos);
        if (colon < 0) return "";
        int q1 = src.indexOf('"', colon + 1);
        if (q1 < 0) return "";
        int q2 = src.indexOf('"', q1 + 1);
        if (q2 < 0) return "";
        return src.substring(q1 + 1, q2);
    };

    String key_id = extract_string(body, keyid_start);
    String protocol_str = extract_string(body, protocol_start);
    String blank_str = (blank_start >= 0) ? extract_string(body, blank_start) : "";

    key_protocol_t protocol = PROTOCOL_UNKNOWN;
    if (protocol_str == "DS1990A") protocol = PROTOCOL_DS1990A;
    else if (protocol_str == "Cyfral") protocol = PROTOCOL_CYFRAL;
    else if (protocol_str == "Metakom") protocol = PROTOCOL_METAKOM;
    if (protocol == PROTOCOL_UNKNOWN) {
        send_json(request, 400, "{\"error\":\"Неизвестный протокол\"}");
        return;
    }

    blank_type_t blank = blank_type_for_protocol(protocol);
    if (blank_str.length() > 0) {
        blank = blank_type_from_string(blank_str.c_str());
    }

    if (key_id.length() == 0 || key_id.length() > IBUTTON_ID_MAX_BYTES * 2 ||
        (key_id.length() % 2) != 0) {
        send_json(request, 400, "{\"error\":\"Некорректная длина ID\"}");
        return;
    }

    uint8_t id_bytes[IBUTTON_ID_MAX_BYTES] = {0};
    uint8_t id_len = 0;
    for (size_t i = 0; i < key_id.length(); i += 2) {
        char hi_c = key_id[i];
        char lo_c = key_id[i + 1];
        auto hex_val = [](char ch) -> uint8_t {
            if (ch >= '0' && ch <= '9') return ch - '0';
            if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
            if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
            return 0xFF;
        };
        uint8_t hi = hex_val(hi_c);
        uint8_t lo = hex_val(lo_c);
        if (hi == 0xFF || lo == 0xFF) {
            send_json(request, 400, "{\"error\":\"ID содержит не hex-символы\"}");
            return;
        }
        id_bytes[id_len++] = (hi << 4) | lo;
    }

    if (id_len == 0) {
        send_json(request, 400, "{\"error\":\"Пустой ID ключа\"}");
        return;
    }

    const blank_info_t* blank_info = blank_type_get_info(blank);
    const uint8_t expected_id_length = protocol == PROTOCOL_METAKOM ? 4 : 8;
    if (blank_info == nullptr || blank_info->protocol != protocol) {
        send_json(request, 400, "{\"error\":\"Тип болванки не соответствует протоколу\"}");
        return;
    }
    if (id_len != expected_id_length) {
        send_json(request, 400, "{\"error\":\"Длина ID не соответствует протоколу\"}");
        return;
    }
    bool accepted = false;
    portENTER_CRITICAL(&api_state_mux);
    if (!writer_is_busy() && !pending_write_start && !write_start_processing &&
        !pending_read_start && !read_start_processing) {
        memcpy(pending_write_id, id_bytes, id_len);
        pending_write_id_length = id_len;
        pending_write_protocol = protocol;
        pending_write_blank = blank;
        pending_write_error = false;
        pending_write_start = true;
        accepted = true;
    }
    portEXIT_CRITICAL(&api_state_mux);

    if (!accepted) {
        send_json(request, 503, "{\"error\":\"Устройство занято\"}");
        return;
    }

    char json[256];
    snprintf(json, sizeof(json),
        "{\"success\":true,\"status\":\"queued\",\"writtenKeyId\":\"%s\",\"protocol\":\"%s\"}",
        key_id.c_str(), protocol_str.c_str());
    send_json(request, 202, json);
}

static void handle_write_status(AsyncWebServerRequest* request) {
    bool queued = false;
    bool start_error = false;
    portENTER_CRITICAL(&api_state_mux);
    queued = pending_write_start || write_start_processing;
    start_error = pending_write_error;
    portEXIT_CRITICAL(&api_state_mux);

    if (queued) {
        send_json(request, 200, "{\"state\":\"queued\",\"success\":false}");
        return;
    }
    if (start_error) {
        send_json(request, 200, "{\"state\":\"error\",\"success\":false,\"error\":\"Не удалось запустить запись\"}");
        return;
    }

    const write_result_t* result = writer_get_result();
    const char* state = "idle";
    switch (result->state) {
        case WRITE_PROGRAMMING: state = "programming"; break;
        case WRITE_VERIFYING: state = "verifying"; break;
        case WRITE_SUCCESS: state = "success"; break;
        case WRITE_ERROR: state = "error"; break;
        default: break;
    }

    if (result->state == WRITE_ERROR) {
        char json[256];
        snprintf(json, sizeof(json),
            "{\"state\":\"%s\",\"success\":false,\"error\":\"%s\"}",
            state, result->error_msg);
        send_json(request, 200, json);
        return;
    }

    char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
    char* p = id_hex;
    for (uint8_t i = 0; i < result->id_length; i++) {
        p += sprintf(p, "%02X", result->id[i]);
    }

    char json[256];
    snprintf(json, sizeof(json),
        "{\"state\":\"%s\",\"success\":%s,\"writtenKeyId\":\"%s\"}",
        state, result->state == WRITE_SUCCESS ? "true" : "false", id_hex);
    send_json(request, 200, json);
}

static void handle_blank_types(AsyncWebServerRequest* request) {
    String json = "[";
    for (int i = 0; i < BLANK_COUNT; i++) {
        if (i > 0) json += ",";
        const blank_info_t* info = blank_type_get_info((blank_type_t)i);
        if (info == NULL) continue;
        json += "{\"id\":\"";
        json += info->name;
        json += "\",\"name\":\"";
        json += info->name;
        json += "\",\"protocol\":\"";
        switch (info->protocol) {
            case PROTOCOL_CYFRAL:  json += "Cyfral"; break;
            case PROTOCOL_METAKOM: json += "Metakom"; break;
            default:               json += "DS1990A"; break;
        }
        json += "\"}";
    }
    json += "]";
    send_json(request, 200, json.c_str());
}

void web_server_init() {
    // The device is a self-contained access point. Do not start an unconfigured
    // STA connection: it adds background reconnect activity and can destabilize
    // AP availability on boards with marginal power or RF conditions.
    WiFi.persistent(false);
    WiFi.setSleep(false);
    WiFi.mode(WIFI_AP);
    WiFi.setAutoReconnect(false);
    IPAddress ap_ip(192, 168, 4, 1);
    IPAddress gateway(192, 168, 4, 1);
    IPAddress subnet(255, 255, 255, 0);
    WiFi.softAPConfig(ap_ip, gateway, subnet);
    const bool ap_ok = WiFi.softAP(AP_SSID, AP_PASS, 1, false, 4);
    IPAddress actual_ip = WiFi.softAPIP();
    snprintf(wifi_ip, sizeof(wifi_ip), "%d.%d.%d.%d", actual_ip[0], actual_ip[1], actual_ip[2], actual_ip[3]);
    Serial.printf("[WEB] AP start %s: SSID=%s IP=%s channel=1 clients=%u heap=%u largest=%u\\n",
        ap_ok ? "OK" : "FAILED", AP_SSID, wifi_ip, (unsigned)WiFi.softAPgetStationNum(),
        (unsigned)ESP.getFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));

    server.on("/api/health", HTTP_GET, handle_health);
    server.on("/api/health", HTTP_OPTIONS, send_cors);

    server.on("/api/read", HTTP_GET, handle_read);
    server.on("/api/read", HTTP_OPTIONS, send_cors);
    server.on("/api/read/start", HTTP_POST, handle_read_start);
    server.on("/api/read/start", HTTP_OPTIONS, send_cors);

    server.on("/api/keys", HTTP_GET, handle_keys_get);
    server.on("/api/keys", HTTP_POST, [](AsyncWebServerRequest* request) {
        handle_keys_post(request);
    });
    server.on("/api/keys", HTTP_OPTIONS, send_cors);

    server.on("/api/keys/", HTTP_GET, [](AsyncWebServerRequest* request) {
        handle_keys_get(request);
    });
    server.on("/api/keys/", HTTP_OPTIONS, send_cors);

    server.on("/api/keys/recent", HTTP_GET, handle_keys_recent);
    server.on("/api/keys/recent", HTTP_OPTIONS, send_cors);

    server.on("^\\/api\\/keys\\/([0-9a-zA-Z_]+)$", HTTP_GET, [](AsyncWebServerRequest* request) {
        handle_keys_get_one(request);
    });
    server.on("^\\/api\\/keys\\/([0-9a-zA-Z_]+)$", HTTP_DELETE, [](AsyncWebServerRequest* request) {
        handle_keys_delete(request);
    });
    server.on("^\\/api\\/keys\\/([0-9a-zA-Z_]+)$", HTTP_OPTIONS, send_cors);

    server.on("/api/emulate", HTTP_POST, [](AsyncWebServerRequest* request) {
        handle_emulate_post(request);
    });
    server.on("/api/emulate", HTTP_DELETE, handle_emulate_delete);
    server.on("/api/emulate", HTTP_GET, handle_emulate_get);
    server.on("/api/emulate", HTTP_OPTIONS, send_cors);

    server.on("/api/write", HTTP_POST, [](AsyncWebServerRequest* request) {
        handle_write_post(request);
    });
    server.on("/api/write", HTTP_OPTIONS, send_cors);
    server.on("/api/write/status", HTTP_GET, handle_write_status);
    server.on("/api/write/status", HTTP_OPTIONS, send_cors);

    server.on("/api/write/types", HTTP_GET, handle_blank_types);
    server.on("/api/write/types", HTTP_OPTIONS, send_cors);

    server.on("/api/battery", HTTP_GET, handle_battery);
    server.on("/api/battery", HTTP_OPTIONS, send_cors);

    server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
        AsyncWebServerResponse* response = request->beginResponse(200, "text/html", INDEX_HTML);
        response->addHeader("Access-Control-Allow-Origin", "*");
        request->send(response);
    });

    server.onNotFound([](AsyncWebServerRequest* request) {
        String path = request->url();
        if (path.startsWith("/api/")) {
            AsyncWebServerResponse* response = request->beginResponse(404, "application/json", "{\"error\":\"Not found\"}");
            response->addHeader("Access-Control-Allow-Origin", "*");
            request->send(response);
        } else {
            AsyncWebServerResponse* response = request->beginResponse(200, "text/html", INDEX_HTML);
            response->addHeader("Access-Control-Allow-Origin", "*");
            request->send(response);
        }
    });

    server.begin();
    server_started = true;
    last_wifi_health_check_ms = millis();
    last_wifi_diag_ms = millis();
    Serial.printf("[WEB] HTTP server started on http://%s\\n", wifi_ip);
}

void web_server_loop() {
    const uint32_t now = millis();
    if (now - last_wifi_health_check_ms >= 5000) {
        last_wifi_health_check_ms = now;
        const wifi_mode_t mode = WiFi.getMode();
        const bool ap_active = (mode == WIFI_AP || mode == WIFI_AP_STA) && WiFi.softAPIP()[0] != 0;
        if (!ap_active) {
            Serial.printf("[WEB] AP unavailable (mode=%d); attempting recovery #%lu\\n",
                (int)mode, (unsigned long)(wifi_recovery_count + 1));
            WiFi.mode(WIFI_AP);
            WiFi.setSleep(false);
            WiFi.softAPConfig(IPAddress(192,168,4,1), IPAddress(192,168,4,1), IPAddress(255,255,255,0));
            if (WiFi.softAP(AP_SSID, AP_PASS, 1, false, 4)) {
                ++wifi_recovery_count;
                Serial.printf("[WEB] AP recovered at http://%s\\n", WiFi.softAPIP().toString().c_str());
            } else {
                Serial.println("[WEB] AP recovery failed");
            }
        }
        if (!server_started) {
            server.begin();
            server_started = true;
            Serial.println("[WEB] HTTP server start retried");
        }
    }
    if (now - last_wifi_diag_ms >= 30000) {
        last_wifi_diag_ms = now;
        Serial.printf("[WEB] health: mode=%d ap_clients=%u heap=%u min_heap=%u largest_block=%u psram=%u recoveries=%lu\\n",
            (int)WiFi.getMode(), (unsigned)WiFi.softAPgetStationNum(),
            (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(),
            (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
            (unsigned)ESP.getFreePsram(), (unsigned long)wifi_recovery_count);
    }

    bool start_read = false;
    portENTER_CRITICAL(&api_state_mux);
    if (pending_read_start) {
        pending_read_start = false;
        read_start_processing = true;
        start_read = true;
    }
    portEXIT_CRITICAL(&api_state_mux);

    if (start_read) {
        ibutton_clear_last_result();
        ui_show_screen(SCREEN_READ);
        portENTER_CRITICAL(&api_state_mux);
        read_start_processing = false;
        portEXIT_CRITICAL(&api_state_mux);
    }

    bool start_write = false;
    uint8_t write_id[IBUTTON_ID_MAX_BYTES] = {0};
    uint8_t write_id_length = 0;
    key_protocol_t write_protocol = PROTOCOL_UNKNOWN;
    blank_type_t write_blank = BLANK_UNKNOWN;

    portENTER_CRITICAL(&api_state_mux);
    if (pending_write_start) {
        pending_write_start = false;
        write_start_processing = true;
        memcpy(write_id, pending_write_id, pending_write_id_length);
        write_id_length = pending_write_id_length;
        write_protocol = pending_write_protocol;
        write_blank = pending_write_blank;
        start_write = true;
    }
    portEXIT_CRITICAL(&api_state_mux);

    if (start_write) {
        writer_reset();
        bool started = writer_start_with_blank(write_id, write_id_length, write_protocol, write_blank);
        if (started) {
            ui_write_select_blank(write_blank);
            ui_show_screen(SCREEN_WRITE);
        }
        portENTER_CRITICAL(&api_state_mux);
        pending_write_error = !started;
        write_start_processing = false;
        portEXIT_CRITICAL(&api_state_mux);
    }

    if (!wifi_connected && WiFi.isConnected()) {
        wifi_connected = true;
        IPAddress ip = WiFi.localIP();
        snprintf(wifi_ip, sizeof(wifi_ip), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
        Serial.printf("WiFi connected: IP=%s\n", wifi_ip);
    }
}