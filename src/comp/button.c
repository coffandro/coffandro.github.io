#include "button.h"
#include "../ui.h"
#include "../app_state.h"

bool Button(Clay_String string) {
    CLAY_AUTO_ID({
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) },
        },
        .backgroundColor = Clay_Hovered() ? COLOR_HOVER : COLOR_BG,
        .border = {
            .width = {
                .left = 2,
                .right = 2,
                .top = 2,
                .bottom = 2,
            },
            .color = COLOR_TEXT
        },
        .cornerRadius = CLAY_CORNER_RADIUS(RADIUS_LG),
    }) {
        CLAY_TEXT(string, {
            .fontSize = TEXT_XL,
            .textColor = COLOR_TEXT,
        });
    }

    return false;
}

void Anchor(Clay_String string, Clay_String link, bool underline) {
    CLAY_AUTO_ID({
        .layout = {
            .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) }
        },
        .userData = FrameAllocateCustomData((CustomHTMLData) {
            .link = link,
            .cursorPointer = true,
            .disableUnderline = !underline
        }),
    }) {
        // Clicks on the label fall through to the link underneath.
        CLAY_TEXT(string, CLAY_TEXT_CONFIG({
            .fontSize = TEXT_XL,
            .textColor = COLOR_TEXT,
            .userData = FrameAllocateCustomData((CustomHTMLData) { .disablePointerEvents = true }),
        }));
    }
}
