#ifndef _APP_STATE_H
#define _APP_STATE_H

#include "../clay.h"
#include <stdbool.h>

typedef struct
{
    int counter;
    float time; // Seconds since the page loaded, for animations.
    bool showDebug;
    float orbitStart; // Where the index page's circles start, as a fraction of a turn.
} AppState;
extern AppState appState;

void InitAppState();

typedef struct
{
    char *memory;
    size_t capacity;
    size_t offset;
} Arena;

// Scratch memory for data that only needs to live for a frame
extern Arena frameArena;

void FrameArenaInit(size_t capacity);
void FrameArenaReset(void);

// A linked part of a text element, in bytes from the start of its string.
typedef struct
{
    int32_t start;
    int32_t length;
    Clay_String link;
} TextLink;

typedef struct d
{
    Clay_String link;
    bool cursorPointer;
    bool disablePointerEvents;
    bool disableUnderline;
    const TextLink *textLinks;
    int32_t textLinkCount;
} CustomHTMLData;

// Scratch memory until the next frame. Returns NULL if this frame's arena is full.
void *FrameAlloc(size_t size);

CustomHTMLData *FrameAllocateCustomData(CustomHTMLData data);

#endif