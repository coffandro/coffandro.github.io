#ifndef _APP_STATE_H
#define _APP_STATE_H

#include "../clay/clay.h"
#include <stdbool.h>

typedef struct
{
    int counter;
    bool showDebug;
} AppState;
extern AppState appState;

void InitAppState();

typedef struct {
    char *memory;
    size_t capacity;
    size_t offset;
} Arena;

// Scratch memory for data that only needs to live for a frame
extern Arena frameArena;

void FrameArenaInit(size_t capacity);
void FrameArenaReset(void);

typedef struct d {
    Clay_String link;
    bool cursorPointer;
    bool disablePointerEvents;
    bool disableUnderline;
} CustomHTMLData;

CustomHTMLData* FrameAllocateCustomData(CustomHTMLData data);

#endif