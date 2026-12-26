#include "panel.h"

#include "../ui.h"

Clay_ElementDeclaration PanelConfig(Clay_ElementDeclaration overrides) {
    Clay_ElementDeclaration defaults = {
        .layout = {
            .padding = CLAY_PADDING_ALL(PAD_3),
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
        },
        .cornerRadius = CLAY_CORNER_RADIUS(RADIUS_XL),
        .border = {
            .color = COLOR_TEXT,
            .width = CLAY_BORDER_OUTSIDE(BORDER_LG),
        },
    };

    return MergeDeclaration(defaults, overrides);
}
