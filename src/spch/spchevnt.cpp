// The databases of speech events the game has loaded, and the queue of events waiting to be spoken.
#include "spch.h"

#include <stddef.h>
#include <string.h>
#include <stdarg.h>

// Tells whether a filtered channel drops the event for being too unimportant.
inline int iSPCH_FilterDropsEvent(EventSpec event, VoxEvent* data) {
    int drops = 0;
    EventDatInfo* info;
    if (iSPCH_FindEventDatInfo(&event, &info)) {
        drops = data->priority < info->data->filterPriority;
    }
    return drops;
}

// Reads the list of events that may follow this one from the end of its tables.
inline int iSPCH_GetFollowData(VoxEvent* event, SPCHType_FollowData* followData) {
    int found = 0;
    if (event->flags & VOXEVENT_FOLLOW_GROUP) {
        unsigned char* table;
        found = 1;
        table = iSPCH_GetFollowGroup(event);
        followData->count = table[0];
        followData->events = (unsigned short*)(table + 2);
    }
    return found;
}

int gSpchAddingEvent = 0;

int gSpchPlaying = 0;

// Packs an event's number and its database's keys into the word that events are queued with.
unsigned int iSPCH_PackEventSpec(unsigned char bankKey, unsigned char dataId, unsigned short event) {
    EventSpec spec;
    unsigned int packed;
    spec.dataId = dataId;
    spec.event = event;
    spec.bankKey = bankKey;
    memcpy(&packed, &spec, sizeof packed);
    return packed;
}

// Finds an event's record in a loaded database.
VoxEvent* iSPCH_SearchEventDat(VoxData* data, int event) {
    int eventCount = data->eventCount;
    for (int i = 0; i < eventCount; i++) {
        VoxEvent* entry = (VoxEvent*)((char*)data + iSPCH_GetTableOffset(data->eventOffsets, i));
        if (entry->eventId == event) {
            return entry;
        }
    }
    return 0;
}

// Finds the loaded database that both keys of the event select.
int iSPCH_FindEventDatInfo(EventSpec* event, EventDatInfo** info) {
    int found = 0;
    for (int i = 0; i < SPCH_CHANNELS; i++) {
        if (gSpchEventDats[i].data != 0 && gSpchEventDats[i].data->dataId == event->dataId &&
            gSpchEventDats[i].data->bankKey == event->bankKey) {
            found = 1;
            *info = &gSpchEventDats[i];
            break;
        }
    }
    return found;
}

// Finds an event's record in the database its keys select.
VoxEvent* iSPCH_FindEvent(EventSpec* event) {
    VoxEvent* entry = 0;
    EventDatInfo* info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        entry = iSPCH_SearchEventDat(info->data, event->event);
    }
    return entry;
}

// Finds the channel that speaks the event's database.
int iSPCH_FindEventChannel(EventSpec* event, unsigned int* channel) {
    int found = 0;
    EventDatInfo* info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        *channel = info->channel;
        found = 1;
    }
    return found;
}

// Finds the identifier of the event's database.
int iSPCH_GetDatID(EventSpec* event, unsigned int* dataId) {
    int found = 0;
    EventDatInfo* info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        *dataId = info->data->dataId;
        found = 1;
    }
    return found;
}

// Finds the match values that the event's database keeps from one event to the next.
int iSPCH_GetGlobalMatchParmsArray(EventSpec* event, unsigned char** parameters) {
    int found = 0;
    EventDatInfo* info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        *parameters = iSPCH_GetGlobalMatchParms(info->data);
        found = 1;
    }
    return found;
}

// Empties every database slot before any speech data is bound.
void iSPCH_InitEventDat(void) {
    for (int i = 0; i < SPCH_CHANNELS; i++) {
        gSpchEventDats[i].data = 0;
        gSpchEventDats[i].channel = 0;
    }
}

// Returns how many phrases a filtered channel may speak of this database's sentences.
int iSPCH_GetFilterLength(EventSpec* event) {
    int length = 0;
    EventDatInfo* info;
    if (iSPCH_FindEventDatInfo(event, &info)) {
        length = info->data->filterLength;
    }
    return length;
}

// Empties the event queue, freeing the parameters of whatever was still waiting.
void iSPCH_InitEventQueue(void) {
    int i;
    for (i = 0; i < SPCH_CHANNELS; i++) {
        gSpchQueue.counts[i] = 0;
        gSpchQueue.lastSlots[i] = -1;
    }
    for (i = 0; i < SPCH_QUEUE_SIZE; i++) {
        gSpchQueue.events[i].active = 0;
        gSpchQueue.events[i].sequence = 0;
        gSpchQueue.events[i].tick = 0;
        gSpchQueue.events[i].data = 0;
        gSpchQueue.events[i].channel = 0xFF;
        if (gSpchQueue.events[i].parameters != 0) {
            iSPCH_MemFree(gSpchQueue.events[i].parameters);
        }
        gSpchQueue.events[i].parameters = 0;
    }
    gSpchLastEventTick = 0;
    gSpchLastEventSequence = 0;
}

// Picks the slot for a new event: a free one, else one whose event has waited too long, else one
// holding an event of the same channel that is no more important than the new one.
int iSPCH_FindEventSlot(unsigned int priority, unsigned int channel) {
    int slot = -1;
    int keep = -1;
    int i;
    unsigned int tick;
    for (i = 0; i < SPCH_QUEUE_SIZE; i++) {
        if (gSpchQueue.events[i].active == 0) {
            slot = i;
            goto done;
        }
    }
    tick = SPCHEXT_gettick();
    for (i = 0; i < SPCH_QUEUE_SIZE; i++) {
        unsigned int lifetime = gSpchQueue.events[i].data->lifetime;
        if (lifetime != 0 && tick - gSpchQueue.events[i].tick > lifetime && keep != i) {
            iSPCH_ClearEvent(i);
            slot = i;
            goto done;
        }
    }
    for (i = 0; i < SPCH_QUEUE_SIZE; i++) {
        int eventChannel = gSpchQueue.events[i].channel;
        if (gSpchQueue.events[i].data->priority <= priority && eventChannel == channel) {
            slot = i;
            gSpchQueue.events[i].active = 0;
            gSpchQueue.counts[eventChannel]--;
            break;
        }
    }
done:
    return slot;
}

// Tells whether the event added last on a channel is still waiting.
int iSPCH_HasLastEvent(unsigned int channel) {
    return (unsigned int)gSpchQueue.lastSlots[channel] < SPCH_QUEUE_SIZE;
}

// Queues an event for its database's channel. Returns 0 when the event is unknown, loses its dice
// roll or finds no slot; the caller then still owns the parameters.
int iSPCH_AddEvent(unsigned int* parameters) {
    int added = 0;
    if (gSpchAddingEvent == 0) {
        gSpchAddingEvent = 1;
        if (parameters != 0) {
            EventSpec event = *(EventSpec*)parameters;
            VoxEvent* data = iSPCH_FindEvent(&event);
            if (data != 0) {
                unsigned int channel;
                if (iSPCH_FindEventChannel(&event, &channel)) {
                    int probability = data->probability;
                    if (iSPCH_Rand(100, -1) <= probability) {
                        int slot = iSPCH_FindEventSlot(data->priority, channel);
                        if (slot >= 0) {
                            int tick = SPCHEXT_gettick();
                            if (tick == gSpchLastEventTick) {
                                gSpchLastEventSequence++;
                            } else {
                                gSpchLastEventSequence = 0;
                            }
                            gSpchLastEventTick = tick;
                            gSpchQueue.events[slot].data = data;
                            gSpchQueue.events[slot].channel = channel;
                            gSpchQueue.events[slot].sequence = gSpchLastEventSequence;
                            gSpchQueue.events[slot].tick = tick;
                            if (gSpchQueue.events[slot].parameters != 0) {
                                iSPCH_MemFree(gSpchQueue.events[slot].parameters);
                            }
                            gSpchQueue.events[slot].parameters = parameters;
                            gSpchQueue.counts[channel]++;
                            gSpchQueue.events[slot].active = 1;
                            gSpchQueue.lastSlots[channel] = slot;
                            if (data->flags & VOXEVENT_PLAY_NOW) {
                                SPCH_PlayLastEvent(channel);
                            }
                            added = 1;
                        }
                    }
                }
            }
        }
    }
    gSpchAddingEvent = 0;
    return added;
}

// Queues an event with the parameters given as extra arguments.
int SPCH_AddEventV(int event, int parmCount, ...) {
    int added = 0;
    va_list arguments;
    unsigned int* parameters;
    va_start(arguments, parmCount);
    parameters = (unsigned int*)iSPCH_MemAlloc(parmCount * 4 + 4);
    if (parameters != 0) {
        parameters[0] = event;
        for (int i = 1; i <= parmCount; i++) {
            parameters[i] = va_arg(arguments, unsigned int);
        }
        added = iSPCH_AddEvent(parameters);
        if (added == 0) {
            iSPCH_MemFree(parameters);
        }
    }
    va_end(arguments);
    return added;
}

// Starts the follow-up list empty.
void iSPCH_InitFollowData(SPCHType_FollowData* followData) {
    followData->count = 0;
    followData->events = 0;
}

// Tells whether the event is one of those that may follow the last one.
int iSPCH_EventInFollowGroup(unsigned short event, SPCHType_FollowData* group) {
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

// Finds the most important event waiting on a channel, and the newest of those. Events that have
// waited too long are cleared on the way. With followData, only the events it lists count.
int iSPCH_ChooseEventSearch(SPCHType_FollowData* followData, unsigned int channel) {
    int slot = -1;
    int bestPriority = 0;
    int bestAge = -1;
    unsigned int bestSequence = 0;
    unsigned int now = SPCHEXT_gettick() + gSpchQueueLookahead;
    for (int i = 0; i < SPCH_QUEUE_SIZE; i++) {
        if (gSpchQueue.events[i].active != 0 && gSpchQueue.events[i].channel == channel) {
            VoxEvent* data = gSpchQueue.events[i].data;
            int expired = 0;
            int filtered = 0;
            int follows = 1;
            unsigned int age;
            if (followData != 0) {
                follows = iSPCH_EventInFollowGroup(data->eventId, followData);
            }
            age = now - gSpchQueue.events[i].tick;
            if (data->lifetime != 0 && age > data->lifetime) {
                expired = 1;
            }
            if (gSpchChannelFilters[channel] == 1 && (data->flags & VOXEVENT_FILTER_QUEUE)) {
                filtered = iSPCH_FilterDropsEvent(*(EventSpec*)gSpchQueue.events[i].parameters, data);
            }
            if (expired) {
                iSPCH_ClearEvent(i);
            } else if (follows && !filtered) {
                if (data->priority > bestPriority) {
                    slot = i;
                    bestAge = age;
                    bestPriority = data->priority;
                    bestSequence = gSpchQueue.events[slot].sequence;
                } else if (data->priority == bestPriority &&
                           (age < bestAge ||
                            (age == bestAge && gSpchQueue.events[i].sequence > bestSequence))) {
                    slot = i;
                    bestAge = age;
                    bestSequence = gSpchQueue.events[slot].sequence;
                }
            }
        }
    }
    return slot;
}

// Chooses the next event of a channel, preferring one that may follow the event spoken last.
int iSPCH_ChooseEvent(unsigned int channel) {
    int hasFollowData = 0;
    SPCHType_FollowData followData;
    int slot;
    iSPCH_InitFollowData(&followData);
    if (gSpchHistory[channel].event.event != 0xFFFF) {
        VoxEvent* event = iSPCH_FindEvent(&gSpchHistory[channel].event);
        if (event != 0) {
            hasFollowData = iSPCH_GetFollowData(event, &followData);
        }
    }
    if (hasFollowData) {
        slot = iSPCH_ChooseEventSearch(&followData, channel);
    } else {
        slot = iSPCH_ChooseEventSearch(0, channel);
    }
    if (hasFollowData && slot < 0) {
        slot = iSPCH_ChooseEventSearch(0, channel);
    }
    return slot;
}

// Throws away every waiting event and forgets what the channels said last.
void SPCH_ClearEventQueue(void) {
    int i;
    for (i = 0; i < SPCH_QUEUE_SIZE; i++) {
        if (gSpchQueue.events[i].active != 0) {
            gSpchQueue.events[i].active = 0;
            if (gSpchQueue.events[i].parameters != 0) {
                iSPCH_MemFree(gSpchQueue.events[i].parameters);
                gSpchQueue.events[i].parameters = 0;
            }
            gSpchQueue.counts[gSpchQueue.events[i].channel]--;
        }
    }
    for (i = 0; i < SPCH_CHANNELS; i++) {
        gSpchQueue.lastSlots[i] = -1;
        if (gSpchQueue.counts[i] != 0) {
            gSpchQueue.counts[i] = 0;
        }
    }
    iSPCH_InitInGame();
}

// Returns how many events are waiting on a channel.
int iSPCH_GetQueuedEventCount(unsigned int channel) {
    return gSpchQueue.counts[channel];
}

// Frees a queued event and drops the channel's reference to it as the last one added.
void iSPCH_ClearEvent(int slot) {
    if ((unsigned int)slot < SPCH_QUEUE_SIZE) {
        unsigned int channel;
        if (gSpchQueue.events[slot].parameters != 0) {
            iSPCH_MemFree(gSpchQueue.events[slot].parameters);
            gSpchQueue.events[slot].parameters = 0;
        }
        gSpchQueue.events[slot].active = 0;
        channel = gSpchQueue.events[slot].channel;
        if (slot == gSpchQueue.lastSlots[channel]) {
            gSpchQueue.lastSlots[channel] = -1;
        }
        gSpchQueue.counts[channel]--;
        if (gSpchQueue.counts[channel] < 0) {
            gSpchQueue.counts[channel] = 0;
        }
    }
}

// Clears the channel's events that were queued before the chosen one, except those marked to stay.
void iSPCH_ClearOldEvents(int slot) {
    unsigned int sequence = gSpchQueue.events[slot].sequence;
    int channel = gSpchQueue.events[slot].channel;
    int tick = gSpchQueue.events[slot].tick;
    for (int i = 0; i < SPCH_QUEUE_SIZE; i++) {
        if (i != slot && gSpchQueue.events[i].active != 0 && gSpchQueue.events[i].channel == channel) {
            unsigned int eventTick = gSpchQueue.events[i].tick;
            unsigned int eventSequence = gSpchQueue.events[i].sequence;
            if ((eventTick < tick || (eventTick == tick && eventSequence < sequence)) &&
                !(gSpchQueue.events[i].data->flags & VOXEVENT_KEEP)) {
                iSPCH_ClearEvent(i);
            }
        }
    }
}

// Asks the game's filter, if it has set one, whether the event may be spoken.
int iSPCH_AllowEvent(EventSpec* event) {
    int allowed = 1;
    if (gSpchCallbacks.filterEvent) {
        allowed = gSpchCallbacks.filterEvent(event);
    }
    return allowed;
}

// Speaks the event queued last on a channel right away, ahead of the others.
void SPCH_PlayLastEvent(unsigned int channel) {
    if (!gSpchPlaying) {
        gSpchPlaying = 1;
        if (channel < SPCH_CHANNELS && iSPCH_HasLastEvent(channel)) {
            int slot = gSpchQueue.lastSlots[channel];
            int chosen;
            iSPCH_ClearSentenceChoiceChannel(channel);
            chosen = iSPCH_ChooseSingleSentence(slot);
            iSPCH_ClearEvent(slot);
            if (chosen) {
                iSPCH_PlayChosen(channel);
            }
        }
    }
    gSpchPlaying = 0;
}

// Speaks a channel's chosen sentence, choosing one first when there is none. Returns its number of
// phrases, or 0 when the channel has nothing to say.
int SPCH_Play(unsigned int channel) {
    int played = 0;
    if (!gSpchPlaying) {
        gSpchPlaying = 1;
        if (iSPCH_HasChosenSentence(channel) || SPCH_Choose(channel)) {
            played = iSPCH_PlayChosen(channel);
        }
    }
    gSpchPlaying = 0;
    return played;
}

// Chooses the channel's next sentence. Events the game filters out or that have no fitting sentence
// are dropped on the way.
int SPCH_Choose(unsigned int channel) {
    int chosen = 0;
    if (channel < SPCH_CHANNELS && gSpchQueue.counts[channel] != 0) {
        int slot;
        do {
            EventSpec event;
            slot = iSPCH_ChooseEvent(channel);
            if (slot < 0) {
                return chosen;
            }
            event = *(EventSpec*)gSpchQueue.events[slot].parameters;
            if (iSPCH_AllowEvent(&event) == 1) {
                iSPCH_ClearSentenceChoiceChannel(channel);
                chosen = iSPCH_ChooseSingleSentence(slot);
                if (chosen) {
                    break;
                }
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
