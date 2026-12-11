#ifndef UI_SCREENS_H
#define UI_SCREENS_H

#include <lvgl.h>
#include "ibutton_reader.h"
#include "ibutton_emulator.h"
#include "ibutton_writer.h"
#include "key_storage.h"

typedef enum {
    SCREEN_NONE = 0,
    SCREEN_MAIN_MENU,
    SCREEN_READ,
    SCREEN_EMULATE,
    SCREEN_WRITE,
    SCREEN_LIBRARY,
    SCREEN_SAVE_KEY,
    SCREEN_WRITE_BLANK_SELECT,
    SCREEN_SETTINGS,
} screen_id_t;

void ui_init();
void ui_show_screen(screen_id_t screen);
screen_id_t ui_get_current_screen();

void ui_create_main_menu();
void ui_create_read_screen();
void ui_create_emulate_screen();
void ui_create_write_screen();
void ui_create_library_screen();
void ui_create_save_key_screen();
void ui_create_blank_select_screen();

void ui_create_settings_screen();

void ui_emulate_set_key(const emu_key_t* key);
void ui_emulate_stop();

void ui_write_start();
void ui_write_update();
void ui_write_set_key(const key_storage_entry_t* entry);

void ui_library_refresh();

bool ui_write_select_blank(blank_type_t blank);
blank_type_t ui_write_get_selected_blank();

// 5D Rocker joystick focus navigation
void ui_focus_rebuild();
void ui_joystick_move(int dir);      // 0=up, 1=down, 2=left, 3=right
void ui_joystick_activate();
void ui_joystick_reset();

#endif