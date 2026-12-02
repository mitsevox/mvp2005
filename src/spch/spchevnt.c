/* FIFA and UEFA place the speech event handlers in spchevnt.o. */
#include "spch.h"

extern VoxEvent *fn_80391C20(VoxData *data, int event);
extern void fn_80392BC0(void *memory);
int iSPCH_ChooseEvent(unsigned int channel);
int SPCH_Choose(unsigned int channel);

/* Select the loaded database with both keys specified by the event. */
int iSPCH_FindEventDatInfo(EventSpec *event, EventDatInfo **info) {
    EventDatInfo *table = lbl_8069B7CC;
    int found = 0;
    int i = 0;
    do {
        VoxData *data = table[i].data;
        if (data && data->dataId == event->dataId && data->bankKey == event->bankKey) {
            found = 1;
            *info = &table[i];
            break;
        }
    } while (++i < 8);
    return found;
}

/* Resolve an event number in the selected voice database. */
VoxEvent *iSPCH_FindEvent(EventSpec *event) {
    VoxEvent *entry = 0;
    EventDatInfo *info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        entry = fn_80391C20(info->data, event->event);
    }
    return entry;
}

/* Look up the playback channel assigned to the event's database. */
int iSPCH_FindEventChannel(EventSpec *event, unsigned int *channel) {
    int found = 0;
    EventDatInfo *info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        *channel = info->channel;
        found = 1;
    }
    return found;
}

/* Write the identifier recorded in the selected database header. */
int iSPCH_GetDatID(EventSpec *event, unsigned int *dataId) {
    int found = 0;
    EventDatInfo *info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        *dataId = info->data->dataId;
        found = 1;
    }
    return found;
}

/* Global matching parameters follow the word-aligned event-offset table. */
int iSPCH_GetGlobalMatchParmsArray(EventSpec *event, unsigned char **parameters) {
    int found = 0;
    EventDatInfo *info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        VoxData *data = info->data;
        *parameters = (unsigned char *)data->eventOffsets + ((2 * data->eventCount + 3) & ~3);
        found = 1;
    }
    return found;
}

/* Empty every database slot before speech events can be bound. */
void iSPCH_InitEventDat(void) {
    int i;
    for (i = 0; i < 8; i++) {
        lbl_8069B7CC[i].channel = 0;
        lbl_8069B7CC[i].data = 0;
    }
}

/* Missing or unbound databases have no event filter. */
int iSPCH_GetFilterLength(EventSpec *event) {
    int length = 0;
    EventDatInfo *info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        length = info->data->filterLength;
    }
    return length;
}

/* The previous event can be replayed while its slot is still in the queue. */
int iSPCH_HasLastEvent(unsigned int channel) {
    return (unsigned int)lbl_8069B80C.lastSlots[channel] < 16;
}

/* Start the follow-up search without any eligible event IDs. */
void iSPCH_InitFollowData(SPCHType_FollowData *group) {
    group->count = 0;
    group->events = 0;
}

/* Restrict a follow-up to the events listed by the current group. */
int iSPCH_EventInFollowGroup(unsigned short event, SPCHType_FollowData *group) {
    int found = 0;
    int i;
    for (i = 0; i < group->count; i++) {
        if (group->events[i] == event) {
            found = 1;
            break;
        }
    }
    return found;
}

/* Report how many events are waiting on this channel. */
int iSPCH_GetQueuedEventCount(unsigned int channel) {
    return lbl_8069B80C.counts[channel];
}

/* Release a queued event and drop any replay reference to its slot. */
void iSPCH_ClearEvent(int slot) {
    if ((unsigned int)slot < 16) {
        SPCHQueuedEvent *event = &lbl_8069B80C.events[slot];
        unsigned int channel;
        if (event->parameters) {
            fn_80392BC0(event->parameters);
            event->parameters = 0;
        }
        event->active = 0;
        channel = event->channel;
        if (lbl_8069B80C.lastSlots[channel] == slot) {
            lbl_8069B80C.lastSlots[channel] = -1;
        }
        if (--lbl_8069B80C.counts[channel] < 0) {
            lbl_8069B80C.counts[channel] = 0;
        }
    }
}

/* Drop older competing events on the same channel unless they may be retained. */
void iSPCH_ClearOldEvents(int slot) {
    SPCHQueuedEvent *event = &lbl_8069B80C.events[slot];
    unsigned int channel = event->channel;
    unsigned int sequence = event->sequence;
    unsigned int tick = event->tick;
    int i;
    for (i = 0; i < 16; i++) {
        SPCHQueuedEvent *other = &lbl_8069B80C.events[i];
        if (i != slot && other->active && other->channel == channel &&
            (other->tick < tick || (other->tick == tick && other->sequence < sequence)) &&
            !(other->data->flags & 4)) {
            iSPCH_ClearEvent(i);
        }
    }
}

/* The optional event filter can veto the selected speech event. */
int iSPCH_AllowEvent(EventSpec *event) {
    int allowed = 1;
    if (lbl_8069B7C4) {
        allowed = lbl_8069B7C4(event);
    }
    return allowed;
}

/* Replay the last queued event on this channel if it still has a valid slot. */
void SPCH_PlayLastEvent(unsigned int channel) {
    if (!lbl_80624414) {
        lbl_80624414 = 1;
        if (channel < 8 && iSPCH_HasLastEvent(channel)) {
            int slot = lbl_8069B80C.lastSlots[channel];
            int chosen;
            iSPCH_ClearSentenceChoiceChannel(channel);
            chosen = iSPCH_ChooseSingleSentence(slot);
            iSPCH_ClearEvent(slot);
            if (chosen) {
                iSPCH_PlayChosen(channel);
            }
        }
    }
    lbl_80624414 = 0;
}

/* Play the saved sentence, or choose a queued event when the channel has no choice. */
int SPCH_Play(unsigned int channel) {
    int played = 0;
    if (!lbl_80624414) {
        lbl_80624414 = 1;
        if (iSPCH_HasChosenSentence(channel) || SPCH_Choose(channel)) {
            played = iSPCH_PlayChosen(channel);
        }
    }
    lbl_80624414 = 0;
    return played;
}

/* Save a playable sentence from a queued event on the requested channel. */
int SPCH_Choose(unsigned int channel) {
    int chosen = 0;
    if (channel < 8 && lbl_8069B80C.counts[channel] != 0) {
        int slot;
        do {
            EventSpec event;
            slot = iSPCH_ChooseEvent(channel);
            if (slot < 0)
                return chosen;
            event = *lbl_8069B80C.events[slot].parameters;
            if (iSPCH_AllowEvent(&event) == 1) {
                iSPCH_ClearSentenceChoiceChannel(channel);
                chosen = iSPCH_ChooseSingleSentence(slot);
                if (chosen)
                    break;
                iSPCH_ClearEvent(slot);
            } else {
                iSPCH_ClearEvent(slot);
            }
        } while (!chosen);
        iSPCH_ClearOldEvents(slot);
        iSPCH_ClearEvent(slot);
    }
    return chosen;
}
