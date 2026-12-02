#ifndef SNDTAG_H
#define SNDTAG_H

// The SN maps name SNDTAGINFO. The target parser and its callers establish these offsets.
struct SNDTAGINFO {
    unsigned char *cursor;
    int tag;
    int value;
    unsigned char *payload;
    unsigned int size;
};

int SNDI_getb(void *data, int size);
int SNDI_gettag(SNDTAGINFO *info);

#endif
