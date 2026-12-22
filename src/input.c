#include "input.h"

#include <string.h>
#include "../clay.h" // for CLAY_WASM_EXPORT

static bool keysDown[KEY_COUNT];
static bool keysPressed[KEY_COUNT];
static bool keysReleased[KEY_COUNT];

static bool IsValidKey(int key) {
    return key >= 0 && key < KEY_COUNT;
}

// Called by index.html on keydown/keyup, between frames.
CLAY_WASM_EXPORT("KeyDown") void KeyDown(int key) {
    if (!IsValidKey(key)) return;
    if (!keysDown[key]) keysPressed[key] = true;
    keysDown[key] = true;
}

CLAY_WASM_EXPORT("KeyUp") void KeyUp(int key) {
    if (!IsValidKey(key) || !keysDown[key]) return;
    keysDown[key] = false;
    keysReleased[key] = true;
}

// Called when the page loses focus, since the browser won't send keyup for keys held at that moment.
CLAY_WASM_EXPORT("ReleaseAllKeys") void ReleaseAllKeys(void) {
    for (int key = 0; key < KEY_COUNT; key++) {
        KeyUp(key);
    }
}

bool IsKeyDown(int key) {
    return IsValidKey(key) && keysDown[key];
}

bool IsKeyPressed(int key) {
    return IsValidKey(key) && keysPressed[key];
}

bool IsKeyReleased(int key) {
    return IsValidKey(key) && keysReleased[key];
}

void InputEndFrame(void) {
    memset(keysPressed, 0, sizeof(keysPressed));
    memset(keysReleased, 0, sizeof(keysReleased));
}
