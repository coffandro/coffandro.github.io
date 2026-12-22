#include "app_state.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

AppState appState;

void InitAppState() {
    appState = (AppState){
        .counter = 0,
        .showDebug = false,
    };
}

Arena frameArena;

void FrameArenaInit(size_t capacity) {
    frameArena = (Arena){ .memory = malloc(capacity), .capacity = capacity, .offset = 0 };
}

void FrameArenaReset(void) {
    frameArena.offset = 0;
}

// Returns NULL if this frame's arena is full, rather than writing past the end of it.
CustomHTMLData* FrameAllocateCustomData(CustomHTMLData data) {
    size_t start = (frameArena.offset + _Alignof(CustomHTMLData) - 1) & ~(_Alignof(CustomHTMLData) - 1);
    if (frameArena.memory == NULL || start + sizeof(CustomHTMLData) > frameArena.capacity) {
        return NULL;
    }
    CustomHTMLData *customData = (CustomHTMLData *)(frameArena.memory + start);
    *customData = data;
    frameArena.offset = start + sizeof(CustomHTMLData);
    return customData;
}