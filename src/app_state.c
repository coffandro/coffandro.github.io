#include "app_state.h"
#include "util.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

AppState appState;

void InitAppState() {
    appState = (AppState){
        .counter = 0,
        .time = 0,
        .showDebug = false,
        .orbitStart = RandomFloat(),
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
void *FrameAlloc(size_t size) {
    size_t start = (frameArena.offset + 7) & ~(size_t)7;
    if (frameArena.memory == NULL || start + size > frameArena.capacity) {
        return NULL;
    }
    frameArena.offset = start + size;
    return frameArena.memory + start;
}

CustomHTMLData* FrameAllocateCustomData(CustomHTMLData data) {
    CustomHTMLData *customData = FrameAlloc(sizeof(CustomHTMLData));
    if (customData != NULL) *customData = data;
    return customData;
}
