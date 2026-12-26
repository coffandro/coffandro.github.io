#ifndef _RICHTEXT_COMP_H
#define _RICHTEXT_COMP_H

#include "../../clay.h"

typedef struct {
    Clay_String text;
    Clay_String link; // Leave out for plain text. Must be a CLAY_STRING or otherwise outlive the frame.
} TextSpan;

// One paragraph that wraps as a whole, with some spans being links.
void RichText(const TextSpan *spans, int count, Clay_TextElementConfig config);

#endif
