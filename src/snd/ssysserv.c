// Both SN maps place these client operations in ssysserv.o. The preceding split remains provisional.
#include "snd/cmn/sndcmn.h"

// Appends a client to the queue serviced by the sound system.
void iSNDserveraddclient(void (*pfunc)(void)) {
    sndgs.serverclient[sndgs.numserverclients] = pfunc;
    ++sndgs.numserverclients;
}

// Removes the first instance of a client, preserving the other clients' service order.
void iSNDserverremoveclient(void (*pfunc)(void)) {
    for (int client = 0; client < sndgs.numserverclients; ++client) {
        if (sndgs.serverclient[client] == pfunc) {
            --sndgs.numserverclients;
            for (; client < sndgs.numserverclients; ++client) {
                sndgs.serverclient[client] = sndgs.serverclient[client + 1];
            }
            return;
        }
    }
}

// Services registered clients while the sound system is installed.
void SNDSYS_service() {
    if (sndgs.installed) {
        for (int client = 0; client < sndgs.numserverclients; ++client) {
            sndgs.serverclient[client]();
        }
    }
}
