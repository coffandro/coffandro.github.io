#include "richtext.h"

#include <string.h>
#include "../app_state.h"

void RichText(const TextSpan *spans, int count, Clay_TextElementConfig config) {
    int32_t length = 0;
    int32_t linkCount = 0;
    for (int i = 0; i < count; i++) {
        length += spans[i].text.length;
        if (spans[i].link.length > 0) linkCount++;
    }

    // Clay gets the whole paragraph as one string. clay.js adds the links back into each wrapped line.
    char *chars = FrameAlloc(length);
    TextLink *links = FrameAlloc(linkCount * sizeof(TextLink));
    CustomHTMLData *customData = FrameAllocateCustomData((CustomHTMLData) {
        .textLinks = links,
        .textLinkCount = linkCount,
    });
    if (chars == NULL || links == NULL || customData == NULL) return;

    int32_t offset = 0;
    int32_t link = 0;
    for (int i = 0; i < count; i++) {
        memcpy(chars + offset, spans[i].text.chars, spans[i].text.length);
        if (spans[i].link.length > 0) {
            links[link++] = (TextLink) { .start = offset, .length = spans[i].text.length, .link = spans[i].link };
        }
        offset += spans[i].text.length;
    }

    config.userData = customData;
    CLAY_TEXT(((Clay_String) { .length = length, .chars = chars }), config);
}
