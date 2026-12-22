#ifndef _CONFIG_H
#define _CONFIG_H

#include "../clay.h"

extern const Clay_Color COLOR_BG;
extern const Clay_Color COLOR_TEXT;
extern const Clay_Color COLOR_HOVER;
extern const Clay_Color COLOR_FOCUS;

extern const int BORDER_SM;
extern const int BORDER_MD;
extern const int BORDER_LG;

extern const int PAD_1;
extern const int PAD_2;
extern const int PAD_3;
extern const int PAD_4;

extern const int RADIUS_NO;
extern const int RADIUS_SM;
extern const int RADIUS_MD;
extern const int RADIUS_LG;
extern const int RADIUS_XL;

extern const int TEXT_SM;
extern const int TEXT_MD;
extern const int TEXT_LG;
extern const int TEXT_XL;
extern const int TEXT_2XL;
extern const int TEXT_3XL;
extern const int TEXT_5XL;

typedef enum {
    LEFT,
    RIGHT,
    TOP,
    BOTTOm,
} Direction;

typedef enum {
    SIZE_NONE,
    SM,
    MD,
    LG,
    XL,
    DoubleXL,
} Size;

float GetScreenWidth();
float GetScreenWidthRem();
Size GetSizeBP();

#endif