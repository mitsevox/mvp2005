#include "snd/cmn/saemsi.h"

// Holds timer updates during stream synchronization. Clients can remove themselves while servicing a tick.
void SNDAEMSI_timerupdate(void *) {
    if (sndaems.instreamsynctask) {
        ++sndaems.timerUpdatesSkipped;
    } else {
        CListDNode *node = sndaems.timerclient.GetHead();
        while (node) {
            AemsDef::TIMERCLIENT *client = (AemsDef::TIMERCLIENT *)node;
            node = node->GetNext();
            client->pclientfn(client->pclientdata);
        }
    }
}
