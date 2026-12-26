#include "ui.h"

#include <stdlib.h>
#include <string.h>
#include "../clay.h"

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
const int RADIUS_ROUND = 999999; // So high it can never not be round.

const int TEXT_SM = 14;
const int TEXT_MD = 16;
const int TEXT_LG = 18;
const int TEXT_XL = 20;
const int TEXT_2XL = 24;
const int TEXT_3XL = 30;
const int TEXT_5XL = 48;

const int FONT_NORMAL = 0;
const int FONT_BOLD = 1;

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

// Copies src over dst, unless src is all zeroes.
static void MergeBytes(void *dst, const void *src, size_t size) {
    const unsigned char *bytes = src;

    for (size_t i = 0; i < size; i++) {
        if (bytes[i] != 0) {
            memcpy(dst, src, size);
            return;
        }
    }
}

#define MERGE(field) MergeBytes(&base.field, &overrides.field, sizeof(base.field))

Clay_ElementDeclaration MergeDeclaration(Clay_ElementDeclaration base, Clay_ElementDeclaration overrides) {
    MERGE(layout.sizing.width);
    MERGE(layout.sizing.height);
    MERGE(layout.padding.left);
    MERGE(layout.padding.right);
    MERGE(layout.padding.top);
    MERGE(layout.padding.bottom);
    MERGE(layout.childGap);
    MERGE(layout.childAlignment.x);
    MERGE(layout.childAlignment.y);
    MERGE(layout.layoutDirection);

    MERGE(backgroundColor);
    MERGE(overlayColor);
    MERGE(cornerRadius.topLeft);
    MERGE(cornerRadius.topRight);
    MERGE(cornerRadius.bottomLeft);
    MERGE(cornerRadius.bottomRight);

    MERGE(border.color);
    MERGE(border.width.left);
    MERGE(border.width.right);
    MERGE(border.width.top);
    MERGE(border.width.bottom);
    MERGE(border.width.betweenChildren);

    MERGE(aspectRatio.aspectRatio);
    MERGE(image.imageData);
    MERGE(custom.customData);
    MERGE(userData);

    // These only do anything when switched on, so they're replaced as a whole.
    if (overrides.floating.attachTo) base.floating = overrides.floating;
    if (overrides.clip.horizontal || overrides.clip.vertical) base.clip = overrides.clip;
    if (overrides.transition.handler) base.transition = overrides.transition;

    return base;
}

#undef MERGE
