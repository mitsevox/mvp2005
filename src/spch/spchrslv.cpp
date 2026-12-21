// Entry point for loading a database of speech events.
#include "spch.h"

// Loads a speech database for a channel and lets the game's Csis events reach it.
int SPCH_AddEventDB(char* data, unsigned int channel) {
    int added = 0;
    if (channel < SPCH_CHANNELS) {
        added = iSPCH_BindData(data, channel);
        iSPCH_InitCsis(data);
    }
    return added;
}
