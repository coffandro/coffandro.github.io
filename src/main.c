#include <stdlib.h>
#include "sds.h"

#define CLAY_IMPLEMENTATION
#include "clay.h"

const Clay_Color COLOR_BG = (Clay_Color) {41, 43, 48, 255};
const Clay_Color COLOR_TEXT = (Clay_Color) {255, 196, 209, 255};
const Clay_Color COLOR_HOVER = (Clay_Color) {171, 108, 132, 255};
const Clay_Color COLOR_FOCUS = (Clay_Color) {97, 56, 84, 255};

const Clay_CornerRadius ROUNDED_LG = (Clay_CornerRadius) {.topLeft = 10, .topRight = 10, .bottomLeft = 10, .bottomRight = 10};

static Clay_RenderCommandArray renderCommands;

typedef struct {
    int counter;
} AppState;
static AppState appState;

CLAY_WASM_EXPORT("Init") void Init(float width, float height) {
    uint32_t size = Clay_MinMemorySize();
    Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(size, malloc(size));
    Clay_Initialize(arena, (Clay_Dimensions){ width, height }, (Clay_ErrorHandler){ 0 });

    appState = (AppState){
        .counter = 0,
    };
}

static Clay_RenderCommandArray CreateLayout(void) {
    // Update
    appState.counter++;
    
    Clay_BeginLayout();

    CLAY(CLAY_ID("Root"), {
        .layout = {
            .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) },
            .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
        },
        .backgroundColor = COLOR_BG,
    }) {
        CLAY(CLAY_ID("Box"), {
            .layout = { .sizing = { CLAY_SIZING_FIXED(100), CLAY_SIZING_FIXED(100) } },
            .backgroundColor = COLOR_TEXT,
            .cornerRadius = ROUNDED_LG
        }) {
            CLAY_TEXT(
                Clay__IntToString(appState.counter),
                { .fontSize = 24, .textColor = COLOR_HOVER });
        }
    }

    return Clay_EndLayout(0);
}

// Called by index.html every animation frame. Returns a pointer to the render commands.
CLAY_WASM_EXPORT("UpdateDrawFrame")
Clay_RenderCommandArray *UpdateDrawFrame(
    float width,
    float height,
    float mouseX,
    float mouseY,
    bool mouseDown,
    float wheelX,
    float wheelY,
    float deltaTime
) {
    Clay_SetLayoutDimensions((Clay_Dimensions){ width, height });
    Clay_SetPointerState((Clay_Vector2){ mouseX, mouseY }, mouseDown);
    Clay_UpdateScrollContainers(false, (Clay_Vector2){ wheelX, wheelY }, deltaTime);

    renderCommands = CreateLayout();
    return &renderCommands;
}
