#ifndef SND_SNDSTREAM_H
#define SND_SNDSTREAM_H

#include "realcore/realfile/stream_chunk.h"
#include "snd/cmn/sndcmn.h"

// Stream slots and the output channel count are shared with the rest of SND.
extern SNDSTREAMSTATE lbl_8069CADC;
extern int lbl_80625448;
extern const signed char lbl_80625418[6][6]; // Which source channel each voice plays, by the number of channels.

// What a sound stream does. When the next request has another format, the stream first plays out what it has.
enum {
    SNDSTREAM_STOPPED = 0,
    SNDSTREAM_PLAYING = 1,
    SNDSTREAM_CHANGING = 2
};

namespace Snd {
// The azimuth of a source channel that nobody turned: it plays at the usual angle of its channel.
const float AZIMUTH_DEFAULT = -1000000.0f;

void StreamRemoveFaders(SNDSTREAMCHANNEL *stream);
void StreamFader(void *pClientData);
}

// The chunk with the sound of a stream: how many frames, then for each channel how far behind the table its samples are.
struct SNDSTREAMDATACHUNK {
    STREAMCHUNKHDR header;
    int frames;
    int sampleOffsets[1];
};

void SNDSTRMI_releasecallback(void *packet, void *client);
void SNDSTRMI_framescallback(int instance, int frames, void *client);
int SNDSTRMI_calcdatarate(SNDSAMPLEFORMAT *format);
int SNDSTRMI_destroyall();
int SNDSTRMI_numcreated();
void SNDSTRMI_service();
void SNDSTRMI_startstream(SNDSTREAMCHANNEL* stream);
bool SNDSTRMI_isheld(SNDSTREAMCHANNEL* stream);

extern "C" int SNDSTRM_setgreedylevel(int sndstreamhandle, int level);
extern "C" int SNDCTRL_filteradd(int handle, SNDFILTERDEF *filter);

void SNDLINKI_init(SNDLINKLIST *list);
void SNDLINKI_remove(SNDLINKLIST *list, SNDLINKNODE *node);
void SNDLINKI_push(SNDLINKLIST *list, SNDLINKNODE *node);
void SNDLINKI_pushtail(SNDLINKLIST *list, SNDLINKNODE *node);
SNDLINKNODE *SNDLINKI_pop(SNDLINKLIST *list);

#endif
