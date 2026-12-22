#include "ui_screens.h"
#include <Arduino.h>
#include <Preferences.h>
#include <string.h>

static void configure_screen_root(lv_obj_t* screen);

// Generated from pinned Noto Sans sources by firmware/scripts/generate_fonts.py.
// Montserrat remains the fallback for LVGL symbol glyphs.
LV_FONT_DECLARE(ui_font_cyrillic_12);
LV_FONT_DECLARE(ui_font_cyrillic_14);
LV_FONT_DECLARE(ui_font_cyrillic_16);
LV_FONT_DECLARE(ui_font_cyrillic_18);
LV_FONT_DECLARE(ui_font_cyrillic_20);
LV_FONT_DECLARE(ui_font_cyrillic_28);

// Shared battery ADC reader — defined in main.cpp
extern int read_battery_percentage();

// Forward declaration — defined below in the "Search helpers" section.
static bool str_contains_ignore_case(const char* haystack, const char* needle);

static lv_obj_t* main_menu_screen = nullptr;
static lv_obj_t* read_screen = nullptr;
static lv_obj_t* emulate_screen = nullptr;
static lv_obj_t* write_screen = nullptr;
static lv_obj_t* library_screen = nullptr;
static lv_obj_t* save_key_screen = nullptr;
static lv_obj_t* blank_select_screen = nullptr;

static screen_id_t current_screen = SCREEN_NONE;

static blank_type_t selected_blank = BLANK_RW1990;

static lv_obj_t* read_status_label = nullptr;
static lv_obj_t* read_protocol_label = nullptr;
static lv_obj_t* read_id_label = nullptr;
static lv_obj_t* read_hint_label = nullptr;
static lv_obj_t* read_save_btn = nullptr;
static lv_obj_t* read_write_btn = nullptr;

static uint64_t last_key_seen_ms = 0;
static bool key_ever_detected = false;

static lv_timer_t* read_timer = nullptr;

static lv_obj_t* emu_status_label = nullptr;
static lv_obj_t* emu_protocol_label = nullptr;
static lv_obj_t* emu_id_label = nullptr;
static lv_obj_t* emu_indicator = nullptr;
static lv_obj_t* emu_stop_btn = nullptr;
static lv_obj_t* emu_key_list = nullptr;

static lv_obj_t* emu_library_btn = nullptr;
static lv_obj_t* emu_library_container = nullptr;
static lv_obj_t* emu_library_search_textarea = nullptr;
static lv_obj_t* emu_library_search_keyboard = nullptr;

static lv_timer_t* emu_timer = nullptr;

static lv_obj_t* write_status_label = nullptr;
static lv_obj_t* write_protocol_label = nullptr;
static lv_obj_t* write_id_label = nullptr;
static lv_obj_t* write_hint_label = nullptr;
static lv_obj_t* write_result_label = nullptr;
static lv_obj_t* write_action_btn = nullptr;
static lv_obj_t* write_blank_label = nullptr;
static lv_obj_t* write_blank_select_btn = nullptr;
static lv_obj_t* write_verify_btn = nullptr;
static lv_obj_t* write_verify_result_label = nullptr;
static uint8_t write_verify_key_id[IBUTTON_ID_MAX_BYTES];
static uint8_t write_start_id[IBUTTON_ID_MAX_BYTES] = {0};
static uint8_t write_verify_key_length = 0;

static lv_timer_t* write_timer = nullptr;

static key_storage_entry_t write_library_entry;
static bool write_source_is_library = false;
static lv_obj_t* write_library_select_btn = nullptr;
static lv_obj_t* write_library_list_container = nullptr;
static lv_obj_t* write_library_search_textarea = nullptr;
static lv_obj_t* write_library_search_keyboard = nullptr;

static lv_obj_t* library_list = nullptr;
// Persistent storage keeps event user_data valid and avoids a large loopTask stack frame.
static key_storage_entry_t library_entries[KEY_STORAGE_MAX_KEYS];
// Keep filtering indices out of loopTask's small stack; reused by library refresh.
static int library_visible_indices[KEY_STORAGE_MAX_KEYS];
// Shared scratch space for recent keys and the emulation/write library dialogs.
// These UI paths run sequentially, avoiding a full key-list allocation on loopTask's stack.
static key_storage_entry_t modal_library_entries[KEY_STORAGE_MAX_KEYS];
static lv_obj_t* library_status_label = nullptr;
static lv_obj_t* library_empty_label = nullptr;
static lv_obj_t* library_search_textarea = nullptr;
static lv_obj_t* library_search_keyboard = nullptr;

static lv_timer_t* library_timer = nullptr;

// Rebuild filtered lists after the LVGL button-matrix event has unwound.
// Synchronous lv_obj_clean()/recreation inside VALUE_CHANGED can exhaust the
// Arduino loopTask stack when the virtual keyboard is used for searching.
static void emu_library_refresh();
static void write_library_refresh();

static lv_timer_t* emu_search_debounce_timer = nullptr;
static lv_timer_t* library_search_debounce_timer = nullptr;
static lv_timer_t* write_search_debounce_timer = nullptr;

static void emu_search_debounce_cb(lv_timer_t* timer) {
    lv_timer_pause(timer);
    if (current_screen == SCREEN_EMULATE) emu_library_refresh();
}
static void library_search_debounce_cb(lv_timer_t* timer) {
    lv_timer_pause(timer);
    if (current_screen == SCREEN_LIBRARY) ui_library_refresh();
}
static void write_search_debounce_cb(lv_timer_t* timer) {
    lv_timer_pause(timer);
    if (current_screen == SCREEN_WRITE) write_library_refresh();
}
static void schedule_search_refresh(lv_timer_t** timer, lv_timer_cb_t callback) {
    if (*timer == nullptr) {
        *timer = lv_timer_create(callback, 180, nullptr);
        if (*timer == nullptr) return;
        lv_timer_pause(*timer);
    }
    lv_timer_reset(*timer);
    lv_timer_resume(*timer);
}

static lv_obj_t* save_name_textarea = nullptr;
static lv_obj_t* save_keyboard = nullptr;
static lv_obj_t* save_status_label = nullptr;
static lv_obj_t* save_protocol_label = nullptr;
static lv_obj_t* save_id_label = nullptr;

static key_read_result_t pending_save_key;

// ─── Battery indicator ─────────────────────────────────────────────

static lv_obj_t* battery_label = nullptr;
static lv_timer_t* battery_timer = nullptr;
static int battery_last_pct = -1;

// ─── Custom virtual keyboard with RU/EN layouts ──────────────────

typedef struct {
    lv_obj_t* ta;
    bool is_ru;
    bool is_upper;
    bool enabled;
} custom_kb_state_t;

// EN lowercase keyboard map
static const char* kb_en_lower_map[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
    "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "\n",
    "a", "s", "d", "f", "g", "h", "j", "k", "l", LV_SYMBOL_NEW_LINE, "\n",
    "ABC", "RU", "z", "x", "c", "v", "b", "n", "m", LV_SYMBOL_OK, ""
};

// EN uppercase keyboard map
static const char* kb_en_upper_map[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "\n",
    "A", "S", "D", "F", "G", "H", "J", "K", "L", LV_SYMBOL_NEW_LINE, "\n",
    "abc", "RU", "Z", "X", "C", "V", "B", "N", "M", LV_SYMBOL_OK, ""
};

// RU lowercase keyboard map
static const char* kb_ru_lower_map[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
    "й", "ц", "у", "к", "е", "н", "г", "ш", "щ", "з", "\n",
    "ф", "ы", "в", "а", "п", "р", "о", "л", "д", LV_SYMBOL_NEW_LINE, "\n",
    "ABC", "EN", "я", "ч", "с", "м", "и", "т", "ь", "б", "ю", LV_SYMBOL_OK, ""
};

// RU uppercase keyboard map
static const char* kb_ru_upper_map[] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
    "Й", "Ц", "У", "К", "Е", "Н", "Г", "Ш", "Щ", "З", "\n",
    "Ф", "Ы", "В", "А", "П", "Р", "О", "Л", "Д", LV_SYMBOL_NEW_LINE, "\n",
    "abc", "EN", "Я", "Ч", "С", "М", "И", "Т", "Ь", "Б", "Ю", LV_SYMBOL_OK, ""
};

static const char** kb_get_map(bool is_ru, bool is_upper) {
    if (is_ru && is_upper) return kb_ru_upper_map;
    if (is_ru) return kb_ru_lower_map;
    if (is_upper) return kb_en_upper_map;
    return kb_en_lower_map;
}

static void custom_kb_event_cb(lv_event_t* e) {
    lv_obj_t* kb = lv_event_get_target(e);
    custom_kb_state_t* state = (custom_kb_state_t*)lv_obj_get_user_data(kb);
    if (state == nullptr || state->ta == nullptr) return;

    uint32_t btn_id = lv_btnmatrix_get_selected_btn(kb);
    if (btn_id == LV_BTNMATRIX_BTN_NONE) return;

    const char* txt = lv_btnmatrix_get_btn_text(kb, btn_id);
    if (txt == nullptr) return;

    if (strcmp(txt, LV_SYMBOL_BACKSPACE) == 0) {
        lv_textarea_set_cursor_pos(state->ta, LV_TEXTAREA_CURSOR_LAST);
        lv_textarea_del_char(state->ta);
        return;
    }

    if (strcmp(txt, LV_SYMBOL_NEW_LINE) == 0) {
        if (lv_textarea_get_one_line(state->ta)) {
            lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
            lv_event_send(kb, LV_EVENT_READY, nullptr);
        }
        return;
    }

    if (strcmp(txt, LV_SYMBOL_OK) == 0) {
        lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
        lv_event_send(kb, LV_EVENT_READY, nullptr);
        return;
    }

    if (strcmp(txt, "RU") == 0 || strcmp(txt, "EN") == 0) {
        state->is_ru = !state->is_ru;
        const char** new_map = kb_get_map(state->is_ru, state->is_upper);
        lv_btnmatrix_set_map(kb, new_map);
        return;
    }

    if (strcmp(txt, "ABC") == 0 || strcmp(txt, "abc") == 0) {
        state->is_upper = !state->is_upper;
        const char** new_map = kb_get_map(state->is_ru, state->is_upper);
        lv_btnmatrix_set_map(kb, new_map);
        return;
    }

    lv_textarea_add_text(state->ta, txt);
}

static lv_obj_t* ui_create_keyboard(lv_obj_t* parent, lv_obj_t* textarea) {
    // The keyboard must be independent of screen content: placing it on the
    // top layer prevents lists, dialogs and screen objects from covering it.
    // Screen transitions explicitly hide the active keyboard.
    (void)parent;
    lv_obj_t* kb = lv_btnmatrix_create(lv_layer_top());
    lv_obj_set_size(kb, 320, 112);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, -2);
    lv_btnmatrix_set_map(kb, kb_en_lower_map);
    lv_obj_set_style_text_font(kb, &lv_font_montserrat_12, 0);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);

    custom_kb_state_t* s = (custom_kb_state_t*)malloc(sizeof(custom_kb_state_t));
    if (s == nullptr) {
        Serial.println("[UI] Virtual keyboard state allocation failed");
        return kb;
    }
    s->ta = textarea;
    s->is_ru = false;
    s->is_upper = false;
    s->enabled = true;
    lv_obj_set_user_data(kb, s);
    lv_obj_add_event_cb(kb, [](lv_event_t* e) {
        lv_obj_t* target = lv_event_get_target(e);
        custom_kb_state_t* state = (custom_kb_state_t*)lv_obj_get_user_data(target);
        if (state != nullptr) {
            free(state);
            lv_obj_set_user_data(target, nullptr);
        }
    }, LV_EVENT_DELETE, nullptr);

    lv_obj_add_event_cb(kb, custom_kb_event_cb, LV_EVENT_VALUE_CHANGED, nullptr);

    lv_obj_add_event_cb(textarea, [](lv_event_t* e) {
        lv_obj_t* k = (lv_obj_t*)lv_event_get_user_data(e);
        custom_kb_state_t* st = (custom_kb_state_t*)lv_obj_get_user_data(k);
        if (st == nullptr || !st->enabled) return;
        const char** map = kb_get_map(st->is_ru, st->is_upper);
        lv_btnmatrix_set_map(k, map);
        lv_obj_clear_flag(k, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(k);
    }, LV_EVENT_FOCUSED, kb);

    // Do not hide on TEXTAREA DEFOCUSED: tapping a key moves focus away from
    // the textarea in LVGL, but the keyboard must remain open for more input.
    // It is closed only by explicit OK/Enter or by the screen's close handler.

    return kb;
}

static bool settings_battery = true;
static bool settings_search = true;
static bool settings_keyboard = true;
static bool settings_language_en = false;

static const char* ui_translate(const char* ru) {
    if (!settings_language_en || ru == nullptr) return ru;
    if (strcmp(ru, "Главная") == 0) return "Home";
    if (strcmp(ru, "Эмулятор ключей iButton") == 0) return "iButton Key Emulator";
    if (strcmp(ru, "Чтение") == 0) return "Read";
    if (strcmp(ru, "Режим чтения") == 0) return "Read mode";
    if (strcmp(ru, "Ожидание ключа...") == 0) return "Waiting for key...";
    if (strcmp(ru, "Поднесите ключ к считывателю DS9092") == 0) return "Place a key on the DS9092 reader";
    if (strcmp(ru, "Сохранить") == 0) return "Save";
    if (strcmp(ru, "На запись") == 0) return "Write";
    if (strcmp(ru, "Режим эмуляции") == 0) return "Emulation mode";
    if (strcmp(ru, "Эмуляция") == 0) return "Emulation";
    if (strcmp(ru, "Выберите ключ для эмуляции") == 0) return "Select a key to emulate";
    if (strcmp(ru, "Библиотека") == 0) return "Library";
    if (strcmp(ru, "Библиотека ключей") == 0) return "Key library";
    if (strcmp(ru, "Поиск по названию...") == 0) return "Search by name...";
    if (strcmp(ru, "Выбрать из библиотеки") == 0) return "Choose from library";
    if (strcmp(ru, "Запись iButton-ключа") == 0) return "Write iButton key";
    if (strcmp(ru, "Введите ID ключа для записи") == 0) return "Enter key ID to write";
    if (strcmp(ru, "Тип болванки") == 0) return "Blank type";
    if (strcmp(ru, "Записать") == 0) return "Write";
    if (strcmp(ru, "Запись") == 0) return "Write";
    if (strcmp(ru, "Настройки") == 0) return "Settings";
    if (strcmp(ru, "Язык интерфейса") == 0) return "Interface language";
    if (strcmp(ru, "Индикатор батареи") == 0) return "Battery indicator";
    if (strcmp(ru, "Строка поиска") == 0) return "Search field";
    if (strcmp(ru, "Экранная клавиатура") == 0) return "On-screen keyboard";
    if (strcmp(ru, "Показывать уровень заряда на всех экранах") == 0) return "Show battery level on all screens";
    if (strcmp(ru, "Показывать поиск в библиотеке и модальных окнах") == 0) return "Show search in library and dialogs";
    if (strcmp(ru, "Показывать клавиатуру для ввода текста") == 0) return "Show the on-screen text keyboard";
    if (strcmp(ru, "Выберите язык интерфейса") == 0) return "Select interface language";
    if (strcmp(ru, "Сначала считайте ключ") == 0) return "Read a key first";
    if (strcmp(ru, "Ключ готов к записи") == 0) return "Key ready to write";
    if (strcmp(ru, "Ключ из библиотеки") == 0) return "Key from library";
    if (strcmp(ru, "Вставьте чистую таблетку в DS9092") == 0) return "Insert a blank key into DS9092";
    if (strcmp(ru, "Или выберите ключ из библиотеки") == 0) return "Or choose a key from the library";
    if (strcmp(ru, "Библиотека пуста") == 0) return "Library is empty";
    if (strcmp(ru, "Загрузка...") == 0) return "Loading...";
    if (strcmp(ru, "Ошибка") == 0) return "Error";
    if (strcmp(ru, "Повторить") == 0) return "Retry";
    if (strcmp(ru, "Удалить") == 0) return "Delete";
    if (strcmp(ru, "Отмена") == 0) return "Cancel";
    if (strcmp(ru, "Закрыть") == 0) return "Close";
    if (strcmp(ru, "Подтвердить") == 0) return "Confirm";
    if (strcmp(ru, "Выберите ключ") == 0) return "Select a key";
    if (strcmp(ru, "Нет сохранённых ключей") == 0) return "No saved keys";
    if (strcmp(ru, "Сохранить ключ") == 0) return "Save key";
    if (strcmp(ru, "Введите название ключа") == 0) return "Enter key name";
    if (strcmp(ru, "Название ключа") == 0) return "Key name";
    if (strcmp(ru, "Протокол") == 0) return "Protocol";
    if (strcmp(ru, "ID ключа") == 0) return "Key ID";
    if (strcmp(ru, "Ключ успешно сохранён") == 0) return "Key saved successfully";
    if (strcmp(ru, "Ошибка сохранения ключа") == 0) return "Failed to save key";
    if (strcmp(ru, "Эмуляция активна") == 0) return "Emulation active";
    if (strcmp(ru, "Остановить эмуляцию") == 0) return "Stop emulation";
    if (strcmp(ru, "Начать эмуляцию") == 0) return "Start emulation";
    if (strcmp(ru, "Считывание...") == 0) return "Reading...";
    if (strcmp(ru, "Ключ считан") == 0) return "Key read";
    if (strcmp(ru, "Неизвестный ключ") == 0) return "Unknown key";
    if (strcmp(ru, "Подключите ключ") == 0) return "Connect a key";
    if (strcmp(ru, "Назад") == 0) return "Back";
    return ru;
}

static lv_obj_t* settings_screen = nullptr;

static const char* SETTINGS_NAMESPACE = "ibutton_stng";
static const char* SETTINGS_KEY_BATTERY = "battery";
static const char* SETTINGS_KEY_SEARCH = "search";
static const char* SETTINGS_KEY_KEYBOARD = "keyboard";
static const char* SETTINGS_KEY_LANGUAGE = "language";

static void load_settings() {
    Preferences prefs;
    prefs.begin(SETTINGS_NAMESPACE, true);
    settings_battery = prefs.getBool(SETTINGS_KEY_BATTERY, true);
    settings_search = prefs.getBool(SETTINGS_KEY_SEARCH, true);
    settings_keyboard = prefs.getBool(SETTINGS_KEY_KEYBOARD, true);
    settings_language_en = prefs.getBool(SETTINGS_KEY_LANGUAGE, false);
    prefs.end();
}

static void save_settings() {
    Preferences prefs;
    prefs.begin(SETTINGS_NAMESPACE, false);
    prefs.putBool(SETTINGS_KEY_BATTERY, settings_battery);
    prefs.putBool(SETTINGS_KEY_SEARCH, settings_search);
    prefs.putBool(SETTINGS_KEY_KEYBOARD, settings_keyboard);
    prefs.putBool(SETTINGS_KEY_LANGUAGE, settings_language_en);
    prefs.end();
}

static void apply_battery_setting() {
    if (battery_label == nullptr) return;
    if (settings_battery) {
        lv_obj_clear_flag(battery_label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(battery_label, LV_OBJ_FLAG_HIDDEN);
    }
}

static void apply_search_setting() {
    if (library_search_textarea != nullptr) {
        if (settings_search) {
            lv_obj_clear_flag(library_search_textarea, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(library_search_textarea, LV_OBJ_FLAG_HIDDEN);
        }
    }
    if (emu_library_search_textarea != nullptr) {
        if (settings_search) {
            lv_obj_clear_flag(emu_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(emu_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
        }
    }
    if (write_library_search_textarea != nullptr) {
        if (settings_search) {
            lv_obj_clear_flag(write_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(write_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void apply_keyboard_setting() {
    lv_obj_t* kbs[] = {
        library_search_keyboard,
        emu_library_search_keyboard,
        write_library_search_keyboard,
        save_keyboard,
    };
    for (int i = 0; i < 4; i++) {
        if (kbs[i] == nullptr) continue;
        custom_kb_state_t* st = (custom_kb_state_t*)lv_obj_get_user_data(kbs[i]);
        if (st != nullptr) {
            st->enabled = settings_keyboard;
        }
        // Keep the keyboard hidden until its associated search/input field
        // receives focus. Enabling this setting permits opening it; it must
        // never force every screen's keyboard to remain visible.
        if (!settings_keyboard) {
            lv_obj_add_flag(kbs[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void apply_all_settings() {
    apply_battery_setting();
    apply_search_setting();
    apply_keyboard_setting();
}

static void settings_button_handler(lv_event_t* e) {
    (void)e;
    ui_show_screen(SCREEN_SETTINGS);
}

static void settings_toggle_handler(lv_event_t* e) {
    lv_obj_t* sw = (lv_obj_t*)lv_event_get_target(e);
    intptr_t setting_id = (intptr_t)lv_event_get_user_data(e);
    bool checked = lv_obj_has_state(sw, LV_STATE_CHECKED);

    switch (setting_id) {
        case 0:
            settings_battery = checked;
            save_settings();
            apply_battery_setting();
            break;
        case 1:
            settings_search = checked;
            save_settings();
            apply_search_setting();
            break;
        case 2:
            settings_keyboard = checked;
            save_settings();
            apply_keyboard_setting();
            break;
    }
}

static lv_obj_t* create_settings_toggle_row(lv_obj_t* parent, const char* label,
                                            const char* desc, bool value,
                                            intptr_t setting_id, int y) {
    lv_obj_t* label_lbl = lv_label_create(parent);
    lv_label_set_text(label_lbl, label);
    lv_obj_set_style_text_font(label_lbl, &ui_font_cyrillic_16, 0);
    lv_obj_set_style_text_color(label_lbl, lv_color_hex(0x212121), 0);
    lv_obj_set_pos(label_lbl, 12, y);

    lv_obj_t* desc_lbl = lv_label_create(parent);
    lv_label_set_text(desc_lbl, desc);
    lv_obj_set_style_text_font(desc_lbl, &ui_font_cyrillic_12, 0);
    lv_obj_set_style_text_color(desc_lbl, lv_color_hex(0x9E9E9E), 0);
    lv_obj_set_pos(desc_lbl, 12, y + 22);

    lv_obj_t* sw = lv_switch_create(parent);
    lv_obj_set_pos(sw, 260, y + 4);
    if (value) {
        lv_obj_add_state(sw, LV_STATE_CHECKED);
    }
    lv_obj_add_event_cb(sw, settings_toggle_handler, LV_EVENT_VALUE_CHANGED,
                        (void*)setting_id);

    return sw;
}

static void back_button_handler(lv_event_t* e) {
    ui_show_screen(SCREEN_MAIN_MENU);
}

static void read_button_handler(lv_event_t* e) {
    ui_show_screen(SCREEN_READ);
}

static void emulate_button_handler(lv_event_t* e) {
    ui_show_screen(SCREEN_EMULATE);
}

static void write_button_handler(lv_event_t* e) {
    ui_show_screen(SCREEN_WRITE);
}

static void library_button_handler(lv_event_t* e) {
    ui_show_screen(SCREEN_LIBRARY);
}

static lv_obj_t* create_back_button(lv_obj_t* parent) {
    lv_obj_t* btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 50, 36);
    lv_obj_set_pos(btn, 4, 4);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x555555), 0);
    lv_obj_set_style_radius(btn, 6, 0);

    lv_obj_t* label = lv_label_create(btn);
    lv_label_set_text(label, LV_SYMBOL_LEFT " Назад");
    lv_obj_center(label);

    lv_obj_add_event_cb(btn, back_button_handler, LV_EVENT_CLICKED, nullptr);
    return btn;
}

static lv_obj_t* create_menu_button(lv_obj_t* parent, const char* symbol, const char* text,
                                    lv_color_t color, int x, int y, int w, int h,
                                    lv_event_cb_t handler) {
    lv_obj_t* btn = lv_btn_create(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_style_bg_color(btn, color, 0);
    lv_obj_set_style_radius(btn, 12, 0);
    lv_obj_set_style_shadow_width(btn, 8, 0);
    lv_obj_set_style_shadow_ofs_y(btn, 3, 0);
    lv_obj_set_style_shadow_color(btn, lv_color_hex(0x000000), 0);
    lv_obj_set_style_shadow_opa(btn, 30, 0);

    lv_obj_t* symbol_label = lv_label_create(btn);
    lv_label_set_text(symbol_label, symbol);
    // LVGL built-in Montserrat provides the symbol glyphs; the generated
    // Noto font is used only for the Russian/English caption below.
    lv_obj_set_style_text_font(symbol_label, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_color(symbol_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(symbol_label, LV_ALIGN_TOP_MID, 0, 5);

    lv_obj_t* text_label = lv_label_create(btn);
    lv_label_set_text(text_label, ui_translate(text));
    lv_obj_set_width(text_label, w - 8);
    lv_label_set_long_mode(text_label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(text_label, &ui_font_cyrillic_14, 0);
    lv_obj_set_style_text_color(text_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_align(text_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(text_label, LV_ALIGN_BOTTOM_MID, 0, -5);

    lv_obj_add_event_cb(btn, handler, LV_EVENT_CLICKED, nullptr);
    return btn;
}

// ─── Read screen timer callback ───────────────────────────────────

static void read_save_handler(lv_event_t* e) {
    (void)e;
    key_read_result_t result = ibutton_get_last_result();
    if (!result.valid) return;

    pending_save_key = result;
    ui_show_screen(SCREEN_SAVE_KEY);
}

static void read_write_handler(lv_event_t* e) {
    (void)e;
    write_source_is_library = false;
    ui_show_screen(SCREEN_WRITE);
}

static void read_timer_cb(lv_timer_t* timer) {
    (void)timer;

    if (current_screen != SCREEN_READ) return;

    key_read_result_t result = ibutton_get_current_result();

    uint64_t now = millis();

    if (result.valid) {
        last_key_seen_ms = now;
        key_ever_detected = true;

        lv_label_set_text(read_status_label, ui_translate("Ключ обнаружен!"));
        lv_obj_set_style_text_color(read_status_label, lv_color_hex(0x2E7D32), 0);

        char protocol_buf[32];
        snprintf(protocol_buf, sizeof(protocol_buf), "Протокол: %s",
                 protocol_to_string(result.protocol));
        lv_label_set_text(read_protocol_label, protocol_buf);

        char id_buf[32];
        snprintf(id_buf, sizeof(id_buf), "ID: %s", result.id_str);
        lv_label_set_text(read_id_label, id_buf);

        lv_label_set_text(read_hint_label, ui_translate("Ключ можно убрать"));

        lv_obj_clear_flag(read_save_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(read_write_btn, LV_OBJ_FLAG_HIDDEN);
    } else if (key_ever_detected && (now - last_key_seen_ms < 2000)) {
        lv_label_set_text(read_status_label, ui_translate("Ключ убран"));
        lv_obj_set_style_text_color(read_status_label, lv_color_hex(0x757575), 0);
    } else if (key_ever_detected && (now - last_key_seen_ms < 5000)) {
        lv_label_set_text(read_status_label, ui_translate("Последний ключ"));
        lv_obj_set_style_text_color(read_status_label, lv_color_hex(0x9E9E9E), 0);

        lv_label_set_text(read_hint_label, ui_translate("Поднесите ключ к считывателю DS9092"));
    } else {
        lv_label_set_text(read_status_label, ui_translate("Ожидание ключа..."));
        lv_obj_set_style_text_color(read_status_label, lv_color_hex(0x1565C0), 0);

        lv_label_set_text(read_protocol_label, ui_translate(""));
        lv_label_set_text(read_id_label, ui_translate(""));
        lv_label_set_text(read_hint_label, ui_translate("Поднесите ключ к считывателю DS9092"));

lv_obj_add_flag(read_save_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(read_write_btn, LV_OBJ_FLAG_HIDDEN);

        key_ever_detected = false;
    }
}

// ─── Emulation screen handlers ────────────────────────────────────

static void emu_stop_handler(lv_event_t* e) {
    (void)e;
    ui_emulate_stop();
}

static void emu_select_key_handler(lv_event_t* e) {
    const emu_key_t* key = (const emu_key_t*)lv_event_get_user_data(e);
    if (key != nullptr) {
        ui_emulate_set_key(key);
    }
}

static void emu_library_refresh() {
    if (emu_library_container == nullptr) return;

    lv_obj_clean(emu_library_container);

    if (!key_storage_available()) {
        lv_obj_t* unavailable = lv_label_create(emu_library_container);
        lv_label_set_text(unavailable, ui_translate("Хранилище недоступно"));
        lv_obj_set_style_text_font(unavailable, &ui_font_cyrillic_12, 0);
        lv_obj_center(unavailable);
        return;
    }
    int count = key_storage_load_all(modal_library_entries, KEY_STORAGE_MAX_KEYS);

    const char* search_text = "";
    if (emu_library_search_textarea != nullptr) {
        search_text = lv_textarea_get_text(emu_library_search_textarea);
    }
    bool has_search = (strlen(search_text) > 0);

    if (count == 0) {
        lv_obj_t* empty_lbl = lv_label_create(emu_library_container);
        lv_label_set_text(empty_lbl, ui_translate("Библиотека пуста."));
        lv_obj_set_style_text_font(empty_lbl, &ui_font_cyrillic_12, 0);
        lv_obj_set_style_text_color(empty_lbl, lv_color_hex(0x9E9E9E), 0);
        lv_obj_align(empty_lbl, LV_ALIGN_CENTER, 0, 0);
        lv_obj_set_height(emu_library_container, 60);
        lv_obj_clear_flag(emu_library_container, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    int y_offset = 4;
    const int row_h = 32;
    int display_count = 0;

    for (int i = 0; i < count; i++) {
        if (!has_search || str_contains_ignore_case(modal_library_entries[i].name, search_text)) {
            if (display_count >= KEY_STORAGE_MAX_KEYS) break;
            library_visible_indices[display_count] = i;
            display_count++;
        }
    }

    if (display_count == 0) {
        lv_obj_t* empty_lbl = lv_label_create(emu_library_container);
        lv_label_set_text(empty_lbl, ui_translate("Ничего не найдено"));
        lv_obj_set_style_text_font(empty_lbl, &ui_font_cyrillic_12, 0);
        lv_obj_set_style_text_color(empty_lbl, lv_color_hex(0x9E9E9E), 0);
        lv_obj_align(empty_lbl, LV_ALIGN_CENTER, 0, 0);
        lv_obj_set_height(emu_library_container, 60);
        lv_obj_clear_flag(emu_library_container, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    for (int row_idx = 0; row_idx < display_count; row_idx++) {
        key_storage_entry_t* entry = &modal_library_entries[library_visible_indices[row_idx]];

        lv_obj_t* btn = lv_btn_create(emu_library_container);
        lv_obj_set_size(btn, 270, row_h - 2);
        lv_obj_set_pos(btn, 6, y_offset + row_idx * row_h);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0xE8EAF6), 0);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0xC5CAE9), LV_STATE_PRESSED);
        lv_obj_set_style_radius(btn, 6, 0);
        lv_obj_set_style_text_color(btn, lv_color_hex(0x1A237E), 0);

        char label_buf[80];
        char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
        char* p = id_hex;
        for (uint8_t j = 0; j < entry->id_length; j++) {
            p += sprintf(p, "%02X", entry->id[j]);
        }
        snprintf(label_buf, sizeof(label_buf), "%s — %s",
                 entry->name, id_hex);

        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, label_buf);
        lv_obj_set_style_text_font(lbl, &ui_font_cyrillic_12, 0);
        lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 6, 0);

        emu_key_t* emu_key = (emu_key_t*)malloc(sizeof(emu_key_t));
        emu_key->protocol = entry->protocol;
        emu_key->id_length = entry->id_length;
        memcpy(emu_key->id, entry->id, entry->id_length);

        lv_obj_add_event_cb(btn, emu_select_key_handler, LV_EVENT_CLICKED, (void*)emu_key);
    }

    lv_obj_set_height(emu_library_container, display_count * row_h + 8);
    lv_obj_clear_flag(emu_library_container, LV_OBJ_FLAG_HIDDEN);
}

static void emu_library_search_handler(lv_event_t* e) {
    (void)e;
    schedule_search_refresh(&emu_search_debounce_timer, emu_search_debounce_cb);
}

static void emu_open_library_handler(lv_event_t* e) {
    (void)e;

    if (emu_key_list != nullptr) {
        lv_obj_add_flag(emu_key_list, LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_add_flag(emu_status_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(emu_protocol_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(emu_id_label, LV_OBJ_FLAG_HIDDEN);

    if (emu_library_search_textarea != nullptr) {
        lv_textarea_set_text(emu_library_search_textarea, "");
        if (settings_search) {
            lv_obj_clear_flag(emu_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
        }
    }

    emu_library_refresh();
}

void ui_emulate_set_key(const emu_key_t* key) {
    emu_set_key(key);

    char buf[64];
    snprintf(buf, sizeof(buf), "Эмуляция: %s", protocol_to_string(key->protocol));
    lv_label_set_text(emu_status_label, buf);
    lv_obj_set_style_text_color(emu_status_label, lv_color_hex(0x2E7D32), 0);

    char id_buf[32];
    char* p = id_buf;
    for (uint8_t i = 0; i < key->id_length; i++) {
        if (i > 0) *p++ = ':';
        p += sprintf(p, "%02X", key->id[i]);
    }
    *p = '\0';
    lv_label_set_text(emu_id_label, id_buf);
    lv_label_set_text(emu_protocol_label, ui_translate(""));

    lv_obj_set_style_bg_color(emu_indicator, lv_color_hex(0x00C853), 0);

    lv_obj_t* stop_label = lv_label_create(emu_stop_btn);
    lv_label_set_text(stop_label, LV_SYMBOL_STOP " Стоп");
    lv_obj_center(stop_label);

    lv_obj_clear_flag(emu_stop_btn, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(emu_indicator, LV_OBJ_FLAG_HIDDEN);

    if (emu_key_list != nullptr) {
        lv_obj_add_flag(emu_key_list, LV_OBJ_FLAG_HIDDEN);
    }
    if (emu_library_container != nullptr) {
        lv_obj_add_flag(emu_library_container, LV_OBJ_FLAG_HIDDEN);
    }
    if (emu_library_search_textarea != nullptr) {
        lv_obj_add_flag(emu_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
    }
    if (emu_library_search_keyboard != nullptr) {
        lv_obj_add_flag(emu_library_search_keyboard, LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_clear_flag(emu_status_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(emu_protocol_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(emu_id_label, LV_OBJ_FLAG_HIDDEN);

    configure_screen_root(emulate_screen);

    lv_obj_t* back = create_back_button(emulate_screen);
    (void)back;
}

void ui_emulate_stop() {
    emu_clear_key();

    lv_label_set_text(emu_status_label, ui_translate("Эмуляция остановлена"));
    lv_obj_set_style_text_color(emu_status_label, lv_color_hex(0x757575), 0);
    lv_label_set_text(emu_id_label, ui_translate(""));
    lv_label_set_text(emu_protocol_label, ui_translate(""));

    lv_obj_add_flag(emu_stop_btn, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(emu_indicator, LV_OBJ_FLAG_HIDDEN);

    if (emu_key_list != nullptr) {
        lv_obj_clear_flag(emu_key_list, LV_OBJ_FLAG_HIDDEN);
    }
    if (emu_library_container != nullptr) {
        lv_obj_add_flag(emu_library_container, LV_OBJ_FLAG_HIDDEN);
    }
    if (emu_library_search_textarea != nullptr) {
        lv_obj_add_flag(emu_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
    }
    if (emu_library_search_keyboard != nullptr) {
        lv_obj_add_flag(emu_library_search_keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_clear_flag(emu_status_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(emu_protocol_label, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(emu_id_label, LV_OBJ_FLAG_HIDDEN);
}

// ─── Emulation screen timer callback ──────────────────────────────

static void emu_timer_cb(lv_timer_t* timer) {
    (void)timer;

    if (current_screen != SCREEN_EMULATE) return;

    if (emu_has_key()) {
        static bool blink_on = false;
        blink_on = !blink_on;
        lv_color_t c = blink_on ? lv_color_hex(0x00E676) : lv_color_hex(0x00C853);
        lv_obj_set_style_bg_color(emu_indicator, c, 0);
    }
}

// ─── Library screen handlers ──────────────────────────────────────

static void library_select_emu_handler(lv_event_t* e) {
    const key_storage_entry_t* entry = (const key_storage_entry_t*)lv_event_get_user_data(e);
    if (entry == nullptr) return;

    emu_key_t emu_key;
    emu_key.protocol = entry->protocol;
    emu_key.id_length = entry->id_length;
    memcpy(emu_key.id, entry->id, entry->id_length);

    ui_emulate_set_key(&emu_key);
}

static void library_write_handler(lv_event_t* e) {
    const key_storage_entry_t* entry = (const key_storage_entry_t*)lv_event_get_user_data(e);
    if (entry == nullptr) return;

    write_source_is_library = true;
    write_library_entry = *entry;
    ui_show_screen(SCREEN_WRITE);
}

static void library_delete_handler(lv_event_t* e) {
    const key_storage_entry_t* entry = (const key_storage_entry_t*)lv_event_get_user_data(e);
    if (entry == nullptr) return;

    key_storage_delete(entry->index);
    ui_library_refresh();
}

// ─── Search helpers ────────────────────────────────────────────────

static bool str_contains_ignore_case(const char* haystack, const char* needle) {
    size_t needle_len = strlen(needle);
    size_t haystack_len = strlen(haystack);
    if (needle_len == 0) return true;
    if (needle_len > haystack_len) return false;
    for (size_t i = 0; i + needle_len <= haystack_len; i++) {
        bool match = true;
        for (size_t j = 0; j < needle_len; j++) {
            char a = haystack[i + j];
            char b = needle[j];
            if (a >= 'A' && a <= 'Z') a += 32;
            if (b >= 'A' && b <= 'Z') b += 32;
            if (a != b) { match = false; break; }
        }
        if (match) return true;
    }
    return false;
}

static void library_search_handler(lv_event_t* e) {
    (void)e;
    schedule_search_refresh(&library_search_debounce_timer, library_search_debounce_cb);
}

// ─── Library screen refresh ───────────────────────────────────────

void ui_library_refresh() {
    if (library_list == nullptr) return;

    lv_obj_clean(library_list);

    if (!key_storage_available()) {
        lv_obj_t* unavailable = lv_label_create(library_list);
        lv_label_set_text(unavailable, ui_translate("Хранилище недоступно"));
        lv_obj_set_style_text_font(unavailable, &ui_font_cyrillic_14, 0);
        lv_obj_set_style_text_color(unavailable, lv_color_hex(0x9E9E9E), 0);
        lv_obj_center(unavailable);
        if (library_status_label != nullptr) {
            lv_label_set_text(library_status_label, ui_translate("Хранилище недоступно"));
        }
        return;
    }

    int count = key_storage_load_all(library_entries, KEY_STORAGE_MAX_KEYS);

    const char* search_text = "";
    if (library_search_textarea != nullptr) {
        search_text = lv_textarea_get_text(library_search_textarea);
    }
    bool has_search = (strlen(search_text) > 0);

    if (count == 0) {
        lv_obj_t* empty_lbl = lv_label_create(library_list);
        lv_label_set_text(empty_lbl, ui_translate("Библиотека пуста.\nСохраните ключ через экран чтения."));
        lv_obj_set_style_text_font(empty_lbl, &ui_font_cyrillic_14, 0);
        lv_obj_set_style_text_color(empty_lbl, lv_color_hex(0x9E9E9E), 0);
        lv_obj_align(empty_lbl, LV_ALIGN_CENTER, 0, 0);

        if (library_empty_label != nullptr) {
            lv_obj_clear_flag(library_empty_label, LV_OBJ_FLAG_HIDDEN);
        }
        if (library_status_label != nullptr) {
            lv_label_set_text(library_status_label, ui_translate("Нет сохранённых ключей"));
        }
        return;
    }

    if (library_empty_label != nullptr) {
        lv_obj_add_flag(library_empty_label, LV_OBJ_FLAG_HIDDEN);
    }

    int display_count = 0;
    for (int i = 0; i < count; i++) {
        if (!has_search || str_contains_ignore_case(library_entries[i].name, search_text)) {
            if (display_count >= KEY_STORAGE_MAX_KEYS) break;
            library_visible_indices[display_count] = i;
            display_count++;
        }
    }

    if (library_status_label != nullptr) {
        if (has_search) {
            char buf[48];
            snprintf(buf, sizeof(buf), "Найдено: %d из %d", display_count, count);
            lv_label_set_text(library_status_label, buf);
        } else {
            char count_buf[32];
            snprintf(count_buf, sizeof(count_buf), "Ключей: %d", count);
            lv_label_set_text(library_status_label, count_buf);
        }
    }

    if (display_count == 0) {
        lv_obj_t* empty_lbl = lv_label_create(library_list);
        lv_label_set_text(empty_lbl, ui_translate("Ничего не найдено"));
        lv_obj_set_style_text_font(empty_lbl, &ui_font_cyrillic_14, 0);
        lv_obj_set_style_text_color(empty_lbl, lv_color_hex(0x9E9E9E), 0);
        lv_obj_align(empty_lbl, LV_ALIGN_CENTER, 0, 0);
        return;
    }

    for (int row_idx = 0; row_idx < display_count; row_idx++) {
        key_storage_entry_t* entry = &library_entries[library_visible_indices[row_idx]];

        lv_obj_t* row = lv_btn_create(library_list);
        lv_obj_set_size(row, 290, 44);
        lv_obj_set_pos(row, 2, 2 + row_idx * 48);
        lv_obj_set_style_bg_color(row, lv_color_hex(0xF5F5F5), 0);
        lv_obj_set_style_bg_color(row, lv_color_hex(0xE0E0E0), LV_STATE_PRESSED);
        lv_obj_set_style_radius(row, 6, 0);
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_color(row, lv_color_hex(0xE0E0E0), 0);

        char name_buf[36];
        snprintf(name_buf, sizeof(name_buf), "%s", entry->name);
        lv_obj_t* name_lbl = lv_label_create(row);
        lv_label_set_text(name_lbl, name_buf);
        lv_obj_set_style_text_font(name_lbl, &ui_font_cyrillic_14, 0);
        lv_obj_set_style_text_color(name_lbl, lv_color_hex(0x1A237E), 0);
        lv_obj_align(name_lbl, LV_ALIGN_TOP_LEFT, 8, 4);

        char info_buf[48];
        char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
        char* p = id_hex;
        for (uint8_t j = 0; j < entry->id_length; j++) {
            p += sprintf(p, "%02X", entry->id[j]);
        }
        snprintf(info_buf, sizeof(info_buf), "%s %s",
                 protocol_to_string(entry->protocol), id_hex);
        lv_obj_t* info_lbl = lv_label_create(row);
        lv_label_set_text(info_lbl, info_buf);
        lv_obj_set_style_text_font(info_lbl, &ui_font_cyrillic_12, 0);
        lv_obj_set_style_text_color(info_lbl, lv_color_hex(0x757575), 0);
        lv_obj_align(info_lbl, LV_ALIGN_BOTTOM_LEFT, 8, -4);

        lv_obj_t* write_btn = lv_btn_create(row);
        lv_obj_set_size(write_btn, 60, 26);
        lv_obj_align(write_btn, LV_ALIGN_RIGHT_MID, -34, 0);
        lv_obj_set_style_bg_color(write_btn, lv_color_hex(0xE65100), 0);
        lv_obj_set_style_radius(write_btn, 6, 0);

        lv_obj_t* write_label = lv_label_create(write_btn);
        lv_label_set_text(write_label, ui_translate("Записать"));
        lv_obj_center(write_label);
        lv_obj_set_style_text_font(write_label, &ui_font_cyrillic_12, 0);

        lv_obj_t* del_btn = lv_btn_create(row);
        lv_obj_set_size(del_btn, 24, 24);
        lv_obj_align(del_btn, LV_ALIGN_RIGHT_MID, -4, 0);
        lv_obj_set_style_bg_color(del_btn, lv_color_hex(0xEF5350), 0);
        lv_obj_set_style_radius(del_btn, LV_RADIUS_CIRCLE, 0);

        lv_obj_t* del_label = lv_label_create(del_btn);
        lv_label_set_text(del_label, LV_SYMBOL_CLOSE);
        lv_obj_center(del_label);

        lv_obj_add_event_cb(row, library_select_emu_handler, LV_EVENT_CLICKED, (void*)entry);
        lv_obj_add_event_cb(write_btn, library_write_handler, LV_EVENT_CLICKED, (void*)entry);
        lv_obj_add_event_cb(del_btn, library_delete_handler, LV_EVENT_CLICKED, (void*)entry);
    }

    lv_obj_set_height(library_list, display_count * 48 + 4);
}

// ─── Library screen timer callback ────────────────────────────────

static void library_timer_cb(lv_timer_t* timer) {
    (void)timer;
}

// ─── Save key screen handlers ─────────────────────────────────────

static void save_cancel_handler(lv_event_t* e) {
    (void)e;
    ui_show_screen(SCREEN_READ);
}

static void save_confirm_handler(lv_event_t* e) {
    (void)e;

    if (save_name_textarea == nullptr) return;

    const char* name = lv_textarea_get_text(save_name_textarea);
    if (strlen(name) == 0) {
        lv_label_set_text(save_status_label, ui_translate("Введите название ключа"));
        lv_obj_set_style_text_color(save_status_label, lv_color_hex(0xC62828), 0);
        return;
    }

    bool ok = key_storage_save(name, pending_save_key.protocol,
                              pending_save_key.id, pending_save_key.id_length);

    if (ok) {
        lv_label_set_text(save_status_label, ui_translate("Сохранено!"));
        lv_obj_set_style_text_color(save_status_label, lv_color_hex(0x2E7D32), 0);
        lv_obj_add_flag(save_keyboard, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(save_name_textarea, LV_OBJ_FLAG_HIDDEN);
        ui_library_refresh();
    } else {
        lv_label_set_text(save_status_label, ui_translate("Ошибка SD-карты"));
        lv_obj_set_style_text_color(save_status_label, lv_color_hex(0xC62828), 0);
    }
}

// Top-level LVGL screens are fixed to the 320x240 panel. Scrollable child
// lists keep their own scrollbars; the screen itself must never scroll.
static void configure_screen_root(lv_obj_t* screen) {
    if (screen == nullptr) return;
    lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
}

static void configure_screen_root(lv_obj_t* screen);

// ─── Screen creation functions ────────────────────────────────────

void ui_create_main_menu() {
    if (main_menu_screen != nullptr) {
        lv_obj_clean(main_menu_screen);
    } else {
        main_menu_screen = lv_obj_create(nullptr);
        lv_obj_set_style_bg_color(main_menu_screen, lv_color_hex(0xF5F5F5), 0);
    }

    // The main menu is a fixed 320x240 layout; it must not expose LVGL's
    // default scroll indicator or become scrollable because of child bounds.
    lv_obj_set_scrollbar_mode(main_menu_screen, LV_SCROLLBAR_MODE_OFF);
    lv_obj_clear_flag(main_menu_screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* title_bar = lv_obj_create(main_menu_screen);
    lv_obj_set_size(title_bar, 320, 40);
    lv_obj_set_pos(title_bar, 0, 0);
    lv_obj_set_style_bg_color(title_bar, lv_color_hex(0x1A237E), 0);
    lv_obj_set_style_radius(title_bar, 0, 0);
    lv_obj_set_style_border_width(title_bar, 0, 0);

    lv_obj_t* title = lv_label_create(title_bar);
    lv_label_set_text(title, ui_translate("Эмулятор ключей iButton"));
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(title, &ui_font_cyrillic_16, 0);
    lv_obj_center(title);

    const int margin = 10;
    const int gap = 6;
    const int y_start = 46;
    const int btn_w = (320 - margin * 2 - gap) / 2;
    // Three rows keep all five primary destinations large and reachable on
    // the 320x240 display. Settings spans the last row for a balanced layout.
    const int btn_h = (240 - y_start - margin - gap * 2) / 3;

    const int x1 = margin;
    const int x2 = margin + btn_w + gap;
    const int y1 = y_start;
    const int y2 = y_start + btn_h + gap;
    const int y3 = y2 + btn_h + gap;

    create_menu_button(main_menu_screen, LV_SYMBOL_DOWNLOAD, "Чтение",
                       lv_color_hex(0x1D4ED8), x1, y1, btn_w, btn_h,
                       read_button_handler);

    create_menu_button(main_menu_screen, LV_SYMBOL_PLAY, "Эмуляция",
                       lv_color_hex(0x0F766E), x2, y1, btn_w, btn_h,
                       emulate_button_handler);

    create_menu_button(main_menu_screen, LV_SYMBOL_EDIT, "Запись",
                       lv_color_hex(0x2563EB), x1, y2, btn_w, btn_h,
                       write_button_handler);

    create_menu_button(main_menu_screen, LV_SYMBOL_LIST, "Библиотека",
                       lv_color_hex(0x0E7490), x2, y2, btn_w, btn_h,
                       library_button_handler);

    create_menu_button(main_menu_screen, LV_SYMBOL_SETTINGS, "Настройки",
                       lv_color_hex(0x334155), x1, y3, 320 - margin * 2, btn_h,
                       settings_button_handler);
}

void ui_create_read_screen() {
    if (read_screen != nullptr) {
        lv_obj_clean(read_screen);
    } else {
        read_screen = lv_obj_create(nullptr);
        lv_obj_set_style_bg_color(read_screen, lv_color_hex(0xFFFFFF), 0);
    }

    configure_screen_root(read_screen);

    lv_obj_t* back = create_back_button(read_screen);
    (void)back;

    read_status_label = lv_label_create(read_screen);
    lv_label_set_text(read_status_label, ui_translate("Ожидание ключа..."));
    lv_obj_set_style_text_font(read_status_label, &ui_font_cyrillic_20, 0);
    lv_obj_set_style_text_color(read_status_label, lv_color_hex(0x1565C0), 0);
    lv_obj_align(read_status_label, LV_ALIGN_CENTER, 0, -55);

    read_protocol_label = lv_label_create(read_screen);
    lv_label_set_text(read_protocol_label, ui_translate(""));
    lv_obj_set_style_text_font(read_protocol_label, &ui_font_cyrillic_16, 0);
    lv_obj_set_style_text_color(read_protocol_label, lv_color_hex(0x424242), 0);
    lv_obj_align(read_protocol_label, LV_ALIGN_CENTER, 0, -20);

    read_id_label = lv_label_create(read_screen);
    lv_label_set_text(read_id_label, ui_translate(""));
    lv_obj_set_style_text_font(read_id_label, &ui_font_cyrillic_18, 0);
    lv_obj_set_style_text_color(read_id_label, lv_color_hex(0x1A237E), 0);
    lv_obj_align(read_id_label, LV_ALIGN_CENTER, 0, 10);

    read_hint_label = lv_label_create(read_screen);
    lv_label_set_text(read_hint_label, ui_translate("Поднесите ключ к считывателю DS9092"));
    lv_obj_set_style_text_font(read_hint_label, &ui_font_cyrillic_12, 0);
    lv_obj_set_style_text_color(read_hint_label, lv_color_hex(0x9E9E9E), 0);
    lv_obj_align(read_hint_label, LV_ALIGN_CENTER, 0, 50);

    read_save_btn = lv_btn_create(read_screen);
    lv_obj_set_size(read_save_btn, 130, 36);
    lv_obj_align(read_save_btn, LV_ALIGN_CENTER, -70, 85);
    lv_obj_set_style_bg_color(read_save_btn, lv_color_hex(0x1565C0), 0);
    lv_obj_set_style_radius(read_save_btn, 8, 0);

    lv_obj_t* save_label = lv_label_create(read_save_btn);
    lv_label_set_text(save_label, ui_translate("Сохранить"));
    lv_obj_center(save_label);

    lv_obj_add_flag(read_save_btn, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(read_save_btn, read_save_handler, LV_EVENT_CLICKED, nullptr);

    read_write_btn = lv_btn_create(read_screen);
    lv_obj_set_size(read_write_btn, 110, 36);
    lv_obj_align(read_write_btn, LV_ALIGN_CENTER, 60, 85);
    lv_obj_set_style_bg_color(read_write_btn, lv_color_hex(0xE65100), 0);
    lv_obj_set_style_radius(read_write_btn, 8, 0);

    lv_obj_t* write_label = lv_label_create(read_write_btn);
    lv_label_set_text(write_label, ui_translate("На запись"));
    lv_obj_center(write_label);

    lv_obj_add_flag(read_write_btn, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(read_write_btn, read_write_handler, LV_EVENT_CLICKED, nullptr);
}

void ui_create_emulate_screen() {
    if (emulate_screen != nullptr) {
        lv_obj_clean(emulate_screen);
    } else {
        emulate_screen = lv_obj_create(nullptr);
        lv_obj_set_style_bg_color(emulate_screen, lv_color_hex(0xFFFFFF), 0);
    }

    lv_obj_t* back = create_back_button(emulate_screen);
    (void)back;

    lv_obj_t* title = lv_label_create(emulate_screen);
    lv_label_set_text(title, ui_translate("Режим эмуляции"));
    lv_obj_set_style_text_font(title, &ui_font_cyrillic_20, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x1A237E), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    emu_indicator = lv_obj_create(emulate_screen);
    lv_obj_set_size(emu_indicator, 16, 16);
    lv_obj_set_style_bg_color(emu_indicator, lv_color_hex(0x00C853), 0);
    lv_obj_set_style_radius(emu_indicator, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(emu_indicator, 0, 0);
    lv_obj_align(emu_indicator, LV_ALIGN_TOP_MID, -70, 42);
    lv_obj_add_flag(emu_indicator, LV_OBJ_FLAG_HIDDEN);

    emu_status_label = lv_label_create(emulate_screen);
    lv_label_set_text(emu_status_label, ui_translate("Выберите ключ для эмуляции"));
    lv_obj_set_style_text_font(emu_status_label, &ui_font_cyrillic_16, 0);
    lv_obj_set_style_text_color(emu_status_label, lv_color_hex(0x424242), 0);
    lv_obj_align(emu_status_label, LV_ALIGN_CENTER, 0, -60);

    emu_protocol_label = lv_label_create(emulate_screen);
    lv_label_set_text(emu_protocol_label, ui_translate(""));
    lv_obj_set_style_text_font(emu_protocol_label, &ui_font_cyrillic_14, 0);
    lv_obj_set_style_text_color(emu_protocol_label, lv_color_hex(0x757575), 0);
    lv_obj_align(emu_protocol_label, LV_ALIGN_CENTER, 0, -35);

    emu_id_label = lv_label_create(emulate_screen);
    lv_label_set_text(emu_id_label, ui_translate(""));
    lv_obj_set_style_text_font(emu_id_label, &ui_font_cyrillic_18, 0);
    lv_obj_set_style_text_color(emu_id_label, lv_color_hex(0x1A237E), 0);
    lv_obj_align(emu_id_label, LV_ALIGN_CENTER, 0, -10);

    emu_stop_btn = lv_btn_create(emulate_screen);
    lv_obj_set_size(emu_stop_btn, 160, 40);
    lv_obj_align(emu_stop_btn, LV_ALIGN_CENTER, 0, 30);
    lv_obj_set_style_bg_color(emu_stop_btn, lv_color_hex(0xC62828), 0);
    lv_obj_set_style_radius(emu_stop_btn, 8, 0);
    lv_obj_add_flag(emu_stop_btn, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(emu_stop_btn, emu_stop_handler, LV_EVENT_CLICKED, nullptr);

    // ─── Recent keys + library button ──────────────────────────────────

    emu_key_list = lv_obj_create(emulate_screen);
    lv_obj_set_size(emu_key_list, 290, 150);
    lv_obj_align(emu_key_list, LV_ALIGN_CENTER, 0, 18);
    lv_obj_set_style_bg_color(emu_key_list, lv_color_hex(0xF5F5F5), 0);
    lv_obj_set_style_border_width(emu_key_list, 1, 0);
    lv_obj_set_style_border_color(emu_key_list, lv_color_hex(0xE0E0E0), 0);
    lv_obj_set_style_radius(emu_key_list, 8, 0);
    lv_obj_set_style_pad_all(emu_key_list, 2, 0);
    lv_obj_set_scrollbar_mode(emu_key_list, LV_SCROLLBAR_MODE_AUTO);

    int count = key_storage_load_all(modal_library_entries, KEY_STORAGE_MAX_KEYS);

    // Sort by timestamp descending (newest first)
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - i - 1; j++) {
            if (modal_library_entries[j].timestamp < modal_library_entries[j + 1].timestamp) {
                key_storage_entry_t tmp = modal_library_entries[j];
                modal_library_entries[j] = modal_library_entries[j + 1];
                modal_library_entries[j + 1] = tmp;
            }
        }
    }

    int y_offset = 4;
    const int row_h = 32;
    const int recent_count = count < 3 ? count : 3;

    if (count == 0) {
        lv_obj_t* empty_lbl = lv_label_create(emu_key_list);
        lv_label_set_text(empty_lbl, ui_translate("Нет ключей. Сохраните ключ\nчерез экран чтения."));
        lv_obj_set_style_text_font(empty_lbl, &ui_font_cyrillic_12, 0);
        lv_obj_set_style_text_color(empty_lbl, lv_color_hex(0x9E9E9E), 0);
        lv_obj_align(empty_lbl, LV_ALIGN_TOP_LEFT, 6, 20);
        lv_obj_set_height(emu_key_list, 80);
    } else {
        lv_obj_t* section_label = lv_label_create(emu_key_list);
        lv_label_set_text(section_label, ui_translate("Последние считанные:"));
        lv_obj_set_style_text_font(section_label, &ui_font_cyrillic_12, 0);
        lv_obj_set_style_text_color(section_label, lv_color_hex(0x9E9E9E), 0);
        lv_obj_align(section_label, LV_ALIGN_TOP_LEFT, 6, y_offset);
        y_offset += 16;

        for (int i = 0; i < recent_count; i++) {
            key_storage_entry_t* entry = &modal_library_entries[i];

            lv_obj_t* btn = lv_btn_create(emu_key_list);
            lv_obj_set_size(btn, 270, row_h - 2);
            lv_obj_set_pos(btn, 6, y_offset + i * row_h);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0xE8EAF6), 0);
            lv_obj_set_style_bg_color(btn, lv_color_hex(0xC5CAE9), LV_STATE_PRESSED);
            lv_obj_set_style_radius(btn, 6, 0);
            lv_obj_set_style_text_color(btn, lv_color_hex(0x1A237E), 0);

            char label_buf[80];
            char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
            char* p = id_hex;
            for (uint8_t j = 0; j < entry->id_length; j++) {
                p += sprintf(p, "%02X", entry->id[j]);
            }
            snprintf(label_buf, sizeof(label_buf), "%s — %s",
                     entry->name, id_hex);

            lv_obj_t* lbl = lv_label_create(btn);
            lv_label_set_text(lbl, label_buf);
            lv_obj_set_style_text_font(lbl, &ui_font_cyrillic_12, 0);
            lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 6, 0);

            emu_key_t* emu_key = (emu_key_t*)malloc(sizeof(emu_key_t));
            emu_key->protocol = entry->protocol;
            emu_key->id_length = entry->id_length;
            memcpy(emu_key->id, entry->id, entry->id_length);

            lv_obj_add_event_cb(btn, emu_select_key_handler, LV_EVENT_CLICKED, (void*)emu_key);
        }

        y_offset += recent_count * row_h + 4;

        emu_library_btn = lv_btn_create(emu_key_list);
        lv_obj_set_size(emu_library_btn, 270, 28);
        lv_obj_set_pos(emu_library_btn, 6, y_offset);
        lv_obj_set_style_bg_color(emu_library_btn, lv_color_hex(0x6A1B9A), 0);
        lv_obj_set_style_radius(emu_library_btn, 6, 0);

        lv_obj_t* lib_label = lv_label_create(emu_library_btn);
        lv_label_set_text(lib_label, ui_translate("Выбрать из библиотеки"));
        lv_obj_set_style_text_font(lib_label, &ui_font_cyrillic_12, 0);
        lv_obj_center(lib_label);

        lv_obj_add_event_cb(emu_library_btn, emu_open_library_handler, LV_EVENT_CLICKED, nullptr);

        lv_obj_set_height(emu_key_list, y_offset + 32 + 4);
    }

    // ─── Full library list (hidden by default) ─────────────────────────

    emu_library_container = lv_obj_create(emulate_screen);
    lv_obj_set_size(emu_library_container, 290, 150);
    lv_obj_align(emu_library_container, LV_ALIGN_CENTER, 0, 18);
    lv_obj_set_style_bg_color(emu_library_container, lv_color_hex(0xF5F5F5), 0);
    lv_obj_set_style_border_width(emu_library_container, 1, 0);
    lv_obj_set_style_border_color(emu_library_container, lv_color_hex(0xE0E0E0), 0);
    lv_obj_set_style_radius(emu_library_container, 8, 0);
    lv_obj_set_style_pad_all(emu_library_container, 2, 0);
    lv_obj_set_scrollbar_mode(emu_library_container, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_add_flag(emu_library_container, LV_OBJ_FLAG_HIDDEN);

    // ─── Search textarea for library picker ────────────────────────────

    emu_library_search_textarea = lv_textarea_create(emulate_screen);
    lv_obj_set_size(emu_library_search_textarea, 280, 30);
    lv_obj_set_pos(emu_library_search_textarea, 20, 18);
    lv_textarea_set_placeholder_text(emu_library_search_textarea, ui_translate("Поиск по названию..."));
    lv_textarea_set_one_line(emu_library_search_textarea, true);
    lv_obj_set_style_radius(emu_library_search_textarea, 6, 0);
    lv_obj_add_flag(emu_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(emu_library_search_textarea, emu_library_search_handler, LV_EVENT_VALUE_CHANGED, nullptr);

    emu_library_search_keyboard = ui_create_keyboard(emulate_screen, emu_library_search_textarea);
}

// ─── Write screen handlers ──────────────────────────────────────────

static void write_action_handler(lv_event_t* e) {
    (void)e;
    if (write_source_is_library) {
        ui_show_screen(SCREEN_WRITE_BLANK_SELECT);
        return;
    }
    key_read_result_t key = ibutton_get_last_result();
    if (!key.valid) {
        lv_label_set_text(write_status_label, ui_translate("Нет считанного ключа"));
        lv_obj_set_style_text_color(write_status_label, lv_color_hex(0xC62828), 0);
        lv_label_set_text(write_result_label, ui_translate("Выберите ключ из библиотеки или считайте в режиме Чтение"));
        return;
    }
    ui_show_screen(SCREEN_WRITE_BLANK_SELECT);
}

static void write_lib_key_select_handler(lv_event_t* e); // fwd decl

static void write_library_refresh() {
    if (write_library_list_container == nullptr) return;

    lv_obj_clean(write_library_list_container);

    if (!key_storage_available()) {
        lv_obj_t* unavailable = lv_label_create(write_library_list_container);
        lv_label_set_text(unavailable, ui_translate("Хранилище недоступно"));
        lv_obj_set_style_text_font(unavailable, &ui_font_cyrillic_12, 0);
        lv_obj_center(unavailable);
        return;
    }
    int count = key_storage_load_all(modal_library_entries, KEY_STORAGE_MAX_KEYS);

    const char* search_text = "";
    if (write_library_search_textarea != nullptr) {
        search_text = lv_textarea_get_text(write_library_search_textarea);
    }
    bool has_search = (strlen(search_text) > 0);

    if (count == 0) {
        lv_obj_t* empty_lbl = lv_label_create(write_library_list_container);
        lv_label_set_text(empty_lbl, ui_translate("Библиотека пуста."));
        lv_obj_set_style_text_font(empty_lbl, &ui_font_cyrillic_12, 0);
        lv_obj_set_style_text_color(empty_lbl, lv_color_hex(0x9E9E9E), 0);
        lv_obj_align(empty_lbl, LV_ALIGN_CENTER, 0, 0);
        lv_obj_set_height(write_library_list_container, 60);
        return;
    }

    int y_offset = 4;
    const int row_h = 32;
    int display_count = 0;

    for (int i = 0; i < count; i++) {
        if (!has_search || str_contains_ignore_case(modal_library_entries[i].name, search_text)) {
            if (display_count >= KEY_STORAGE_MAX_KEYS) break;
            library_visible_indices[display_count] = i;
            display_count++;
        }
    }

    if (display_count == 0) {
        lv_obj_t* empty_lbl = lv_label_create(write_library_list_container);
        lv_label_set_text(empty_lbl, ui_translate("Ничего не найдено"));
        lv_obj_set_style_text_font(empty_lbl, &ui_font_cyrillic_12, 0);
        lv_obj_set_style_text_color(empty_lbl, lv_color_hex(0x9E9E9E), 0);
        lv_obj_align(empty_lbl, LV_ALIGN_CENTER, 0, 0);
        lv_obj_set_height(write_library_list_container, 60);
        return;
    }

    for (int row_idx = 0; row_idx < display_count; row_idx++) {
        key_storage_entry_t* entry = &modal_library_entries[library_visible_indices[row_idx]];

        lv_obj_t* btn = lv_btn_create(write_library_list_container);
        lv_obj_set_size(btn, 280, row_h - 2);
        lv_obj_set_pos(btn, 6, y_offset + row_idx * row_h);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0xE8EAF6), 0);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0xC5CAE9), LV_STATE_PRESSED);
        lv_obj_set_style_radius(btn, 6, 0);

        char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
        char* p = id_hex;
        for (uint8_t j = 0; j < entry->id_length; j++) {
            p += sprintf(p, "%02X", entry->id[j]);
        }

        char label_buf[80];
        snprintf(label_buf, sizeof(label_buf), "%s - %s", entry->name, id_hex);

        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, label_buf);
        lv_obj_set_style_text_font(lbl, &ui_font_cyrillic_12, 0);
        lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 6, 0);

        key_storage_entry_t* entry_copy = (key_storage_entry_t*)malloc(sizeof(key_storage_entry_t));
        if (entry_copy != nullptr) {
            *entry_copy = *entry;
        }

        lv_obj_add_event_cb(btn, write_lib_key_select_handler, LV_EVENT_CLICKED, (void*)entry_copy);
    }

    int height = display_count * row_h + 8;
    if (height > 160) height = 160;
    lv_obj_set_height(write_library_list_container, height);
}

static void write_library_search_handler(lv_event_t* e) {
    (void)e;
    schedule_search_refresh(&write_search_debounce_timer, write_search_debounce_cb);
}

static void write_pick_lib_handler(lv_event_t* e) {
    (void)e;
    if (write_library_list_container == nullptr) return;

    if (write_library_search_textarea != nullptr) {
        lv_textarea_set_text(write_library_search_textarea, "");
        if (settings_search) {
            lv_obj_clear_flag(write_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
        }
    }

    write_library_refresh();

    lv_obj_add_flag(write_action_btn, LV_OBJ_FLAG_HIDDEN);
    if (write_library_select_btn != nullptr) {
        lv_obj_add_flag(write_library_select_btn, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_clear_flag(write_library_list_container, LV_OBJ_FLAG_HIDDEN);
}

static void write_lib_key_select_handler(lv_event_t* e) {
    key_storage_entry_t* entry = (key_storage_entry_t*)lv_event_get_user_data(e);
    if (entry == nullptr) return;

    ui_write_set_key(entry);
    free(entry);

    lv_obj_add_flag(write_library_list_container, LV_OBJ_FLAG_HIDDEN);
    if (write_library_search_textarea != nullptr) {
        lv_obj_add_flag(write_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
    }
    if (write_library_search_keyboard != nullptr) {
        lv_obj_add_flag(write_library_search_keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_clear_flag(write_action_btn, LV_OBJ_FLAG_HIDDEN);
    if (write_library_select_btn != nullptr) {
        lv_obj_clear_flag(write_library_select_btn, LV_OBJ_FLAG_HIDDEN);
    }
    ui_show_screen(SCREEN_WRITE_BLANK_SELECT);
}

static void write_blank_select_handler(lv_event_t* e) {
    blank_type_t blank = (blank_type_t)(uintptr_t)lv_event_get_user_data(e);
    ui_write_select_blank(blank);
    ui_show_screen(SCREEN_WRITE);
}

bool ui_write_select_blank(blank_type_t blank) {
    selected_blank = blank;
    if (write_blank_label != nullptr) {
        char buf[48];
        snprintf(buf, sizeof(buf), "Болванка: %s", blank_type_to_string(blank));
        lv_label_set_text(write_blank_label, buf);
    }
    return true;
}

blank_type_t ui_write_get_selected_blank() {
    return selected_blank;
}

void ui_write_set_key(const key_storage_entry_t* entry) {
    write_source_is_library = true;
    write_library_entry = *entry;

    if (write_status_label != nullptr) {
        lv_label_set_text(write_status_label, ui_translate("Ключ из библиотеки"));
        lv_obj_set_style_text_color(write_status_label, lv_color_hex(0x2E7D32), 0);
    }
    if (write_protocol_label != nullptr) {
        char buf[48];
        snprintf(buf, sizeof(buf), "Протокол: %s", protocol_to_string(entry->protocol));
        lv_label_set_text(write_protocol_label, buf);
    }
    if (write_id_label != nullptr) {
        char id_buf[32];
        char* p = id_buf;
        for (uint8_t i = 0; i < entry->id_length; i++) {
            if (i > 0) *p++ = ':';
            p += sprintf(p, "%02X", entry->id[i]);
        }
        *p = '\0';
        lv_label_set_text(write_id_label, id_buf);
    }
    if (write_hint_label != nullptr) {
        char buf[48];
        snprintf(buf, sizeof(buf), "Ключ: %s", entry->name);
        lv_label_set_text(write_hint_label, buf);
    }
    if (write_result_label != nullptr) {
        lv_label_set_text(write_result_label, ui_translate(""));
    }
}

void ui_write_start() {
    write_verify_key_length = 0;

    const uint8_t* id;
    uint8_t id_length;
    key_protocol_t protocol;

    if (write_source_is_library) {
        id = write_library_entry.id;
        id_length = write_library_entry.id_length;
        protocol = write_library_entry.protocol;
    } else {
        key_read_result_t key = ibutton_get_last_result();
        if (!key.valid) {
            lv_label_set_text(write_status_label, ui_translate("Нет считанного ключа"));
            lv_obj_set_style_text_color(write_status_label, lv_color_hex(0xC62828), 0);
            lv_label_set_text(write_result_label, ui_translate("Выберите ключ из библиотеки или считайте в режиме Чтение"));
            return;
        }
        id_length = key.id_length;
        memcpy(write_start_id, key.id, id_length);
        id = write_start_id;
        protocol = key.protocol;
    }

    writer_reset();
    if (!writer_start_with_blank(id, id_length, protocol, selected_blank)) {
        lv_label_set_text(write_status_label, ui_translate("Устройство занято"));
        lv_obj_set_style_text_color(write_status_label, lv_color_hex(0xC62828), 0);
        return;
    }

    lv_label_set_text(write_status_label, ui_translate("Программирование..."));
    lv_obj_set_style_text_color(write_status_label, lv_color_hex(0xE65100), 0);
    lv_label_set_text(write_result_label, ui_translate(""));
    lv_label_set_text(write_hint_label, ui_translate("Не убирайте таблетку..."));
    lv_obj_add_flag(write_action_btn, LV_OBJ_FLAG_HIDDEN);
}

// ─── Write verify handler ────────────────────────────────────────────

static void write_verify_handler(lv_event_t* e) {
    (void)e;

    if (write_verify_key_length == 0) return;

    lv_label_set_text(write_verify_result_label, ui_translate("Чтение... Поднесите таблетку к считывателю."));
    lv_obj_set_style_text_color(write_verify_result_label, lv_color_hex(0xE65100), 0);
    lv_obj_clear_flag(write_verify_result_label, LV_OBJ_FLAG_HIDDEN);

    ibutton_update();
    key_read_result_t read_result = ibutton_get_last_result();

    if (!read_result.valid || read_result.id_length == 0) {
        lv_label_set_text(write_verify_result_label, ui_translate("Ключ не обнаружен. Поднесите таблетку."));
        lv_obj_set_style_text_color(write_verify_result_label, lv_color_hex(0xC62828), 0);
        return;
    }

    bool match = (read_result.id_length == write_verify_key_length);
    if (match) {
        for (uint8_t i = 0; i < write_verify_key_length; i++) {
            if (read_result.id[i] != write_verify_key_id[i]) {
                match = false;
                break;
            }
        }
    }

    if (match) {
        lv_label_set_text(write_verify_result_label, ui_translate("ID совпадает! Запись подтверждена."));
        lv_obj_set_style_text_color(write_verify_result_label, lv_color_hex(0x2E7D32), 0);
    } else {
        char read_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
        char* p = read_hex;
        for (uint8_t i = 0; i < read_result.id_length; i++) {
            p += sprintf(p, "%02X", read_result.id[i]);
        }
        char written_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
        p = written_hex;
        for (uint8_t i = 0; i < write_verify_key_length; i++) {
            p += sprintf(p, "%02X", write_verify_key_id[i]);
        }
        char buf[192];
        snprintf(buf, sizeof(buf), "ID не совпадает. Записан: %s, прочитан: %s",
                 written_hex, read_hex);
        lv_label_set_text(write_verify_result_label, buf);
        lv_obj_set_style_text_color(write_verify_result_label, lv_color_hex(0xC62828), 0);
    }
}

// ─── Write screen timer callback ────────────────────────────────────

static void write_timer_cb(lv_timer_t* timer) {
    (void)timer;

    if (current_screen != SCREEN_WRITE) return;

    const write_result_t* wr = writer_get_result();

    if (wr->state == WRITE_PROGRAMMING) {
        lv_label_set_text(write_status_label, ui_translate("Программирование..."));
        lv_obj_set_style_text_color(write_status_label, lv_color_hex(0xE65100), 0);
        lv_label_set_text(write_result_label, ui_translate(""));
        lv_obj_add_flag(write_action_btn, LV_OBJ_FLAG_HIDDEN);
    } else if (wr->state == WRITE_VERIFYING) {
        lv_label_set_text(write_status_label, ui_translate("Верификация..."));
        lv_obj_set_style_text_color(write_status_label, lv_color_hex(0xE65100), 0);
    } else if (wr->state == WRITE_SUCCESS) {
        lv_label_set_text(write_status_label, ui_translate("Запись успешна!"));
        lv_obj_set_style_text_color(write_status_label, lv_color_hex(0x2E7D32), 0);

        char buf[80];
        const blank_info_t* binfo = blank_type_get_info(selected_blank);
        if (write_source_is_library) {
            char id_hex[IBUTTON_ID_MAX_BYTES * 2 + 1] = {0};
            char* p = id_hex;
            for (uint8_t i = 0; i < write_library_entry.id_length; i++) {
                p += sprintf(p, "%02X", write_library_entry.id[i]);
            }
            snprintf(buf, sizeof(buf), "Болванка: %s, ID: %s",
                     binfo ? binfo->name : "—", id_hex);
        } else if (ibutton_get_last_result().valid) {
            snprintf(buf, sizeof(buf), "Болванка: %s, ID: %s",
                     binfo ? binfo->name : "—",
                     ibutton_get_last_result().id_str);
        } else {
            snprintf(buf, sizeof(buf), "Болванка: %s", binfo ? binfo->name : "—");
        }
        lv_obj_set_style_text_color(write_result_label, lv_color_hex(0x1A237E), 0);

        lv_label_set_text(write_hint_label, ui_translate(""));
        lv_obj_clear_flag(write_action_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clean(write_action_btn);
        lv_obj_t* btn_label = lv_label_create(write_action_btn);
        lv_label_set_text(btn_label, ui_translate("Готово"));
        lv_obj_center(btn_label);
        lv_obj_set_style_bg_color(write_action_btn, lv_color_hex(0x2E7D32), 0);

        if (write_source_is_library) {
            write_verify_key_length = write_library_entry.id_length;
            memcpy(write_verify_key_id, write_library_entry.id, write_library_entry.id_length);
        } else if (ibutton_get_last_result().valid) {
            key_read_result_t last = ibutton_get_last_result();
            write_verify_key_length = last.id_length;
            memcpy(write_verify_key_id, last.id, last.id_length);
        } else {
            write_verify_key_length = 0;
        }

        if (write_verify_btn != nullptr && write_verify_key_length > 0) {
            lv_obj_clear_flag(write_verify_btn, LV_OBJ_FLAG_HIDDEN);
        }
        if (write_verify_result_label != nullptr) {
            lv_label_set_text(write_verify_result_label, ui_translate(""));
            lv_obj_add_flag(write_verify_result_label, LV_OBJ_FLAG_HIDDEN);
        }
    } else if (wr->state == WRITE_ERROR) {
        lv_label_set_text(write_status_label, ui_translate("Ошибка записи"));
        lv_obj_set_style_text_color(write_status_label, lv_color_hex(0xC62828), 0);

        lv_label_set_text(write_result_label, wr->error_msg);
        lv_obj_set_style_text_color(write_result_label, lv_color_hex(0xC62828), 0);

        lv_label_set_text(write_hint_label, ui_translate("Проверьте контакт и повторите"));
        lv_obj_clear_flag(write_action_btn, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clean(write_action_btn);
        lv_obj_t* btn_label = lv_label_create(write_action_btn);
        lv_label_set_text(btn_label, ui_translate("Повторить"));
        lv_obj_center(btn_label);
        lv_obj_set_style_bg_color(write_action_btn, lv_color_hex(0xE65100), 0);

        if (write_verify_btn != nullptr) {
            lv_obj_add_flag(write_verify_btn, LV_OBJ_FLAG_HIDDEN);
        }
        if (write_verify_result_label != nullptr) {
            lv_obj_add_flag(write_verify_result_label, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

// ─── Write screen creation ──────────────────────────────────────────

void ui_create_write_screen() {
    if (write_screen != nullptr) {
        lv_obj_clean(write_screen);
    } else {
        write_screen = lv_obj_create(nullptr);
        lv_obj_set_style_bg_color(write_screen, lv_color_hex(0xFFFFFF), 0);
    }

    configure_screen_root(write_screen);

    lv_obj_t* back = create_back_button(write_screen);
    (void)back;

    lv_obj_t* title = lv_label_create(write_screen);
    lv_label_set_text(title, ui_translate("Запись ключа"));
    lv_obj_set_style_text_font(title, &ui_font_cyrillic_20, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x1A237E), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    write_status_label = lv_label_create(write_screen);
    lv_label_set_text(write_status_label, ui_translate("Ожидание..."));
    lv_obj_set_style_text_font(write_status_label, &ui_font_cyrillic_18, 0);
    lv_obj_set_style_text_color(write_status_label, lv_color_hex(0x424242), 0);
    lv_obj_align(write_status_label, LV_ALIGN_CENTER, 0, -70);

    write_protocol_label = lv_label_create(write_screen);
    lv_label_set_text(write_protocol_label, ui_translate(""));
    lv_obj_set_style_text_font(write_protocol_label, &ui_font_cyrillic_14, 0);
    lv_obj_set_style_text_color(write_protocol_label, lv_color_hex(0x757575), 0);
    lv_obj_align(write_protocol_label, LV_ALIGN_CENTER, 0, -42);

    write_id_label = lv_label_create(write_screen);
    lv_label_set_text(write_id_label, ui_translate(""));
    lv_obj_set_style_text_font(write_id_label, &ui_font_cyrillic_16, 0);
    lv_obj_set_style_text_color(write_id_label, lv_color_hex(0x1A237E), 0);
    lv_obj_align(write_id_label, LV_ALIGN_CENTER, 0, -18);

    write_hint_label = lv_label_create(write_screen);
    lv_label_set_text(write_hint_label, ui_translate("Вставьте чистую таблетку в DS9092"));
    lv_obj_set_style_text_font(write_hint_label, &ui_font_cyrillic_12, 0);
    lv_obj_set_style_text_color(write_hint_label, lv_color_hex(0x9E9E9E), 0);
    lv_obj_align(write_hint_label, LV_ALIGN_CENTER, 0, 10);

    write_result_label = lv_label_create(write_screen);
    lv_label_set_text(write_result_label, ui_translate(""));
    lv_obj_set_style_text_font(write_result_label, &ui_font_cyrillic_14, 0);
    lv_obj_set_style_text_color(write_result_label, lv_color_hex(0x424242), 0);
    lv_obj_align(write_result_label, LV_ALIGN_CENTER, 0, 38);

    write_action_btn = lv_btn_create(write_screen);
    lv_obj_set_size(write_action_btn, 180, 44);
    lv_obj_align(write_action_btn, LV_ALIGN_CENTER, 0, 78);
    lv_obj_set_style_bg_color(write_action_btn, lv_color_hex(0xE65100), 0);
    lv_obj_set_style_radius(write_action_btn, 8, 0);

    lv_obj_t* btn_label = lv_label_create(write_action_btn);
    lv_label_set_text(btn_label, ui_translate("Записать"));
    lv_obj_center(btn_label);

    lv_obj_add_event_cb(write_action_btn, write_action_handler, LV_EVENT_CLICKED, nullptr);

    write_verify_btn = lv_btn_create(write_screen);
    lv_obj_set_size(write_verify_btn, 180, 36);
    lv_obj_align(write_verify_btn, LV_ALIGN_BOTTOM_MID, 0, -6);
    lv_obj_set_style_bg_color(write_verify_btn, lv_color_hex(0x1565C0), 0);
    lv_obj_set_style_radius(write_verify_btn, 8, 0);
    lv_obj_add_flag(write_verify_btn, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t* verify_btn_lbl = lv_label_create(write_verify_btn);
    lv_label_set_text(verify_btn_lbl, ui_translate("Проверить чтением"));
    lv_obj_center(verify_btn_lbl);

    lv_obj_add_event_cb(write_verify_btn, write_verify_handler, LV_EVENT_CLICKED, nullptr);

    write_verify_result_label = lv_label_create(write_screen);
    lv_label_set_text(write_verify_result_label, ui_translate(""));
    lv_obj_set_style_text_font(write_verify_result_label, &ui_font_cyrillic_12, 0);
    lv_obj_set_style_text_color(write_verify_result_label, lv_color_hex(0x424242), 0);
    lv_obj_align(write_verify_result_label, LV_ALIGN_BOTTOM_MID, 0, -42);
    lv_obj_add_flag(write_verify_result_label, LV_OBJ_FLAG_HIDDEN);

    write_blank_label = lv_label_create(write_screen);
    char blank_buf[48];
    snprintf(blank_buf, sizeof(blank_buf), "Болванка: %s", blank_type_to_string(selected_blank));
    lv_label_set_text(write_blank_label, blank_buf);
    lv_obj_set_style_text_font(write_blank_label, &ui_font_cyrillic_12, 0);
    lv_obj_set_style_text_color(write_blank_label, lv_color_hex(0x757575), 0);
    lv_obj_align(write_blank_label, LV_ALIGN_CENTER, 0, 16);

    write_blank_select_btn = lv_btn_create(write_screen);
    lv_obj_set_size(write_blank_select_btn, 180, 26);
    lv_obj_align(write_blank_select_btn, LV_ALIGN_CENTER, 0, 16);
    lv_obj_set_style_bg_color(write_blank_select_btn, lv_color_hex(0x1565C0), 0);
    lv_obj_set_style_radius(write_blank_select_btn, 6, 0);
    lv_obj_set_style_opa(write_blank_select_btn, LV_OPA_0, 0);
    lv_obj_add_event_cb(write_blank_select_btn, write_action_handler, LV_EVENT_CLICKED, nullptr);

    writer_reset();

    if (write_source_is_library) {
        char buf[48];
        snprintf(buf, sizeof(buf), "Протокол: %s", protocol_to_string(write_library_entry.protocol));
        lv_label_set_text(write_protocol_label, buf);

        char id_buf[32];
        char* p = id_buf;
        for (uint8_t i = 0; i < write_library_entry.id_length; i++) {
            if (i > 0) *p++ = ':';
            p += sprintf(p, "%02X", write_library_entry.id[i]);
        }
        *p = '\0';
        lv_label_set_text(write_id_label, id_buf);

        snprintf(buf, sizeof(buf), "Ключ: %s", write_library_entry.name);
        lv_label_set_text(write_hint_label, buf);

        lv_label_set_text(write_status_label, ui_translate("Ключ из библиотеки"));
        lv_obj_set_style_text_color(write_status_label, lv_color_hex(0x2E7D32), 0);
    } else {
        key_read_result_t last = ibutton_get_last_result();
        if (last.valid) {
            char buf[48];
            snprintf(buf, sizeof(buf), "Протокол: %s", protocol_to_string(last.protocol));
            lv_label_set_text(write_protocol_label, buf);

            char id_buf[32];
            char* p = id_buf;
            for (uint8_t i = 0; i < last.id_length; i++) {
                if (i > 0) *p++ = ':';
                p += sprintf(p, "%02X", last.id[i]);
            }
            *p = '\0';
            lv_label_set_text(write_id_label, id_buf);

            lv_label_set_text(write_status_label, ui_translate("Ключ готов к записи"));
            lv_obj_set_style_text_color(write_status_label, lv_color_hex(0x2E7D32), 0);
            lv_label_set_text(write_hint_label, ui_translate("Вставьте чистую таблетку в DS9092"));
        } else {
            lv_label_set_text(write_status_label, ui_translate("Сначала считайте ключ"));
            lv_obj_set_style_text_color(write_status_label, lv_color_hex(0x9E9E9E), 0);
            lv_label_set_text(write_hint_label, ui_translate("Или выберите ключ из библиотеки"));
        }
    }

    write_library_select_btn = lv_btn_create(write_screen);
    lv_obj_set_size(write_library_select_btn, 180, 28);
    lv_obj_align(write_library_select_btn, LV_ALIGN_CENTER, 0, 42);
    lv_obj_set_style_bg_color(write_library_select_btn, lv_color_hex(0x6A1B9A), 0);
    lv_obj_set_style_radius(write_library_select_btn, 6, 0);

    lv_obj_t* lib_btn_label = lv_label_create(write_library_select_btn);
    lv_label_set_text(lib_btn_label, ui_translate("Выбрать из библиотеки"));
    lv_obj_center(lib_btn_label);

    lv_obj_add_event_cb(write_library_select_btn, write_pick_lib_handler, LV_EVENT_CLICKED, nullptr);

    // ─── Search textarea for library picker ────────────────────────────

    write_library_search_textarea = lv_textarea_create(write_screen);
    lv_obj_set_size(write_library_search_textarea, 280, 30);
    lv_obj_set_pos(write_library_search_textarea, 20, 18);
    lv_textarea_set_placeholder_text(write_library_search_textarea, ui_translate("Поиск по названию..."));
    lv_textarea_set_one_line(write_library_search_textarea, true);
    lv_obj_set_style_radius(write_library_search_textarea, 6, 0);
    lv_obj_add_flag(write_library_search_textarea, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(write_library_search_textarea, write_library_search_handler, LV_EVENT_VALUE_CHANGED, nullptr);

    write_library_search_keyboard = ui_create_keyboard(write_screen, write_library_search_textarea);

    write_library_list_container = lv_obj_create(write_screen);
    lv_obj_set_size(write_library_list_container, 296, 160);
    lv_obj_align(write_library_list_container, LV_ALIGN_CENTER, 0, 10);
    lv_obj_set_style_bg_color(write_library_list_container, lv_color_hex(0xF5F5F5), 0);
    lv_obj_set_style_border_width(write_library_list_container, 1, 0);
    lv_obj_set_style_border_color(write_library_list_container, lv_color_hex(0xE0E0E0), 0);
    lv_obj_set_style_radius(write_library_list_container, 8, 0);
    lv_obj_set_style_pad_all(write_library_list_container, 2, 0);
    lv_obj_set_scrollbar_mode(write_library_list_container, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_add_flag(write_library_list_container, LV_OBJ_FLAG_HIDDEN);
}

// ─── Library screen creation ──────────────────────────────────────

void ui_create_library_screen() {
    if (library_screen != nullptr) {
        lv_obj_clean(library_screen);
    } else {
        library_screen = lv_obj_create(nullptr);
        lv_obj_set_style_bg_color(library_screen, lv_color_hex(0xFFFFFF), 0);
    }

    configure_screen_root(library_screen);

    lv_obj_t* back = create_back_button(library_screen);
    (void)back;

    lv_obj_t* title = lv_label_create(library_screen);
    lv_label_set_text(title, ui_translate("Библиотека ключей"));
    lv_obj_set_style_text_font(title, &ui_font_cyrillic_20, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x1A237E), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    library_status_label = lv_label_create(library_screen);
    lv_label_set_text(library_status_label, ui_translate("Загрузка..."));
    lv_obj_set_style_text_font(library_status_label, &ui_font_cyrillic_12, 0);
    lv_obj_set_style_text_color(library_status_label, lv_color_hex(0x9E9E9E), 0);
    lv_obj_align(library_status_label, LV_ALIGN_TOP_MID, 0, 36);

    library_search_textarea = lv_textarea_create(library_screen);
    lv_obj_set_size(library_search_textarea, 280, 34);
    lv_obj_align(library_search_textarea, LV_ALIGN_TOP_MID, 0, 60);
    lv_textarea_set_placeholder_text(library_search_textarea, ui_translate("Поиск по названию..."));
    lv_textarea_set_one_line(library_search_textarea, true);
    lv_obj_set_style_radius(library_search_textarea, 6, 0);
    lv_obj_add_event_cb(library_search_textarea, library_search_handler, LV_EVENT_VALUE_CHANGED, nullptr);
    if (!settings_search) {
        lv_obj_add_flag(library_search_textarea, LV_OBJ_FLAG_HIDDEN);
    }

    library_search_keyboard = ui_create_keyboard(library_screen, library_search_textarea);

    library_list = lv_obj_create(library_screen);
    lv_obj_set_size(library_list, 300, 130);
    lv_obj_align(library_list, LV_ALIGN_TOP_MID, 0, 102);
    lv_obj_set_style_bg_color(library_list, lv_color_hex(0xFAFAFA), 0);
    lv_obj_set_style_border_width(library_list, 0, 0);
    lv_obj_set_style_radius(library_list, 8, 0);
    lv_obj_set_style_pad_all(library_list, 2, 0);
    lv_obj_set_scrollbar_mode(library_list, LV_SCROLLBAR_MODE_AUTO);

    lv_obj_t* empty_lbl = lv_label_create(library_list);
    lv_label_set_text(empty_lbl, ui_translate("Библиотека пуста.\nСохраните ключ через экран чтения."));
    lv_obj_set_style_text_font(empty_lbl, &ui_font_cyrillic_14, 0);
    lv_obj_set_style_text_color(empty_lbl, lv_color_hex(0x9E9E9E), 0);
    lv_obj_align(empty_lbl, LV_ALIGN_CENTER, 0, 0);
    library_empty_label = empty_lbl;

    if (!key_storage_available()) {
        lv_label_set_text(library_status_label, ui_translate("Хранилище недоступно"));
        lv_obj_set_style_text_color(library_status_label, lv_color_hex(0xC62828), 0);
    } else {
        ui_library_refresh();
    }
}

// ─── Save key screen creation ────────────────────────────────────

void ui_create_save_key_screen() {
    if (save_key_screen != nullptr) {
        lv_obj_clean(save_key_screen);
    } else {
        save_key_screen = lv_obj_create(nullptr);
        lv_obj_set_style_bg_color(save_key_screen, lv_color_hex(0xFFFFFF), 0);
    }

    configure_screen_root(save_key_screen);

    lv_obj_t* back = lv_btn_create(save_key_screen);
    lv_obj_set_size(back, 50, 36);
    lv_obj_set_pos(back, 4, 4);
    lv_obj_set_style_bg_color(back, lv_color_hex(0x555555), 0);
    lv_obj_set_style_radius(back, 6, 0);
    lv_obj_t* back_lbl = lv_label_create(back);
    lv_label_set_text(back_lbl, LV_SYMBOL_LEFT);
    lv_obj_center(back_lbl);
    lv_obj_add_event_cb(back, save_cancel_handler, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* title = lv_label_create(save_key_screen);
    lv_label_set_text(title, ui_translate("Сохранить ключ"));
    lv_obj_set_style_text_font(title, &ui_font_cyrillic_20, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x1A237E), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    save_protocol_label = lv_label_create(save_key_screen);
    lv_label_set_text(save_protocol_label, ui_translate(""));
    lv_obj_set_style_text_font(save_protocol_label, &ui_font_cyrillic_14, 0);
    lv_obj_set_style_text_color(save_protocol_label, lv_color_hex(0x757575), 0);
    lv_obj_align(save_protocol_label, LV_ALIGN_TOP_LEFT, 8, 46);

    save_id_label = lv_label_create(save_key_screen);
    lv_label_set_text(save_id_label, ui_translate(""));
    lv_obj_set_style_text_font(save_id_label, &ui_font_cyrillic_14, 0);
    lv_obj_set_style_text_color(save_id_label, lv_color_hex(0x1A237E), 0);
    lv_obj_align(save_id_label, LV_ALIGN_TOP_LEFT, 8, 64);

    lv_obj_t* name_lbl = lv_label_create(save_key_screen);
    lv_label_set_text(name_lbl, ui_translate("Название:"));
    lv_obj_set_style_text_font(name_lbl, &ui_font_cyrillic_12, 0);
    lv_obj_set_style_text_color(name_lbl, lv_color_hex(0x424242), 0);
    lv_obj_align(name_lbl, LV_ALIGN_TOP_LEFT, 8, 88);

    save_name_textarea = lv_textarea_create(save_key_screen);
    lv_obj_set_size(save_name_textarea, 300, 36);
    lv_obj_align(save_name_textarea, LV_ALIGN_TOP_LEFT, 8, 106);
    lv_textarea_set_placeholder_text(save_name_textarea, ui_translate("Введите название ключа"));
    lv_textarea_set_one_line(save_name_textarea, true);
    lv_obj_set_style_radius(save_name_textarea, 6, 0);
    lv_obj_set_style_border_color(save_name_textarea, lv_color_hex(0x1565C0), 0);
    lv_obj_set_style_border_width(save_name_textarea, 2, 0);
    lv_obj_set_style_bg_color(save_name_textarea, lv_color_hex(0xF5F5F5), 0);

    lv_obj_t* save_btn = lv_btn_create(save_key_screen);
    lv_obj_set_size(save_btn, 120, 36);
    lv_obj_align(save_btn, LV_ALIGN_BOTTOM_MID, 0, -54);
    lv_obj_set_style_bg_color(save_btn, lv_color_hex(0x2E7D32), 0);
    lv_obj_set_style_radius(save_btn, 8, 0);

    lv_obj_t* save_btn_lbl = lv_label_create(save_btn);
    lv_label_set_text(save_btn_lbl, ui_translate("Сохранить"));
    lv_obj_center(save_btn_lbl);
    lv_obj_add_event_cb(save_btn, save_confirm_handler, LV_EVENT_CLICKED, nullptr);

    save_status_label = lv_label_create(save_key_screen);
    lv_label_set_text(save_status_label, ui_translate(""));
    lv_obj_set_style_text_font(save_status_label, &ui_font_cyrillic_12, 0);
    lv_obj_align(save_status_label, LV_ALIGN_BOTTOM_MID, 0, -36);

    save_keyboard = ui_create_keyboard(save_key_screen, save_name_textarea);
    lv_obj_add_event_cb(save_keyboard, [](lv_event_t* e) {
        save_confirm_handler(nullptr);
    }, LV_EVENT_READY, nullptr);
    if (!settings_keyboard) {
        custom_kb_state_t* st = (custom_kb_state_t*)lv_obj_get_user_data(save_keyboard);
        if (st) st->enabled = false;
    }

    if (pending_save_key.valid) {
        char buf[48];
        snprintf(buf, sizeof(buf), "Протокол: %s", protocol_to_string(pending_save_key.protocol));
        lv_label_set_text(save_protocol_label, buf);

        snprintf(buf, sizeof(buf), "ID: %s", pending_save_key.id_str);
        lv_label_set_text(save_id_label, buf);
    }
}

// ─── Blank Select Screen ──────────────────────────────────────────

void ui_create_blank_select_screen() {
    if (blank_select_screen != nullptr) {
        lv_obj_clean(blank_select_screen);
    } else {
        blank_select_screen = lv_obj_create(nullptr);
        lv_obj_set_style_bg_color(blank_select_screen, lv_color_hex(0xFFFFFF), 0);
    }

    configure_screen_root(blank_select_screen);

    lv_obj_t* back = create_back_button(blank_select_screen);
    lv_obj_add_event_cb(back, back_button_handler, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* title = lv_label_create(blank_select_screen);
    lv_label_set_text(title, ui_translate("Выбор типа болванки"));
    lv_obj_set_style_text_font(title, &ui_font_cyrillic_20, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x1A237E), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    lv_obj_t* list = lv_obj_create(blank_select_screen);
    lv_obj_set_size(list, 300, 190);
    lv_obj_align(list, LV_ALIGN_CENTER, 0, 10);
    lv_obj_set_style_bg_color(list, lv_color_hex(0xFAFAFA), 0);
    lv_obj_set_style_border_width(list, 0, 0);
    lv_obj_set_style_radius(list, 8, 0);
    lv_obj_set_style_pad_all(list, 2, 0);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_AUTO);

    key_read_result_t last_key = ibutton_get_last_result();
    key_protocol_t key_proto = last_key.valid ? last_key.protocol : PROTOCOL_UNKNOWN;

    int y_offset = 4;
    const int row_h = 28;

    for (int i = 0; i < BLANK_COUNT; i++) {
        blank_type_t bt = (blank_type_t)i;
        const blank_info_t* info = blank_type_get_info(bt);
        if (info == NULL) continue;

        bool compatible = (key_proto == PROTOCOL_UNKNOWN) ||
                          (info->protocol == key_proto) ||
                          (info->protocol == PROTOCOL_DS1990A && key_proto == PROTOCOL_DS1990A);

        lv_obj_t* btn = lv_btn_create(list);
        lv_obj_set_size(btn, 288, row_h - 2);
        lv_obj_set_pos(btn, 4, y_offset);
        lv_obj_set_style_bg_color(btn, compatible ? lv_color_hex(0xE8EAF6) : lv_color_hex(0xF5F5F5), 0);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0xC5CAE9), LV_STATE_PRESSED);
        lv_obj_set_style_radius(btn, 4, 0);
        lv_obj_set_style_text_color(btn, compatible ? lv_color_hex(0x1A237E) : lv_color_hex(0x9E9E9E), 0);

        char label_buf[64];
        snprintf(label_buf, sizeof(label_buf), "%s%s",
                 info->name,
                 compatible ? "" : " (несовместима)");

        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, label_buf);
        lv_obj_set_style_text_font(lbl, &ui_font_cyrillic_12, 0);
        lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 6, 0);

        lv_obj_add_event_cb(btn, write_blank_select_handler, LV_EVENT_CLICKED, (void*)(uintptr_t)bt);

        y_offset += row_h;
    }

    lv_obj_set_height(list, y_offset + 4);
}

// ─── Settings screen ──────────────────────────────────────────────

static void refresh_screens_after_language_change(void* user_data);

static void settings_language_changed(lv_event_t* e) {
    lv_obj_t* dd = (lv_obj_t*)lv_event_get_target(e);
    settings_language_en = (lv_dropdown_get_selected(dd) == 1);
    save_settings();

    // Defer deleting/rebuilding the dropdown until its LVGL event has returned.
    if (lv_async_call(refresh_screens_after_language_change, nullptr) != LV_RES_OK) {
        Serial.println("[UI] Could not schedule language refresh; restart to apply it");
    }
}

void ui_create_settings_screen() {
    if (settings_screen != nullptr) {
        lv_obj_clean(settings_screen);
    } else {
        settings_screen = lv_obj_create(nullptr);
        lv_obj_set_style_bg_color(settings_screen, lv_color_hex(0xFFFFFF), 0);
    }

    configure_screen_root(settings_screen);

    lv_obj_t* back = create_back_button(settings_screen);
    (void)back;

    lv_obj_t* title = lv_label_create(settings_screen);
    lv_label_set_text(title, settings_language_en ? "Settings" : "Настройки");
    lv_obj_set_style_text_font(title, &ui_font_cyrillic_20, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x1A237E), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    lv_obj_t* language_label = lv_label_create(settings_screen);
    lv_label_set_text(language_label, settings_language_en ? "Interface language" : "Язык интерфейса");
    lv_obj_set_style_text_font(language_label, &ui_font_cyrillic_14, 0);
    lv_obj_align(language_label, LV_ALIGN_TOP_LEFT, 12, 48);

    lv_obj_t* language_dropdown = lv_dropdown_create(settings_screen);
    lv_dropdown_set_options(language_dropdown, "Русский\nEnglish");
    lv_dropdown_set_selected(language_dropdown, settings_language_en ? 1 : 0);
    lv_obj_set_size(language_dropdown, 110, 34);
    lv_obj_align(language_dropdown, LV_ALIGN_TOP_RIGHT, -12, 43);
    lv_obj_add_event_cb(language_dropdown, settings_language_changed, LV_EVENT_VALUE_CHANGED, nullptr);

    create_settings_toggle_row(settings_screen,
        settings_language_en ? "Battery indicator" : "Индикатор батареи",
        settings_language_en ? "Show battery level on all screens" : "Показывать уровень заряда на всех экранах",
        settings_battery, 0, 82);

    create_settings_toggle_row(settings_screen,
        settings_language_en ? "Search field" : "Строка поиска",
        settings_language_en ? "Show search in library and dialogs" : "Показывать поиск в библиотеке и модальных окнах",
        settings_search, 1, 132);

    create_settings_toggle_row(settings_screen,
        settings_language_en ? "Virtual keyboard" : "Экранная клавиатура",
        settings_language_en ? "Show the on-screen text keyboard" : "Показывать клавиатуру для ввода текста",
        settings_keyboard, 2, 182);
}

// ─── Battery indicator functions ───────────────────────────────────
// ─── Battery indicator functions ───────────────────────────────────

static void battery_timer_cb(lv_timer_t* timer) {
    (void)timer;

    int pct = read_battery_percentage();
    if (pct == battery_last_pct) return;
    battery_last_pct = pct;

    char buf[16];
    snprintf(buf, sizeof(buf), "%d%%", pct);
    lv_label_set_text(battery_label, buf);

    lv_color_t color;
    if (pct <= 20) {
        color = lv_color_hex(0xEF5350);
    } else if (pct <= 50) {
        color = lv_color_hex(0xFF9800);
    } else {
        color = lv_color_hex(0xFFFFFF);
    }
    lv_obj_set_style_text_color(battery_label, color, 0);
}

// ─── Focus navigation (5D Rocker joystick) ────────────────────────
// Grid-based focus navigation. Each screen exposes a set of focusable
// buttons organised as a grid (rows × cols). Visible buttons that share a
// horizontal band form a row and are ordered into columns left→right, so
// every button receives an explicit (row, col) coordinate. The joystick
// moves the highlight between grid cells (up/down stay in the same column,
// left/right stay in the same row); pressing the center activates the
// focused button. The focused button is highlighted with a coloured border.
// A focusable widget is recognised by LVGL's SCROLL_ON_FOCUS flag combined
// with SCROLLABLE being cleared (lv_btn / lv_switch).

#define FOCUS_MAX 48
#define FOCUS_ROW_BAND 16  // vertical tolerance (px) used to group a row

typedef struct {
    lv_obj_t* obj;
    int row;
    int col;
} focus_item_t;

static focus_item_t focus_items[FOCUS_MAX];
// Keep focus traversal scratch space off the Arduino loopTask stack.
static lv_obj_t* focus_gathered[FOCUS_MAX];
static int focus_column_counters[FOCUS_MAX];
static int focus_count = 0;
static int focus_index = -1;

static bool focus_is_button(lv_obj_t* obj) {
    return obj != nullptr &&
           lv_obj_has_flag(obj, LV_OBJ_FLAG_SCROLL_ON_FOCUS) &&
           !lv_obj_has_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static void focus_clear_highlight() {
    if (focus_index >= 0 && focus_index < focus_count) {
        lv_obj_clear_state(focus_items[focus_index].obj, LV_STATE_FOCUSED);
    }
    focus_index = -1;
}

static void focus_apply(int index) {
    if (focus_count == 0) { focus_index = -1; return; }
    focus_clear_highlight();
    if (index < 0) index = 0;
    if (index >= focus_count) index = focus_count - 1;
    focus_index = index;
    lv_obj_add_state(focus_items[focus_index].obj, LV_STATE_FOCUSED);
}

static void focus_collect(lv_obj_t* parent, lv_obj_t* out[], int* n) {
    uint32_t cnt = lv_obj_get_child_cnt(parent);
    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t* child = lv_obj_get_child(parent, i);
        if (focus_is_button(child) && !lv_obj_has_flag(child, LV_OBJ_FLAG_HIDDEN)) {
            // Skip buttons nested inside another button (e.g. per-row
            // "Записать"/delete inside a library row) to keep focus flat.
            if (!focus_is_button(lv_obj_get_parent(child))) {
                if (*n < FOCUS_MAX) out[(*n)++] = child;
            }
        }
        focus_collect(child, out, n);
    }
}

void ui_focus_rebuild() {
    focus_clear_highlight();
    focus_count = 0;

    int n = 0;
    lv_obj_t* scr = lv_scr_act();
    if (scr != nullptr) focus_collect(scr, focus_gathered, &n);

    if (n == 0) { focus_index = -1; return; }

    // Sort collected buttons by grid position: top→bottom (y center), and
    // for equal rows left→right (x center). Stable so dynamic lists keep order.
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            lv_area_t a1, a2;
            lv_obj_get_coords(focus_gathered[j], &a1);
            lv_obj_get_coords(focus_gathered[j + 1], &a2);
            int cy1 = a1.y1 + (a1.y2 - a1.y1) / 2;
            int cy2 = a2.y1 + (a2.y2 - a2.y1) / 2;
            int cx1 = a1.x1 + (a1.x2 - a1.x1) / 2;
            int cx2 = a2.x1 + (a2.x2 - a2.x1) / 2;
            if (cy1 > cy2 || (cy1 == cy2 && cx1 > cx2)) {
                lv_obj_t* tmp = focus_gathered[j];
                focus_gathered[j] = focus_gathered[j + 1];
                focus_gathered[j + 1] = tmp;
            }
        }
    }

    // Assign grid rows by clustering y-centers that fall within a band, then
    // assign columns left→right within each row (preserved by the sort).
    int row = 0;
    int row_cy = 0;
    memset(focus_column_counters, 0, sizeof(focus_column_counters));
    for (int i = 0; i < n; i++) {
        lv_area_t a;
        lv_obj_get_coords(focus_gathered[i], &a);
        int cy = a.y1 + (a.y2 - a.y1) / 2;
        if (i == 0) {
            row_cy = cy;
        } else if (cy - row_cy > FOCUS_ROW_BAND) {
            row++;
            row_cy = cy;
        }
        focus_items[focus_count].obj = focus_gathered[i];
        focus_items[focus_count].row = row;
        focus_items[focus_count].col = focus_column_counters[row]++;
        focus_count++;

        lv_obj_set_style_border_width(focus_gathered[i], 3, LV_STATE_FOCUSED);
        lv_obj_set_style_border_color(focus_gathered[i], lv_color_hex(0xFFC107), LV_STATE_FOCUSED);
        lv_obj_set_style_border_opa(focus_gathered[i], LV_OPA_COVER, LV_STATE_FOCUSED);
    }

    focus_apply(0);
}

void ui_joystick_move(int dir) {
    if (focus_count == 0 || focus_index < 0) {
        ui_focus_rebuild();
    }
    if (focus_count == 0 || focus_index < 0) return;

    int cur_row = focus_items[focus_index].row;
    int cur_col = focus_items[focus_index].col;

    int best = -1;
    int best_score = 0x7fffffff;
    for (int i = 0; i < focus_count; i++) {
        if (i == focus_index) continue;
        int dr = focus_items[i].row - cur_row;
        int dc = focus_items[i].col - cur_col;
        int score = 0x7fffffff;

        switch (dir) {
            case 0: if (dr < 0) score = (-dr) * 8 + (dc < 0 ? -dc : dc); break;  // up
            case 1: if (dr > 0) score = dr * 8 + (dc < 0 ? -dc : dc); break;     // down
            case 2: if (dc < 0) score = (-dc) * 8 + (dr < 0 ? -dr : dr); break;  // left
            case 3: if (dc > 0) score = dc * 8 + (dr < 0 ? -dr : dr); break;     // right
            default: return;
        }
        if (score < best_score) { best_score = score; best = i; }
    }

    if (best >= 0) {
        focus_apply(best);
    }
}

void ui_joystick_activate() {
    if (focus_index < 0 || focus_index >= focus_count) return;
    lv_event_send(focus_items[focus_index].obj, LV_EVENT_CLICKED, nullptr);
}

void ui_joystick_reset() {
    // Cancel any running operation (emulation, write)
    if (emu_has_key()) emu_clear_key();
    if (writer_is_busy()) writer_reset();
    if (current_screen != SCREEN_MAIN_MENU) {
        ui_show_screen(SCREEN_MAIN_MENU);
    }
}

// ─── UI init ──────────────────────────────────────────────────────

static void refresh_screens_after_language_change(void* user_data) {
    (void)user_data;

    // Clear focus references before rebuilding objects; they point into the
    // screens that are about to be cleaned and would otherwise become stale.
    focus_clear_highlight();
    focus_count = 0;
    focus_index = -1;

    ui_create_main_menu();
    ui_create_read_screen();
    ui_create_emulate_screen();
    ui_create_write_screen();
    ui_create_library_screen();
    ui_create_save_key_screen();
    ui_create_blank_select_screen();
    ui_create_settings_screen();
    ui_show_screen(SCREEN_SETTINGS);
}

void ui_init() {
    load_settings();

    // Verify that the generated font exposes both Latin and Cyrillic glyphs.
    lv_font_glyph_dsc_t latin_glyph = {};
    lv_font_glyph_dsc_t cyrillic_glyph = {};
    const bool latin_font_ok = lv_font_get_glyph_dsc(&ui_font_cyrillic_14, &latin_glyph, 'A', 0);
    const bool cyrillic_font_ok = lv_font_get_glyph_dsc(&ui_font_cyrillic_14, &cyrillic_glyph, 0x0410, 0);
    Serial.printf("[UI] Font glyph test: Latin=%s Cyrillic=%s\n",
        latin_font_ok ? "OK" : "MISSING", cyrillic_font_ok ? "OK" : "MISSING");

    ui_create_main_menu();
    ui_create_read_screen();
    ui_create_emulate_screen();
    ui_create_write_screen();
    ui_create_library_screen();
    ui_create_save_key_screen();
    ui_create_blank_select_screen();
    ui_create_settings_screen();

    read_timer = lv_timer_create(read_timer_cb, 300, nullptr);
    emu_timer = lv_timer_create(emu_timer_cb, 300, nullptr);
    write_timer = lv_timer_create(write_timer_cb, 300, nullptr);
    library_timer = lv_timer_create(library_timer_cb, 2000, nullptr);

    // Battery indicator on top layer (visible on all screens)
    battery_label = lv_label_create(lv_layer_top());
    lv_label_set_text(battery_label, ui_translate("--%"));
    lv_obj_set_style_text_font(battery_label, &ui_font_cyrillic_12, 0);
    lv_obj_set_style_text_color(battery_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(battery_label, LV_ALIGN_TOP_RIGHT, -6, 6);
    battery_timer = lv_timer_create(battery_timer_cb, 3000, nullptr);
    lv_timer_ready(battery_timer);  // fire immediately on first tick

    apply_all_settings();

    ui_show_screen(SCREEN_MAIN_MENU);
}

static void ui_hide_all_virtual_keyboards() {
    lv_obj_t* keyboards[] = {
        emu_library_search_keyboard,
        write_library_search_keyboard,
        library_search_keyboard,
        save_keyboard
    };
    for (lv_obj_t* keyboard : keyboards) {
        if (keyboard != nullptr && lv_obj_is_valid(keyboard)) {
            lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

void ui_show_screen(screen_id_t screen) {
    // Keyboards live on LVGL's global top layer; explicitly hide them before
    // changing screens so they cannot remain over an unrelated menu.
    ui_hide_all_virtual_keyboards();
    if (screen == SCREEN_READ && current_screen != SCREEN_READ) {
        key_ever_detected = false;
        last_key_seen_ms = 0;
        if (read_status_label != nullptr) {
            lv_label_set_text(read_status_label, ui_translate("Ожидание ключа..."));
            lv_obj_set_style_text_color(read_status_label, lv_color_hex(0x1565C0), 0);
        }
        if (read_protocol_label != nullptr) lv_label_set_text(read_protocol_label, ui_translate(""));
        if (read_id_label != nullptr) lv_label_set_text(read_id_label, ui_translate(""));
        if (read_hint_label != nullptr) lv_label_set_text(read_hint_label, ui_translate("Поднесите ключ к считывателю DS9092"));
        if (read_save_btn != nullptr) lv_obj_add_flag(read_save_btn, LV_OBJ_FLAG_HIDDEN);
        if (read_write_btn != nullptr) lv_obj_add_flag(read_write_btn, LV_OBJ_FLAG_HIDDEN);
    }

    // Drop focus on the outgoing screen before (re)creating targets
    focus_clear_highlight();
    focus_count = 0;
    focus_index = -1;

    lv_obj_t* target = nullptr;
    switch (screen) {
        case SCREEN_MAIN_MENU: target = main_menu_screen; break;
        case SCREEN_READ:      target = read_screen;      break;
        case SCREEN_EMULATE:   target = emulate_screen;    break;
        case SCREEN_WRITE:     target = write_screen;      break;
        case SCREEN_LIBRARY:
            ui_library_refresh();
            target = library_screen;
            break;
        case SCREEN_SAVE_KEY:
            if (save_key_screen != nullptr) {
                lv_obj_clean(save_key_screen);
            }
            ui_create_save_key_screen();
            target = save_key_screen;
            break;
        case SCREEN_WRITE_BLANK_SELECT:
            if (blank_select_screen != nullptr) {
                lv_obj_clean(blank_select_screen);
            }
            ui_create_blank_select_screen();
            target = blank_select_screen;
            break;
        case SCREEN_SETTINGS:
            target = settings_screen;
            break;
        default:               return;
    }
    if (target != nullptr) {
        lv_scr_load(target);
        current_screen = screen;
        ui_focus_rebuild();
    }
}

screen_id_t ui_get_current_screen() {
    return current_screen;
}