// Both SN maps place this parser in sgettag.o. The following unit remains provisional.
#include "snd/cmn/sndtag.h"

// Skips padding and advances over a sound tag. The end marker stays at the cursor.
int SNDI_gettag(SNDTAGINFO *info) {
    while (*info->cursor == SNDTAG_PAD) {
        ++info->cursor;
    }
    info->tag = *info->cursor;
    if (info->tag == SNDTAG_END) {
        return 0;
    }
    ++info->cursor;
    if (info->tag == SNDTAG_MARK) {
        return 1;
    }
    if (info->tag == SNDTAG_NEXTSOUND) {
        return 1;
    }
    info->size = *info->cursor;
    if (info->size == 0xFF) {
        info->size = SNDI_getb(info->cursor + 1, 4);
        info->cursor += 4;
    }
    ++info->cursor;
    info->payload = info->cursor;
    if (info->size <= 4) {
        info->value = SNDI_getb(info->cursor, info->size);
    }
    info->cursor += info->size;
    return 1;
}
