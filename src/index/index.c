#include "index.h"

#include <math.h>
#include <stdio.h>

#include "../../clay.h"
#include "../ui.h"
#include "../comp/panel.h"
#include "../comp/spacer.h"
#include "../comp/richtext.h"
#include "../app_state.h"

// Static images the renderer reads it layout is done.
#define FRIDA_RATIO (408.0f / 612.0f) // Frida.png's width / height
static Clay_String fridaImage = CLAY_STRING_CONST("/Frida.png");
static Clay_String linkedinImage = CLAY_STRING_CONST("/icons/LinkedIn.svg");
static Clay_String githubImage = CLAY_STRING_CONST("/icons/Github.svg");
static Clay_String instagramImage = CLAY_STRING_CONST("/icons/Instagram.svg");
static Clay_String itchImage = CLAY_STRING_CONST("/icons/Itch.svg");

void CreateIndexSocialsList(Clay_LayoutDirection direction, bool hide_labels) {
    CLAY(CLAY_ID("IndexSocialsList"), (Clay_ElementDeclaration) {
        .layout = {
            .layoutDirection = direction,
            .sizing = {.width = CLAY_SIZING_GROW(0)},
            .childGap = PAD_2,
        }
    }) {
        typedef struct {
            Clay_String* image;
            Clay_String title;
            Clay_String link;
        } SocialPair;

        SocialPair pairs[] = {
            { &linkedinImage, CLAY_STRING("LinkedIn"), CLAY_STRING("https://www.linkedin.com/in/frida-rosenaa/") },
            { &githubImage, CLAY_STRING("Github"), CLAY_STRING("https://github.com/coffandro/") },
            { &instagramImage, CLAY_STRING("Instagram"), CLAY_STRING("https://www.instagram.com/coffandro/") },
            { &itchImage, CLAY_STRING("Itch"), CLAY_STRING("https://coffandro.itch.io/") },
        };

        for(int i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++) {
            CLAY_AUTO_ID((Clay_ElementDeclaration) {
                .layout = {
                    .sizing = {.width = CLAY_SIZING_GROW(0)},
                    .padding = CLAY_PADDING_ALL(PAD_1 + BORDER_MD),
                    .childGap = PAD_2,
                    .childAlignment = {
                        .x = hide_labels ? CLAY_ALIGN_X_CENTER : CLAY_ALIGN_X_LEFT,
                        .y = CLAY_ALIGN_Y_CENTER,
                    },
                },
                .backgroundColor = Clay_Hovered() ? COLOR_HOVER : COLOR_BG,
                .cornerRadius = CLAY_CORNER_RADIUS(RADIUS_XL),
                .border = {
                    .color = COLOR_TEXT,
                    .width = CLAY_BORDER_OUTSIDE(BORDER_MD),
                },
                .userData = FrameAllocateCustomData((CustomHTMLData) {
                    .link = pairs[i].link,
                    .cursorPointer = true,
                }),
            }) {
                CLAY_AUTO_ID((Clay_ElementDeclaration) {
                    .layout = {
                        .sizing = {.width = CLAY_SIZING_FIXED(24), .height = CLAY_SIZING_FIXED(24)},
                    },
                    .image = {.imageData = pairs[i].image},
                }) {}

                if (!hide_labels) {
                    // Clicks on the label fall through to the link underneath.
                    CLAY_TEXT(pairs[i].title, CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                        .fontSize = TEXT_MD,
                        .textColor = COLOR_TEXT,
                        .userData = FrameAllocateCustomData((CustomHTMLData) { .disablePointerEvents = true }),
                    }));
                }
            }
        }
    }
}

void CreateIndexInfoFrame() {
    CLAY(CLAY_ID("IndexInfoFrame"), PanelConfig((Clay_ElementDeclaration) {
        .layout = {
            .sizing = {.width = CLAY_SIZING_GROW(0)}
        }
    })) {
        CLAY_TEXT(CLAY_STRING("Frida Rosenaa"), CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                .fontSize = TEXT_5XL,
                .textColor = COLOR_TEXT,
                .wrapMode = CLAY_TEXT_WRAP_WORDS,
        }));
        CLAY_TEXT(CLAY_STRING("I make games, websites, electronics and scripts to tie it all together."),
            CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                .fontSize = TEXT_XL,
                .textColor = COLOR_TEXT,
                .wrapMode = CLAY_TEXT_WRAP_WORDS,
        }));
        CLAY_TEXT(CLAY_STRING("I've been programming since 2019, making electronics since 2021, making games and websites since 2022."),
            CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                .fontSize = TEXT_XL,
                .textColor = COLOR_TEXT,
                .wrapMode = CLAY_TEXT_WRAP_WORDS,
        }));
        
        Spacer(TEXT_XL);

        CLAY_TEXT(CLAY_STRING("You may know me from:"),
            CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                .fontId = FONT_BOLD,
                .fontSize = TEXT_XL,
                .textColor = COLOR_TEXT,
                .wrapMode = CLAY_TEXT_WRAP_WORDS,
        }));

        TextSpan knownFrom[] = {
            { CLAY_STRING("Fallout: London"), CLAY_STRING("https://fallout4london.com/") },
            { CLAY_STRING(", ") },
            { CLAY_STRING("SimplyPrint"), CLAY_STRING("https://simplyprint.io/") },
            { CLAY_STRING(", ") },
            { CLAY_STRING("BreadBird Games"), CLAY_STRING("https://breadbirdgames.github.io/") },
            { CLAY_STRING(", ") },
            { CLAY_STRING("PROSA"), CLAY_STRING("https://www.prosa.dk/") },
            { CLAY_STRING(", or from a variety of random games and technical spaces!") },
        };
        RichText(knownFrom, sizeof(knownFrom) / sizeof(knownFrom[0]), (Clay_TextElementConfig){
            .fontSize = TEXT_XL,
            .textColor = COLOR_TEXT,
        });

        if (GetSizeBP() < SM) {
            Spacer(TEXT_XL);
            CLAY_TEXT(CLAY_STRING("Socials"),
                CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                    .fontId = FONT_BOLD,
                    .fontSize = TEXT_2XL,
                    .textColor = COLOR_TEXT,
                    .wrapMode = CLAY_TEXT_WRAP_WORDS,
            }));
            CreateIndexSocialsList(CLAY_LEFT_TO_RIGHT, true);
        }
    }
}

typedef struct {
    Clay_String title;
    Clay_String link;
} PageCirle;

// x and y are how far the circle's center is from its parent's center.
void CreateIndexPageCircle(PageCirle circle_data, float size, float x, float y) {
    CLAY_AUTO_ID(PanelConfig((Clay_ElementDeclaration) {
        .layout = {
            .sizing = {.width = CLAY_SIZING_FIXED(size), .height = CLAY_SIZING_FIXED(size)},
            .childAlignment = {.x = CLAY_ALIGN_X_CENTER, .y = CLAY_ALIGN_Y_CENTER},
        },
        .backgroundColor = Clay_Hovered() ? COLOR_HOVER : COLOR_BG,
        .cornerRadius = CLAY_CORNER_RADIUS(RADIUS_ROUND),
        // Floating, so the circles can be placed freely and don't affect their parent's size.
        .floating = {
            .attachTo = CLAY_ATTACH_TO_PARENT,
            .attachPoints = {.element = CLAY_ATTACH_POINT_CENTER_CENTER, .parent = CLAY_ATTACH_POINT_CENTER_CENTER},
            .offset = {x, y},
            .clipTo = CLAY_CLIP_TO_ATTACHED_PARENT, // Floating elements aren't clipped unless asked.
        },
        .userData = FrameAllocateCustomData((CustomHTMLData) {
            .link = circle_data.link,
            .cursorPointer = true,
        }),
    })) {
        CLAY_TEXT(circle_data.title, CLAY_TEXT_CONFIG((Clay_TextElementConfig){
            .fontSize = GetSizeBP() < SM ? TEXT_LG : TEXT_2XL,
            .textColor = COLOR_TEXT,
            .textAlignment = CLAY_TEXT_ALIGN_CENTER,
            .userData = FrameAllocateCustomData((CustomHTMLData) { .disablePointerEvents = true }),
        }));
    }
}

#define ORBIT_SECONDS 45.0f // Time for one full turn

void CreateIndexPageCircleFrame() {
    Clay_ElementDeclaration frame = PanelConfig((Clay_ElementDeclaration) {
        .layout = {
            .sizing = {.width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0)},
        },
        .clip = { .horizontal = true, .vertical = true },
    });
    // Set after PanelConfig, as an override can't set something to 0.
    frame.layout.padding = (Clay_Padding){0};

    CLAY(CLAY_ID("IndexPageCircleFrame"), frame) {
        CLAY(CLAY_ID("IndexPageCircleContainer"), (Clay_ElementDeclaration) {
            .layout = {
                .sizing = {.width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(300)},
            },
            .clip = {.horizontal = true, .vertical = true},
        }) {
            // Last frame's size, so there's nothing to draw on the very first one.
            Clay_ElementData container = Clay_GetElementData(CLAY_ID("IndexPageCircleContainer"));
            float side = fminf(container.boundingBox.width, container.boundingBox.height);

            if (container.found) {
                PageCirle page_circles[] = {
                    { CLAY_STRING("Art"), CLAY_STRING("/art") },
                    { CLAY_STRING("Games"), CLAY_STRING("/web") },
                    { CLAY_STRING("Web Dev"), CLAY_STRING("/games") },
                };
                int circle_count = sizeof(page_circles) / sizeof(page_circles[0]);

                float turn = appState.orbitStart + fmodf(appState.time / ORBIT_SECONDS, 1.0f);
                // Same proportions as the Svelte site.
                float radius = side/circle_count;
                float size = side/(circle_count * 0.75f);

                for (int i = 0; i < circle_count; i++) {
                    float angle = (turn + (float)i / circle_count) * M_PI * 2;
                    // Whole-unit size, so it doesn't wobble.
                    CreateIndexPageCircle(page_circles[i], floorf(size), cosf(angle) * radius, sinf(angle) * radius);
                }
            }
        }
    }
}

void CreateIndexImageFrame() {
    Clay_ElementDeclaration frame = PanelConfig((Clay_ElementDeclaration) {
        .layout = {
            .sizing = {.width = CLAY_SIZING_GROW(0)},
        },
    });
    // Set after PanelConfig, as an override can't set something to 0.
    frame.layout.padding = (Clay_Padding){0};

    CLAY(CLAY_ID("IndexImageFrame"), frame) {
        CLAY(CLAY_ID("IndexImage"), (Clay_ElementDeclaration) {
            .layout = {
                .sizing = {.width = CLAY_SIZING_GROW(0)},
            },
            .cornerRadius = CLAY_CORNER_RADIUS(RADIUS_XL),
            .image = {.imageData = &fridaImage},
            .aspectRatio = {FRIDA_RATIO},
        }) {}
    }
}

void CreateIndexSocialsFrame() {
    CLAY(CLAY_ID("IndexSocialsFrame"), PanelConfig((Clay_ElementDeclaration) {
        .layout = {
            .sizing = {.width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0)}
        }
    })) {
        CLAY_TEXT(CLAY_STRING("Socials"),
            CLAY_TEXT_CONFIG((Clay_TextElementConfig){
                .fontId = FONT_BOLD,
                .fontSize = TEXT_2XL,
                .textColor = COLOR_TEXT,
                .wrapMode = CLAY_TEXT_WRAP_WORDS,
        }));
        CreateIndexSocialsList(CLAY_TOP_TO_BOTTOM, false);
    }
}

void CreateIndexPageLayout() {
    CLAY(CLAY_ID("IndexPage"), (Clay_ElementDeclaration){
        .layout = {
            .sizing = {.width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0)},
        }
    }) {
        CLAY(CLAY_ID("IndexSplitter"), (Clay_ElementDeclaration){
            .layout = {
                .sizing = {.width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0)},
                .childGap = PAD_2,
            }
        }) {
            CLAY(CLAY_ID("IndexLeftSplit"), (Clay_ElementDeclaration){
                .layout = {
                    .layoutDirection = CLAY_TOP_TO_BOTTOM,
                    .sizing = {.width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0)},
                    .childGap = PAD_2,
                }
            }) {
                CreateIndexInfoFrame();
                CreateIndexPageCircleFrame();
            }

            // Hide on mobile devices
            if (GetSizeBP() >= SM) {
                // Matches the Svelte site: 29% of the space inside the margins, up to the picture's size.
                float rightWidth = (GetScreenWidth() - 36) * 0.29f;
                if (rightWidth > 414) rightWidth = 414;

                CLAY(CLAY_ID("IndexRightSplit"), (Clay_ElementDeclaration){
                    .layout = {
                        .layoutDirection = CLAY_TOP_TO_BOTTOM,
                        .sizing = {.width = CLAY_SIZING_FIXED(rightWidth), .height = CLAY_SIZING_GROW(0)},
                        .childGap = PAD_2,
                    }
                }) {
                    CreateIndexImageFrame();
                    CreateIndexSocialsFrame();
                }
            }
        }
    }
}