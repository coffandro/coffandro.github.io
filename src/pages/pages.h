#ifndef _PAGES_H
#define _PAGES_H

typedef enum {
    PAGE_HOME,
    PAGE_ART,
    PAGE_COUNT
} Page;

extern Page currentPage;

void InitCurrentPage();
void CreatePageLayout();

#endif
