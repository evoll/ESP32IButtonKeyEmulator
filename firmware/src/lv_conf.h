#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

/* Montserrat font sizes used by ui_screens.cpp. LVGL 8.x ships no
   montserrat_11, so the code uses size 12 for those labels. */
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_18 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1

/* Enable Cyrillic glyphs for fonts used in the custom virtual keyboard */
#ifndef LV_FONT_MONTSERRAT_12_CYRILLIC
#define LV_FONT_MONTSERRAT_12_CYRILLIC 1
#endif
#ifndef LV_FONT_MONTSERRAT_14_CYRILLIC
#define LV_FONT_MONTSERRAT_14_CYRILLIC 1
#endif
#ifndef LV_FONT_MONTSERRAT_16_CYRILLIC
#define LV_FONT_MONTSERRAT_16_CYRILLIC 1
#endif

#endif /* LV_CONF_H */