#include "pages.h"

#include <stdio.h>
#include <string.h>
#include "../../clay.h"

#include "../index/index.h"
#include "../art/art.h"

// The name each page passes to start() in its index.html.
static const char *const PAGE_NAMES[PAGE_COUNT] = {
    [PAGE_HOME] = "home",
    [PAGE_ART] = "art",
};

Page currentPage = PAGE_HOME;

// clay.js writes the page's name here (nul-terminated) before calling Init().
static char pageNameBuffer[64];

CLAY_WASM_EXPORT("PageNameBuffer") char *PageNameBuffer(void) {
    return pageNameBuffer;
}

CLAY_WASM_EXPORT("PageNameBufferSize") int PageNameBufferSize(void) {
    return sizeof(pageNameBuffer);
}

void InitCurrentPage() {
    for (int page = 0; page < PAGE_COUNT; page++) {
        if (PAGE_NAMES[page] && strcmp(PAGE_NAMES[page], pageNameBuffer) == 0) {
            currentPage = (Page)page;
            return;
        }
    }
    fprintf(stderr, "Unknown page \"%s\", add it to PAGE_NAMES in src/pages/pages.c. Using \"%s\".\n",
        pageNameBuffer, PAGE_NAMES[PAGE_HOME]);
    currentPage = PAGE_HOME;
}

void CreatePageLayout() {
    switch (currentPage) {
        case PAGE_HOME:
            CreateIndexPageLayout();
            break;
        case PAGE_ART:
            CreateArtPageLayout();
            break;
        case PAGE_COUNT:
            break;
    }
}