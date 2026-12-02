#ifndef SND_SNDSTREAM_H
#define SND_SNDSTREAM_H

#include "snd/cmn/sndcmn.h"

// Stream slots and the output channel count are shared with the rest of SND.
extern SNDSTREAMSTATE lbl_8069CADC;
extern int lbl_80625448;

void SNDLINKI_remove(SNDLINKLIST *list, SNDLINKNODE *node);
void SNDLINKI_push(SNDLINKLIST *list, SNDLINKNODE *node);

#endif
