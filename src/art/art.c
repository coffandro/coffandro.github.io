#include "art.h"

#include "../../clay.h"
#include "../comp/panel.h"
#include "../ui.h"
#include "../app_state.h"

typedef struct {
    Clay_String title;
    Clay_String image;
    float ratio; // The image's width / height
} ArtPiece;

// Static, because the renderer reads the image paths after layout is done.
static ArtPiece pieces[] = {
    { CLAY_STRING_CONST("Someone forgot their plushie in a cave :("), CLAY_STRING_CONST("/pieces/monkey_art.png"), 16.0f / 9 },
    { CLAY_STRING_CONST("Remember your god damned space suit!"), CLAY_STRING_CONST("/pieces/space_suit.png"), 16.0f / 9 },
    { CLAY_STRING_CONST("Sitting at desk"), CLAY_STRING_CONST("/pieces/sitting_at_desk.png"), 16.0f / 9 },
    { CLAY_STRING_CONST("A little voxel avatar of me"), CLAY_STRING_CONST("/pieces/coffandro.png"), 16.0f / 9 },
    { CLAY_STRING_CONST("\"Torture Hardware\" a metal album cover"), CLAY_STRING_CONST("/pieces/torture_hardware.png"), 1 },
    { CLAY_STRING_CONST("A redesign of a room at NEXT Københavns Mediegymnasium"), CLAY_STRING_CONST("/pieces/203_redesign.png"), 16.0f / 9 },
    { CLAY_STRING_CONST("I hope we can \"Agree\""), CLAY_STRING_CONST("/pieces/agree.png"), 16.0f / 9 },
    { CLAY_STRING_CONST("Chuck"), CLAY_STRING_CONST("/pieces/chuck.png"), 1},
    { CLAY_STRING_CONST("An experimental protection potion design of armor"), CLAY_STRING_CONST("/pieces/armor_protection_potion.png"), 1},
    { CLAY_STRING_CONST("An experimental protection potion design of a turtle shell"), CLAY_STRING_CONST("/pieces/turtle_protection_potion.png"), 1},
    { CLAY_STRING_CONST("An experimental protection potion design of a shield"), CLAY_STRING_CONST("/pieces/shield_protection_potion.png"), 1},
    { CLAY_STRING_CONST("An experimental health potion design of a heart"), CLAY_STRING_CONST("/pieces/heart_health_potion.png"), 1},
    { CLAY_STRING_CONST("An experimental health potion design of a dog bone, horizontal"), CLAY_STRING_CONST("/pieces/horizontal_health_potion.png"), 1},
    { CLAY_STRING_CONST("An experimental health potion design of a dog bone, vertical"), CLAY_STRING_CONST("/pieces/vertical_health_potion.png"), 1},
    { CLAY_STRING_CONST("An experimental speed potion design of a lightning strike"), CLAY_STRING_CONST("/pieces/lightning_speed_bottle.png"), 1},
    { CLAY_STRING_CONST("An experimental speed potion design of a wing"), CLAY_STRING_CONST("/pieces/wing_speed_potion.png"), 1},
    { CLAY_STRING_CONST("An experimental speed potion design of a foot"), CLAY_STRING_CONST("/pieces/foot_speed_potion.png"), 1},
    { CLAY_STRING_CONST("A christmas gift for my partner, contains a Pirate DS game"), CLAY_STRING_CONST("/pieces/skull_and_bones.gif"), 16.0f / 9},
    { CLAY_STRING_CONST("The hero image of a poster created to promote a game jam"), CLAY_STRING_CONST("/pieces/kmg_jam_poster.png"), 1},
    { CLAY_STRING_CONST("A \"jolly time\""), CLAY_STRING_CONST("/pieces/jolly_time.png"), 16.0f / 9},
};

#define PIECE_COUNT ((int)(sizeof(pieces) / sizeof(pieces[0])))

static int ArtColumns() {
    switch (GetSizeBP()) {
        case SIZE_NONE: return 1;
        case SM: return 2;
        case MD:
        case LG: return 3;
        case XL: return 4;
        default: return 5;
    }
}

static void  CreateArtPiece(ArtPiece *piece, int columns) {
    CLAY_AUTO_ID(PanelConfig((Clay_ElementDeclaration) {
        .layout = {
            // A percentage, so a half-empty last row keeps the same widths. GROW height evens out a row.
            .sizing = {.width = CLAY_SIZING_PERCENT(1.0f / columns), .height = CLAY_SIZING_GROW(0)},
            .childGap = PAD_2,
        },
        .backgroundColor = Clay_Hovered() ? COLOR_HOVER : COLOR_BG,
        .userData = FrameAllocateCustomData((CustomHTMLData) {
            .cursorPointer = true,
        }),
    })) {
        CLAY_TEXT(piece->title, CLAY_TEXT_CONFIG((Clay_TextElementConfig){
            .fontId = FONT_BOLD,
            .fontSize = TEXT_XL,
            .textColor = COLOR_TEXT,
            .textAlignment = CLAY_TEXT_ALIGN_CENTER,
        }));

        // Pushes the pictures to the bottom, so they line up when titles wrap differently.
        CLAY_AUTO_ID({.layout = {.sizing = {.width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0)}}}) {}

        // A square box with the picture centered in it.
        CLAY_AUTO_ID({
            .layout = {
                .sizing = {.width = CLAY_SIZING_GROW(0)},
                .childAlignment = {.x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER},
            },
            .aspectRatio = {1},
        }) {
            CLAY_AUTO_ID({
                .layout = {
                    // Tall pictures are narrower than the box, so their height fits it.
                    .sizing = {.width = piece->ratio >= 1 ? CLAY_SIZING_GROW(0) : CLAY_SIZING_PERCENT(piece->ratio)},
                },
                .cornerRadius = CLAY_CORNER_RADIUS(RADIUS_LG),
                .image = {.imageData = &piece->image},
                .aspectRatio = {piece->ratio},
            }) {}
        }
    }
}

void CreateArtHeader() {
    CLAY(CLAY_ID("ArtHeader"), PanelConfig((Clay_ElementDeclaration) {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
        },
    })) {
        CLAY_TEXT(CLAY_STRING("Art!"),
            CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                .fontSize = TEXT_3XL,
                .textColor = COLOR_TEXT,
                .wrapMode = CLAY_TEXT_WRAP_WORDS,
        }));
        CLAY_TEXT(CLAY_STRING("I sometimes end up doing artistic things, mostly 3D, below are a few of my pieces in a gallery."),
            CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                .fontSize = TEXT_XL,
                .textColor = COLOR_TEXT,
                .wrapMode = CLAY_TEXT_WRAP_WORDS,
        }));
    }
}

void CreateArtBody() {
    int columns = ArtColumns();

    CLAY(CLAY_ID("ArtGrid"), PanelConfig((Clay_ElementDeclaration) {
        .layout = {
            .sizing = { .width = CLAY_SIZING_GROW(0) },
            .childGap = PAD_2,
        },
    })) {
        // Clay has no grid, so it's a column of rows.
        for (int first = 0; first < PIECE_COUNT; first += columns) {
            CLAY_AUTO_ID({
                .layout = {
                    .sizing = {.width = CLAY_SIZING_GROW(0)},
                    .childGap = PAD_2,
                },
            }) {
                for (int i = first; i < first + columns; i++) {
                    if (i < PIECE_COUNT) {
                        CreateArtPiece(&pieces[i], columns);
                    } else {
                        // An empty cell, so the last row's gaps and widths match the others.
                        CLAY_AUTO_ID({.layout = {.sizing = {.width = CLAY_SIZING_PERCENT(1.0f / columns)}}}) {}
                    }
                }
            }
        }
    }
}

void CreateArtPageLayout() {
    CLAY(CLAY_ID("ArtPage"), (Clay_ElementDeclaration){
        .layout = {
            .sizing = {.width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0)},
            .childGap = PAD_2,
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
        },
    }) {
        CreateArtHeader();
        CreateArtBody();
    }
}