#include "ui.h"

#include <stdlib.h>
#include "../clay/clay.h"

const Clay_Color COLOR_BG = (Clay_Color){41, 43, 48, 255};
const Clay_Color COLOR_TEXT = (Clay_Color){255, 196, 209, 255};
const Clay_Color COLOR_HOVER = (Clay_Color){171, 108, 132, 255};
const Clay_Color COLOR_FOCUS = (Clay_Color){97, 56, 84, 255};

const int BORDER_SM = 1;
const int BORDER_MD = 2;
const int BORDER_LG = 3;
const int BORDER_XL = 4;

// (0.25 * 16(Clay->REM) = 4) * i
const int PAD_1 = 4;
const int PAD_2 = 8;
const int PAD_3 = 12;
const int PAD_4 = 16;

const int RADIUS_SM = 4;
const int RADIUS_MD = 6; // (0.375 * 16)
const int RADIUS_LG = 8; // (0.5 * 16)
const int RADIUS_XL = 12; // (0.75 * 16)

const int TEXT_SM = 14;
const int TEXT_MD = 16;
const int TEXT_LG = 18;
const int TEXT_XL = 20;
const int TEXT_2XL = 24;
const int TEXT_3XL = 30;
const int TEXT_5XL = 48;

// Window width in Clay units, the units CLAY_SIZING_FIXED() etc. use (16 units = 1rem).
float GetScreenWidth() {
    return Clay_GetLayoutDimensions().width;
}

// Window width in rem. In rem mode this follows the visitor's browser font size.
float GetScreenWidthRem() {
    return GetScreenWidth() / 16.0f;
}

// Tailwind-style breakpoints, in rem.
Size GetSizeBP() {
    float width = GetScreenWidthRem();

    if (width >= 96) {
        return DoubleXL;
    } else if (width >= 80) {
        return XL;
    } else if (width >= 64) {
        return LG;
    } else if (width >= 48) {
        return MD;
    } else if (width >= 40) {
        return SM;
    }

    return SIZE_NONE;
}