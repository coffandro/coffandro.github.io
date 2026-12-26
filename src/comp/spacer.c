#include "spacer.h"

#include "../../clay.h"

void Spacer(float height) {
    CLAY_AUTO_ID({
        .layout = {
            .sizing = { .height = CLAY_SIZING_FIXED(height) },
        },
    }) {}
}
