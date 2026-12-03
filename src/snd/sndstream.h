#ifndef SND_SNDSTREAM_H
#define SND_SNDSTREAM_H

#include "snd/cmn/sndcmn.h"

// Stream slots and the output channel count are shared with the rest of SND.
extern SNDSTREAMSTATE lbl_8069CADC;
extern int lbl_80625448;

// Registered teardown hook for the live stream slots.
extern int (*lbl_8069CA44)();

namespace Snd {
void StreamRemoveFaders(SNDSTREAMCHANNEL *stream);
void StreamFader(void *pClientData);
}

int SNDSTRMI_numcreated();
void SNDSTRMI_service();
void SNDSTRMI_startstream(SNDSTREAMCHANNEL* stream);
bool SNDSTRMI_isheld(SNDSTREAMCHANNEL* stream);

void SNDLINKI_remove(SNDLINKLIST *list, SNDLINKNODE *node);
void SNDLINKI_push(SNDLINKLIST *list, SNDLINKNODE *node);
void SNDLINKI_pushtail(SNDLINKLIST *list, SNDLINKNODE *node);
SNDLINKNODE *SNDLINKI_pop(SNDLINKLIST *list);

#endif
