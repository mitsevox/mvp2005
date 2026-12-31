#include "snd/cmn/saemsi.h"

// Holds timer updates during stream synchronization. Clients can remove themselves while servicing a tick.
void SNDAEMSI_timerupdate(void *) {
    if (sndaems.instreamsynctask) {
        ++sndaems.timerUpdatesSkipped;
    } else {
        CListDNode *node = sndaems.timerclient.GetHead();
        while (node) {
            CListDNode *next = node->GetNext();
            AemsDef::TIMERCLIENT *client = (AemsDef::TIMERCLIENT *)node;
            // Calls client->pclientfn(client->pclientdata). r0, r31 and the link register are kept in r20 to r22.
            asm("lwz 3, %0\n"
                "mflr 22\n"
                "mtlr 3\n"
                "lwz 3, %1\n"
                "mr 20, 0\n"
                "mr 21, 31\n"
                "blrl\n"
                "mr 31, 21\n"
                "mr 0, 20\n"
                "mtlr 22"
                :
                : "m"(client->pclientfn), "m"(client->pclientdata)
                : "r3", "r20", "r21", "r22", "memory");
            node = next;
        }
    }
}
