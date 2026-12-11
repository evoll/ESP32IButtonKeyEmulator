#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#include <lvgl.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_attr.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "FT6336U.h"
#include "ui_screens.h"
#include "ibutton_emulator.h"
#include "ibutton_reader.h"
#include "ibutton_writer.h"
#include "key_storage.h"
#include "web_server.h"
#include "joystick.h"
#include "firmware_version.h"

// RTC no-init memory survives software resets. A magic value prevents
// reporting arbitrary power-on RAM contents as a valid previous boot stage.
static constexpr uint32_t DIAGNOSTIC_RTC_MAGIC = 0x4942544E; // "IBTN"
RTC_NOINIT_ATTR static uint32_t diagnostic_rtc_magic;
RTC_NOINIT_ATTR static uint32_t diagnostic_last_stage;

static void diagnostic_stage(uint32_t stage, const char* name) {
    diagnostic_last_stage = stage;
    Serial.printf("[BOOT] STAGE %lu: %s | heap=%u internal=%u psram=%u\n",
        (unsigned long)stage, name, (unsigned)ESP.getFreeHeap(),
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        (unsigned)ESP.getFreePsram());
    Serial.flush();
}

// Display dimensions
static const uint16_t TFT_W = 320;
static const uint16_t TFT_H = 240;

// Touch pin definitions for FNK0104B (external touch panel wiring)
static const int TOUCH_SDA = 16;
static const int TOUCH_SCL = 15;
static const int TOUCH_RST = 18;
static const int TOUCH_INT = 17;

// LVGL display buffer — use PSRAM if available
static lv_disp_draw_buf_t disp_buf;
static lv_color_t* buf;

// LVGL display driver
static lv_disp_drv_t disp_drv;

// LVGL input device driver
static lv_indev_drv_t indev_drv;

// Objects
static TFT_eSPI tft = TFT_eSPI();
// Freenove FT6336U capacitive touch controller (I2C).
static FT6336U touch_controller(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT);
// Touch availability flag. The local FT6336U driver bounds I2C retries; the
// initial probe disables touch when the controller is not detected.
static bool touch_available = false;

// LVGL display flush callback
static void disp_flush(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* color_p) {
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t*)&color_p->full, w * h, true);
    tft.endWrite();

    lv_disp_flush_ready(drv);
}

// LVGL touch read callback.
// The FT6336U reports coordinates in the panel's native portrait frame
// (240x320). The display is driven in landscape (setRotation(1), 320x240),
// so the touch coordinates are rotated to match the UI.
static void touch_read(lv_indev_drv_t* drv, lv_indev_data_t* data) {
    (void)drv;
    static uint16_t last_x = 0;
    static uint16_t last_y = 0;

    if (!touch_available) {
        data->point.x = last_x;
        data->point.y = last_y;
        data->state = LV_INDEV_STATE_REL;
        return;
    }

    // FT6336U scan() returns the current touch points; tp[0] is the primary.
    FT6336U_TouchPointType tp = touch_controller.scan();
    if (tp.touch_count > 0) {
        uint16_t tx = tp.tp[0].x;  // 0..239 (portrait width)
        uint16_t ty = tp.tp[0].y;  // 0..319 (portrait height)

        // Portrait -> landscape (rotation 1). If the touch is mirrored on the
        // real hardware, swap the two lines or use the mirrored expressions
        // noted below.
        last_x = ty;                 // 0..319
        last_y = (TFT_H - 1) - tx;   // 0..239
        // mirrored alternative: last_x = (TFT_W - 1) - ty; last_y = tx;

        data->point.x = last_x;
        data->point.y = last_y;
        data->state = LV_INDEV_STATE_PR;
    } else {
        data->point.x = last_x;
        data->point.y = last_y;
        data->state = LV_INDEV_STATE_REL;
    }
}

// LVGL tick timer
static void lv_tick_task(void* arg) {
    (void)arg;
    lv_tick_inc(1);
}

// Battery voltage divider on FNK0104B is connected to GPIO9.
#define BATTERY_PIN 9

// Wakeup grace period: after waking from deep sleep the RST button is still
// held, so ignore it briefly to avoid a spurious "cancel" press.
static const unsigned long RST_WAKE_IGNORE_MS = 1000;

// Shared battery percentage reader
int read_battery_percentage() {
    // Freenove's FNK0104B example reads calibrated millivolts on GPIO9
    // and multiplies by 2 for the on-board battery divider.
    constexpr int NUM_SAMPLES = 8;
    uint32_t sum_pin_mv = 0;
    for (int i = 0; i < NUM_SAMPLES; ++i) {
        sum_pin_mv += static_cast<uint32_t>(analogReadMilliVolts(BATTERY_PIN));
        delay(1);
    }

    const uint32_t battery_mv = (sum_pin_mv / NUM_SAMPLES) * 2U;
    if (battery_mv < 100U) return 0;

    // Approximate Li-ion state-of-charge mapping; voltage-to-capacity is
    // chemistry/load dependent and is not a calibrated fuel gauge.
    const int percentage = map(static_cast<long>(battery_mv), 3300L, 4200L, 0L, 100L);
    return constrain(percentage, 0, 100);
}

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.printf("iButton Key Emulator — firmware %s\n", IBUTTON_FIRMWARE_VERSION);
    Serial.println("Board: Freenove ESP32-S3 FNK0104B");

    const esp_reset_reason_t reset_reason = esp_reset_reason();
    Serial.printf("[BOOT] reset_reason=%d", static_cast<int>(reset_reason));
    if (diagnostic_rtc_magic == DIAGNOSTIC_RTC_MAGIC) {
        Serial.printf(" previous_stage=%lu\n", (unsigned long)diagnostic_last_stage);
    } else {
        Serial.println(" previous_stage=unknown (cold boot or RTC diagnostic data unavailable)");
    }
    diagnostic_rtc_magic = DIAGNOSTIC_RTC_MAGIC;
    diagnostic_last_stage = 0;
    Serial.flush();

    // Initialize TFT display.
    // FNK0104B native panel is 240x320 portrait; rotation 1 gives the
    // 320x240 landscape UI that ui_screens.cpp is laid out for.
    diagnostic_stage(10, "before TFT begin");
    tft.begin();
    diagnostic_stage(11, "after TFT begin");
    tft.setRotation(1);
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextSize(1);
    tft.drawString("Initializing...", 10, 10, 2);
    diagnostic_stage(12, "TFT initialized and splash drawn");

    // Battery voltage input from the FNK0104B 1:2 divider.
    pinMode(BATTERY_PIN, INPUT);

    // Backlight on
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);

    // Start the FT6336U bus using the pins assigned by the FNK0104B board.
    // The device is optional; failed probing must never block the UI startup.
    Serial.println("Initializing FT6336U touch...");
    diagnostic_stage(20, "before touch begin");
    touch_controller.begin();
    diagnostic_stage(21, "after touch begin");  // Initializes Wire on GPIO16/GPIO15 and resets FT6336U.
    Wire.setTimeOut(20);       // Apply timeout after Wire.begin() in the driver.
    Wire.beginTransmission(0x38);
    touch_available = (Wire.endTransmission() == 0);
    if (touch_available) {
        Serial.println("Touch initialized");
    } else {
        Serial.println("FT6336U not detected — touch disabled, use the 5D Rocker");
    }

    // Initialize LVGL
    diagnostic_stage(30, "before lv_init");
    lv_init();
    diagnostic_stage(31, "after lv_init");

    // Allocate display buffer — prefer PSRAM when available, otherwise fall
    // back to internal RAM so the device boots even without working PSRAM.
    size_t buf_size = TFT_W * 40;  // 40 lines of 320px = 12800 pixels
    size_t buf_bytes = buf_size * sizeof(lv_color_t);

    buf = nullptr;
    diagnostic_stage(32, "before LVGL buffer allocation");
    Serial.printf("[BOOT] psramFound=%d\n", psramFound() ? 1 : 0);
    if (psramFound()) {
        buf = (lv_color_t*)ps_malloc(buf_bytes);
        if (buf != nullptr) {
            Serial.printf("LVGL buffer: %u bytes in PSRAM\n", (unsigned)buf_bytes);
        } else {
            Serial.println("PSRAM found but allocation failed — falling back to internal RAM");
        }
    }

    if (buf == nullptr) {
        buf = (lv_color_t*)heap_caps_malloc(buf_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        if (buf == nullptr) {
            buf = (lv_color_t*)malloc(buf_bytes);
        }
        if (buf != nullptr) {
            Serial.printf("LVGL buffer: %u bytes in internal RAM\n", (unsigned)buf_bytes);
        }
    }

    if (buf == nullptr) {
        while (true) {
            Serial.println("FATAL: could not allocate LVGL display buffer — halting");
            delay(1000);
        }
    }

    diagnostic_stage(33, "LVGL buffer allocated");
    lv_disp_draw_buf_init(&disp_buf, buf, nullptr, buf_size);

    // Display driver
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = TFT_W;
    disp_drv.ver_res = TFT_H;
    disp_drv.flush_cb = disp_flush;
    disp_drv.draw_buf = &disp_buf;
    lv_disp_drv_register(&disp_drv);
    diagnostic_stage(34, "LVGL display driver registered");

    // Touch input driver
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read;
    lv_indev_drv_register(&indev_drv);
    diagnostic_stage(35, "LVGL input driver registered");

    // LVGL tick timer (1ms)
    const esp_timer_create_args_t lv_tick_timer_args = {
        .callback = &lv_tick_task,
        .name = "lv_tick"
    };
    esp_timer_handle_t lv_tick_timer = nullptr;
    esp_timer_create(&lv_tick_timer_args, &lv_tick_timer);
    esp_timer_start_periodic(lv_tick_timer, 1000);

    // Initialize UI
    diagnostic_stage(40, "before ui_init");
    ui_init();
    diagnostic_stage(41, "after ui_init");

    // Initialize key emulator on EMU_PIN
    diagnostic_stage(50, "before emu_init");
    emu_init(EMU_PIN);
    diagnostic_stage(51, "after emu_init");
    Serial.printf("Emulation output on GPIO %d\n", EMU_PIN);

    // Initialize iButton writer
    diagnostic_stage(60, "before writer_init");
    writer_init();
    diagnostic_stage(61, "after writer_init");
    Serial.println("iButton writer initialized");

    // Initialize SD card key storage
    diagnostic_stage(70, "before SD card init");
    if (key_storage_init()) {
        Serial.printf("Persistent key storage initialized, keys file: " KEY_STORAGE_FILE "\n");
        int key_count = key_storage_count();
        Serial.printf("Keys in library: %d\n", key_count);
    } else {
        Serial.println("Persistent key storage unavailable — library operations disabled");
    }

    // Initialize 5D Rocker joystick + SET/RST buttons
    diagnostic_stage(80, "before joystick_init");
    joystick_init();
    diagnostic_stage(81, "after joystick_init");
    Serial.println("5D Rocker joystick + SET/RST initialized");

    // If we woke from deep sleep via the RST button, ignore its release briefly
    const uint32_t wakeup_causes = esp_sleep_get_wakeup_causes();
    if (wakeup_causes & BIT(ESP_SLEEP_WAKEUP_EXT0)) {
        joystick_rst_ignore_until(millis() + RST_WAKE_IGNORE_MS);
        Serial.println("Woke from deep sleep via RST button");
    }

    // Configure EXT0 wake from deep sleep — wake when RST pulls GPIO LOW
    esp_sleep_enable_ext0_wakeup((gpio_num_t)RST_BTN_PIN, LOW);
    Serial.printf("Deep sleep wake-up configured on RST button (GPIO %d)\n", RST_BTN_PIN);

    // Initialize web server (WiFi AP + HTTP API)
    diagnostic_stage(90, "before web_server_init");
    web_server_init();
    diagnostic_stage(91, "after web_server_init");

    diagnostic_stage(100, "setup complete");
    // Stage 0 is the explicit marker that setup completed successfully.
    diagnostic_last_stage = 0;
    Serial.println("[BOOT] startup completed; retained stage set to 0");
    Serial.println("Setup complete — showing main menu");
    Serial.printf("DS9092 iButton reader on GPIO %d\n", DS9092_PIN);
}

void loop() {
    // Track the minimum free stack of Arduino's loopTask while interacting
    // with LVGL. This makes stack pressure observable before the canary trips.
    static uint32_t last_stack_report_ms = 0;
    const uint32_t now_ms = millis();
    if (now_ms - last_stack_report_ms >= 2000) {
        last_stack_report_ms = now_ms;
        const UBaseType_t free_stack_words = uxTaskGetStackHighWaterMark(nullptr);
        const uint32_t free_stack_bytes = free_stack_words * sizeof(StackType_t);
        Serial.printf("[DIAG] loopTask stack low-water: %lu bytes free (%lu words)\n",
            (unsigned long)free_stack_bytes, (unsigned long)free_stack_words);
        if (free_stack_bytes < 1024) {
            Serial.println("[DIAG] WARNING: loopTask stack margin below 1 KiB");
        }
    }
    // Poll joystick + SET/RST inputs and dispatch events
    joystick_loop();

    joystick_event_t ev;
    while ((ev = joystick_poll()) != JOY_NONE) {
        switch (ev) {
            case JOY_UP:    ui_joystick_move(0); break;
            case JOY_DOWN:  ui_joystick_move(1); break;
            case JOY_LEFT:  ui_joystick_move(2); break;
            case JOY_RIGHT: ui_joystick_move(3); break;
            case JOY_CENTER: ui_joystick_activate(); break;
            case JOY_SET:
                Serial.println("SET pressed — switching to Read");
                ui_show_screen(SCREEN_READ);
                break;
            case JOY_RST_SHORT:
                Serial.println("RST short press — cancel / main menu");
                ui_joystick_reset();
                break;
            case JOY_RST_LONG:
                Serial.println("RST held 5s — entering deep sleep");
                delay(100);
                esp_deep_sleep_start();
                break;
            default: break;
        }
    }

    // Handle LVGL tasks
    lv_task_handler();

    // Advance the iButton writer state machine without blocking the HTTP server.
    writer_update();

    // Sample all supported iButton protocols for UI and the HTTP API.
    if (!writer_is_busy()) {
        ibutton_update();
    }

    // Run emulation task when emulation is active
    emu_task();

    // Handle web server tasks (WiFi status checks)
    web_server_loop();

    // Small delay to prevent watchdog issues
    delay(5);
}