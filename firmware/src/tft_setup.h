// tft_setup.h — official TFT_eSPI "sketch setup" hook.
// TFT_eSPI.h checks `__has_include(<tft_setup.h>)` and loads this file before
// User_Setup_Select.h, so the custom display configuration lives here (and, in
// turn, in User_Setup.h). The unique filename avoids colliding with the
// library's own default User_Setup.h during include resolution.
#include "User_Setup.h"