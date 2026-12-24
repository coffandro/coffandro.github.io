#include "index.h"

#include "../../clay.h"
#include "../ui.h"

void CreateIndexPageLayout() {
    CLAY(CLAY_ID("IndexPage"), {

    }) {
        CLAY_TEXT(CLAY_STRING("Hello from index!"), {
            .fontSize = TEXT_XL,
            .textColor = COLOR_TEXT,
        });
    }
}