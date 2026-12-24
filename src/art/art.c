#include "art.h"

#include "../../clay.h"
#include "../ui.h"

void CreateArtPageLayout() {
    CLAY(CLAY_ID("ArtPage"), {

    }) {
        CLAY_TEXT(CLAY_STRING("Hello from Art!"), {
            .fontSize = TEXT_XL,
            .textColor = COLOR_TEXT,
        });
    }
}