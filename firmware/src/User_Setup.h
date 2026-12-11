// User_Setup.h — TFT_eSPI configuration for Freenove ESP32-S3 Display FNK0104B
//
// This file mirrors the official Freenove "TFT_eSPI_Setups_v1.3" preset
//   TFT_eSPI_Setups/FNK0104AB_2.8_240x320_ILI9341.h
// for the 2.8" ILI9341 panel (240x320 native) that is soldered on the
// FNK0104B board. TFT_eSPI is loaded through src/tft_setup.h (the library's
// "sketch setup" hook), so the pins below are what the panel actually uses.
//
// IMPORTANT: the display is an on-board peripheral, so these pins are fixed by
// the board schematic and must not be reassigned. The custom peripherals
// (DS9092, emulation, battery divider, 5D rocker, SD) are documented in README.md
// and wired to separate GPIOs.

// Report a clear name in the "Read_User_Setup" diagnostic.
#define USER_SETUP_INFO "FNK0104B"

// ── Section 1: driver ─────────────────────────────────────────────
// Freenove uses the alternative ILI9341 driver (see TFT_eSPI issue #1172).
#define ILI9341_2_DRIVER

// Colour order and inversion as used by the Freenove FNK0104AB preset.
#define TFT_RGB_ORDER TFT_BGR
#define TFT_INVERSION_ON

// ── Section 2: pins ───────────────────────────────────────────────
// Native panel resolution (portrait). main.cpp uses setRotation(1) for the
// 320x240 landscape UI.
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

#define TFT_MISO 13
#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_CS   10   // Chip select control pin
#define TFT_DC   46   // Data/Command control pin
#define TFT_RST  -1   // Reset tied to board reset (Freenove preset)
#define TFT_BL   45   // LED back-light control pin
#define TOUCH_CS -1    // No TFT_eSPI resistive touch; FT6336U is handled separately

#define TFT_BACKLIGHT_ON HIGH

// SPI clock
#define SPI_FREQUENCY 40000000

// Freenove preset selects the HSPI peripheral for the panel.
#define USE_HSPI_PORT

// ── Section 3: fonts ──────────────────────────────────────────────
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF

// Smooth font (required by the Freenove preset)
#define SMOOTH_FONT
