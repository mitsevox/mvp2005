// Chooses the sentence that speaks an event, and keeps each channel's choice until it is played.
#include "spch.h"

// Tells which of the event's parameters pass the check stated for them, one bit each.
inline unsigned short iSPCH_GetValidParms(VoxEvent* event, unsigned int* parameters) {
    unsigned short bit = 1;
    unsigned short valid = 0;
    unsigned int modes = *(unsigned int*)iSPCH_GetParmChecks(event);
    for (int i = 0; i < 16; i++) {
        if (iSPCH_TestValidParm(modes, parameters[i + 1], i)) {
            valid |= bit;
        }
        bit <<= 1;
    }
    return valid;
}

// Drops a channel's choice and its copy of the event's parameters.
void iSPCH_ClearSentenceChoiceChannel(unsigned int channel) {
    if (gSpchChoices[channel].parameters != 0) {
        iSPCH_MemFree(gSpchChoices[channel].parameters);
        gSpchChoices[channel].parameters = 0;
    }
    iSPCH_ResetSentenceChoice(channel);
}

// Starts every channel without a choice.
void iSPCH_InitSentenceChoice(void) {
    for (int i = 0; i < SPCH_CHANNELS; i++) {
        iSPCH_ResetSentenceChoice(i);
    }
}

// Keeps the chosen sentence, its samples and a copy of the event's parameters for the channel.
void iSPCH_SaveChosenSentence(SentencePickInfo* picks, unsigned int channel, VoxEvent* event,
                              VoxSentence* sentence, int sentenceIndex, unsigned int* parameters) {
    if (gSpchChoices[channel].parameters != 0) {
        iSPCH_MemFree(gSpchChoices[channel].parameters);
    }
    gSpchChoices[channel].parameters = (unsigned int*)iSPCH_MemAlloc((event->parmCount + 1) * 4);
    if (gSpchChoices[channel].parameters != 0) {
        int phraseCount;
        int i;
        gSpchChoices[channel].event = event;
        gSpchChoices[channel].sentence = sentence;
        gSpchChoices[channel].sentenceIndex = sentenceIndex;
        for (i = 0; i <= event->parmCount; i++) {
            gSpchChoices[channel].parameters[i] = parameters[i];
        }
        gSpchChoices[channel].valid = 1;
        phraseCount = sentence->phraseCountAndRule >> 2;
        for (i = 0; i < phraseCount; i++) {
            gSpchChoices[channel].phrases[i].bankIndex = picks->phrases[i].bankIndex;
            gSpchChoices[channel].phrases[i].handle = picks->phrases[i].handle;
            gSpchChoices[channel].phrases[i].templateIndex = picks->phrases[i].templateIndex;
            gSpchChoices[channel].phrases[i].sample = picks->candidates[picks->phrases[i].choice];
        }
        gSpchChoices[channel].phraseCount = phraseCount;
    }
}

// Tells whether a channel has a sentence ready to play.
int iSPCH_HasChosenSentence(unsigned int channel) {
    return gSpchChoices[channel].valid;
}

// Hands a channel's chosen sentence to the game to play, and counts how often its event repeats.
// Returns the number of phrases.
int iSPCH_PlayChosen(unsigned int channel) {
    int phraseCount = 0;
    if (channel < SPCH_CHANNELS && iSPCH_HasChosenSentence(channel)) {
        EventSpec event = *(EventSpec*)gSpchChoices[channel].parameters;
        iSPCH_RuleSet(&event, gSpchChoices[channel].event, gSpchChoices[channel].sentenceIndex,
                      gSpchChoices[channel].parameters);
        iSPCH_ConstantRuleSet(&event, gSpchChoices[channel].event, gSpchChoices[channel].sentence);
        iSPCH_MakeSampleRequests(gSpchChoices[channel].event, gSpchChoices[channel].sentence, &event);
        phraseCount = gSpchChoices[channel].sentence->phraseCountAndRule >> 2;
        if (event.event == gSpchHistory[channel].event.event) {
            gSpchHistory[channel].repeats++;
        } else {
            gSpchHistory[channel].event = event;
            gSpchHistory[channel].repeats = 1;
        }
    }
    iSPCH_ClearSentenceChoiceChannel(channel);
    return phraseCount;
}

// Tells whether a parameter passes its check: 1 asks for a value other than 0, 2 for a known value.
int iSPCH_TestValidParm(unsigned int modes, unsigned int value, int parm) {
    int valid = 0;
    switch ((modes >> (2 * parm)) & 3) {
    case 1:
        if (value != 0) {
            valid = 1;
        }
        break;
    case 2:
        if (value != (unsigned int)-1) {
            valid = 1;
        }
        break;
    }
    return valid;
}

// Tells whether the sentence fits all of the event's contexts.
int iSPCH_SentenceIsContextMatch(VoxEvent* event, VoxSentence* sentence, unsigned int* parameters) {
    int matches = 1;
    int contextCount = event->repeatControl >> 4;
    if (contextCount != 0) {
        unsigned int* masks = iSPCH_GetContextMasks(sentence);
        unsigned char* contexts = iSPCH_GetEventContexts(event);
        for (int i = 0; i < contextCount; i++) {
            VoxRule context;
            unsigned int mask = masks[i];
            context.id = contexts[3 * i];
            context.parm = contexts[3 * i + 1];
            context.type = contexts[3 * i + 2];
            if (mask != 0 && (mask & parameters[context.parm]) == 0) {
                matches = 0;
                break;
            }
        }
    }
    return matches;
}

// Rolls the sentence's chance of being considered.
int iSPCH_CheckFrequency(VoxSentence* sentence) {
    return iSPCH_Rand(100, -1) < sentence->frequency;
}

// Tries the event's sentences in random order and saves the first that fits everything known about
// the play. Returns 0 when none does, or -1 when the event has no sentences.
int iSPCH_ChooseSentence(unsigned int* parameters) {
    int chosen = 0;
    int i = 0;
    unsigned short validParms = 0;
    int maxLength = 0;
    unsigned int unknownRules = 0;
    unsigned int channel;
    EventSpec spec = *(EventSpec*)parameters;
    VoxEvent* event = iSPCH_FindEvent(&spec);
    if (event != 0 && iSPCH_FindEventChannel(&spec, &channel) && iSPCH_RepeatEvent(event, channel)) {
        unsigned char order[256];
        unsigned int rules;
        int sentenceCount;
        int checksParms;
        int filter = gSpchChannelFilters[channel];
        if (filter == 1) {
            if ((event->flags & VOXEVENT_FILTERED) == 0) {
                filter = 0;
            } else {
                maxLength = iSPCH_GetFilterLength(&spec);
            }
        }
        rules = iSPCH_GetRuleSettings(&spec, event, parameters, &unknownRules);
        iSPCH_RandomizeSentences(event, order);
        sentenceCount = event->sentenceCount;
        if (sentenceCount <= 0) {
            chosen = -1;
        } else {
            checksParms = (event->flags & VOXEVENT_PARM_CHECK) != 0;
            if (checksParms) {
                validParms = iSPCH_GetValidParms(event, parameters);
            }
            for (chosen = 0; chosen == 0 && i < sentenceCount; i++) {
                int parmsMatch = 1;
                int index = order[i];
                VoxSentence* sentence;
                if (index < 0 || index >= sentenceCount) {
                    goto done;
                }
                sentence = iSPCH_GetSentence(event, index);
                if (iSPCH_CheckFrequency(sentence) && iSPCH_SentenceIsContextMatch(event, sentence, parameters) &&
                    iSPCH_CheckSentenceRules(event, index, rules, unknownRules)) {
                    if (checksParms) {
                        parmsMatch = iSPCH_GetRequiredParms(event, index) == validParms;
                    }
                    if (parmsMatch) {
                        SentencePickInfo picks;
                        iSPCH_InitSentencePicks(&picks);
                        if (iSPCH_SentenceGetChoices(&picks, sentence, parameters, filter) > 0) {
                            chosen = iSPCH_SentenceMakeChoice(&spec, &picks, sentence, filter, maxLength);
                            if (chosen) {
                                iSPCH_SaveChosenSentence(&picks, channel, event, sentence, index, parameters);
                            }
                        }
                    }
                }
            }
        }
    }
done:
    return chosen;
}

// Chooses a sentence for a queued event. While none fits, the game may change the event's parameters
// and have it tried again.
int iSPCH_ChooseSingleSentence(int slot) {
    int chosen = 0;
    unsigned int* parameters = gSpchQueue.events[slot].parameters;
    if (parameters != 0) {
        chosen = iSPCH_ChooseSentence(parameters);
        if (chosen == 0 && gSpchCallbacks.retryEvent != 0) {
            int attempt = 0;
            int retry;
            do {
                retry = gSpchCallbacks.retryEvent(attempt, parameters);
                if (retry >= 0) {
                    chosen = iSPCH_ChooseSentence(parameters);
                }
                attempt++;
            } while (chosen == 0 && retry > 0);
        }
        if (chosen < 0) {
            chosen = 0;
        }
    }
    return chosen;
}
