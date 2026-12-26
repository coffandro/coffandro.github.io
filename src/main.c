#include <stdlib.h>
#include <stdio.h>
#include "sds.h"
#include "ui.h"
#include "comp/navbar.h"
#include "app_state.h"
#include "input.h"
#include "pages/pages.h"

#define CLAY_IMPLEMENTATION
#include "../clay.h"

static Clay_RenderCommandArray renderCommands;

CLAY_WASM_EXPORT("Init") void Init(float width, float height) {
    uint32_t size = Clay_MinMemorySize();
    Clay_Arena arena = Clay_CreateArenaWithCapacityAndMemory(size, malloc(size));
    Clay_Initialize(arena, (Clay_Dimensions){ width, height }, (Clay_ErrorHandler){ 0 });

    InitCurrentPage();
    FrameArenaInit(64 * 1024);
    InitAppState();
}

// The layout is given far more height than the window, so tall pages grow instead of being
// squashed to fit, and the browser scrolls them.
#define MAX_PAGE_HEIGHT 100000

static Clay_RenderCommandArray CreateLayout(float windowHeight) {    
    Clay_BeginLayout();

    CLAY(CLAY_ID("Root"), {
        .layout = {
            .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_FIT(windowHeight) },
            .padding = { PAD_3, PAD_3, 0, PAD_3 },
            .layoutDirection = CLAY_TOP_TO_BOTTOM,
            .childGap = 16,
            .childAlignment = { CLAY_ALIGN_X_CENTER, CLAY_ALIGN_Y_CENTER },
        },
        .backgroundColor = COLOR_BG,
    }) {
        Navbar();

        CLAY(CLAY_ID("RootContainer"), {
            .layout = {
                .sizing = { CLAY_SIZING_GROW(0), CLAY_SIZING_GROW(0) }
            },
        }) {
            CreatePageLayout();
            printf("d%\n", (int)currentPage);
        }
    }

    return Clay_EndLayout(0);
}

// Called by clay.js every animation frame. Returns a pointer to the render commands.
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
    // Clay's debug panel is as tall as the layout, so it gets the window's height.
    Clay_SetLayoutDimensions((Clay_Dimensions){ width, appState.showDebug ? height : MAX_PAGE_HEIGHT });
    Clay_SetPointerState((Clay_Vector2){ mouseX, mouseY }, mouseDown);
    Clay_UpdateScrollContainers(false, (Clay_Vector2){ wheelX, wheelY }, deltaTime);
    
    // Update
    appState.counter++;
    appState.time += deltaTime;
    if (IsKeyPressed('d')) {
        appState.showDebug = !appState.showDebug;
        Clay_SetDebugModeEnabled(appState.showDebug);
    }

    FrameArenaReset();
    renderCommands = CreateLayout(height);
    InputEndFrame();
    return &renderCommands;
}
