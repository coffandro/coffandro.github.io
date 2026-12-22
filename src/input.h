#ifndef _INPUT_H
#define _INPUT_H

#include <stdbool.h>

// A key is its lowercase character ('d', '1', ' '), or one of these for keys without one.
// Keep in sync with NAMED_KEYS in index.html.
typedef enum {
    KEY_ENTER = 256,
    KEY_ESCAPE,
    KEY_BACKSPACE,
    KEY_TAB,
    KEY_DELETE,
    KEY_ARROW_UP,
    KEY_ARROW_DOWN,
    KEY_ARROW_LEFT,
    KEY_ARROW_RIGHT,
    KEY_SHIFT,
    KEY_CONTROL,
    KEY_ALT,
    KEY_META,
    KEY_COUNT
} Key;

// True while the key is held.
bool IsKeyDown(int key);
// True for one frame after the key went down (key repeat doesn't count).
bool IsKeyPressed(int key);
// True for one frame after the key went up.
bool IsKeyReleased(int key);

// Clears this frame's pressed/released state. Called at the end of every frame.
void InputEndFrame(void);

#endif
