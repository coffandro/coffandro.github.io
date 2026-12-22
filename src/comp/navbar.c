#include "navbar.h"

#include "../ui.h"
#include "../app_state.h"

#include "../../clay.h"
#include "button.h"

void NavAnchor(Clay_String string, Clay_String link, Direction dir) {
    CLAY_AUTO_ID({
        .layout = {
            .sizing = {
                .width = CLAY_SIZING_GROW(0),
                .height = CLAY_SIZING_GROW(0)
            },
            .childAlignment = { .x = CLAY_ALIGN_X_LEFT, .y = CLAY_ALIGN_Y_CENTER },
            .padding = CLAY_PADDING_ALL(PAD_2)
        },
        .backgroundColor = Clay_Hovered() ? COLOR_HOVER : COLOR_BG,
        .border = {
            .width = {
                .left = dir == LEFT ? BORDER_MD : 0,
                .right = dir == LEFT ? BORDER_SM : BORDER_MD,
                .top = BORDER_MD,
                .bottom = BORDER_MD,
            },
            .color = COLOR_TEXT,
        },
        .cornerRadius = {
            .topLeft = dir == LEFT ? RADIUS_XL : 0,
            .topRight = dir == RIGHT ? RADIUS_XL : 0,
            .bottomLeft = dir == LEFT ? RADIUS_XL : 0,
            .bottomRight = dir == RIGHT ? RADIUS_XL : 0,
        },
        .userData = FrameAllocateCustomData((CustomHTMLData) {
            .cursorPointer = true,
        }),
    }) {
        Anchor(string, link, false);
    }
}

void Navbar() {
    CLAY(CLAY_ID("Navbar"), {
        .layout = {
            .layoutDirection = GetSizeBP() < SM ? CLAY_TOP_TO_BOTTOM : CLAY_LEFT_TO_RIGHT,
            .sizing = {
                .width = CLAY_SIZING_GROW(0),
                .height = CLAY_SIZING_FIT(0),
            },
            .padding = CLAY_PADDING_ALL(PAD_3),
            .childGap = PAD_2,
        },
        .border = {
            .width = {
                .left = BORDER_LG,
                .right = BORDER_LG,
                .top = 0,
                .bottom = BORDER_LG,
            },
            .color = COLOR_TEXT,
        },
        .cornerRadius = {
            .topLeft = 0,
            .topRight = 0,
            .bottomLeft = RADIUS_XL,
            .bottomRight = RADIUS_XL,
        },
    }) {
        CLAY(CLAY_ID("NavbarLeftContainer"), {
            .layout = {
                .sizing = { .width = CLAY_SIZING_GROW(0) },
                .padding = CLAY_PADDING_ALL(0)
            },
        }) {
            NavAnchor(CLAY_STRING("Home"), CLAY_STRING("https://google.com"), LEFT);
            NavAnchor(CLAY_STRING("Art"), CLAY_STRING("https://google.com"), RIGHT);    
        }

        CLAY(CLAY_ID("NavbarRightContainer"), {
            .layout = {
                .sizing = { .width = CLAY_SIZING_GROW(0) },
                .padding = CLAY_PADDING_ALL(0)
            },
        }) {
            NavAnchor(CLAY_STRING("Games"), CLAY_STRING("https://google.com"), LEFT);
            NavAnchor(CLAY_STRING("Web Dev"), CLAY_STRING("https://google.com"), RIGHT);
        }
    }
}