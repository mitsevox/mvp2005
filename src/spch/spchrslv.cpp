// Loads a database of speech events and binds it to the channel that speaks it.
#include "spch.h"

// Marks every stored match value of a channel's databases as not set.
void SPCH_ClearMatchParmSettings(unsigned long channel) {
    for (int i = 0; i < SPCH_CHANNELS; i++) {
        if (gSpchEventDats[i].data != 0 && gSpchEventDats[i].channel == channel) {
            unsigned char* values = iSPCH_GetGlobalMatchParms(gSpchEventDats[i].data);
            for (int j = 0; j < gSpchEventDats[i].data->globalParmCount; j++) {
                values[j] = 0xFF;
            }
        }
    }
}

// Gives a speech database a free slot and its channel. Returns 0 when the data was built for another
// version of the library, or when a database with the same keys is loaded already.
int iSPCH_BindData(char* data, unsigned int channel) {
    int bound = 0;
    VoxData* newData = (VoxData*)data;
    if ((newData->version & 0xFFFF0000) == SPCH_DATA_VERSION) {
        unsigned int bankKey;
        unsigned int dataId;
        int i;
        iSPCH_GetDataKeys(newData, &bankKey, &dataId);
        for (i = 0; i < SPCH_CHANNELS; i++) {
            if (gSpchEventDats[i].data != 0 && gSpchEventDats[i].data->dataId == dataId &&
                gSpchEventDats[i].data->bankKey == bankKey) {
                goto done;
            }
        }
        for (i = 0; i < SPCH_CHANNELS; i++) {
            if (gSpchEventDats[i].data == 0) {
                gSpchEventDats[i].data = newData;
                gSpchEventDats[i].channel = channel;
                bound = 1;
                break;
            }
        }
        SPCH_ClearMatchParmSettings(channel);
    }
done:
    return bound;
}

// Loads a speech database for a channel and lets the game's Csis events reach it.
int SPCH_AddEventDB(char* data, unsigned int channel) {
    int added = 0;
    if (channel < SPCH_CHANNELS) {
        added = iSPCH_BindData(data, channel);
        iSPCH_InitCsis(data);
    }
    return added;
}
