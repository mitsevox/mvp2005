// Finds the samples that can speak each phrase of a sentence, chooses the sentence that speaks an
// event, and keeps each channel's choice until it is played.
#include "spch.h"

#include <stddef.h>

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

int gSpchPickWeightScales[8] = {1, 4, 16, 64, 256, 1024, 4096, 16384};

SPCHSentenceChoice gSpchChoices[SPCH_CHANNELS];

// Reads the two keys that events select a database by.
void iSPCH_GetDataKeys(VoxData* data, unsigned int* bankKey, unsigned int* dataId) {
    *bankKey = data->bankKey;
    *dataId = data->dataId;
}

// Stores the values of a chosen sample that later phrases of the sentence have to agree with.
void iSPCH_PostMatchParmValue(VoxSentence* sentence, VoxPhrase* phrase, unsigned char* values) {
    unsigned int* stored = iSPCH_GetStoredParms(sentence);
    int parmCount = phrase->parmCount;
    for (int i = 0; i < parmCount; i++) {
        VoxMatchParm* parm = iSPCH_GetMatchParm(phrase, i);
        if (parm->source == VOXMATCH_OUTPUT) {
            int slot = parm->slot;
            if (slot & SPCH_SENTENCE_PARM) {
                stored[slot & 0x7F] |= 1 << values[i];
            }
        }
    }
}

// Tells whether the phrase stores a value of its chosen sample.
int iSPCH_HasMatchParmToPost(VoxPhrase* phrase) {
    int hasParm = 0;
    int parmCount = phrase->parmCount;
    for (int i = 0; i < parmCount; i++) {
        VoxMatchParm* parm = iSPCH_GetMatchParm(phrase, i);
        if (parm->source == VOXMATCH_OUTPUT) {
            hasParm = 1;
            break;
        }
    }
    return hasParm;
}

// Tells whether a sample's values fit the phrase, the event's parameters and the values stored so far.
int iSPCH_MatchSample(VoxSentence* sentence, VoxPhrase* phrase, unsigned int* parameters, unsigned char* values) {
    int matches = 1;
    int parmCount = phrase->parmCount;
    for (int i = 0; i < parmCount; i++) {
        unsigned int value = values[i];
        matches = 0;
        if (value < 32) {
            unsigned int bit = 1 << value;
            VoxMatchParm* parm = iSPCH_GetMatchParm(phrase, i);
            int source = parm->source;
            if (bit & parm->values) {
                if (source == VOXMATCH_NONE || source == VOXMATCH_OUTPUT) {
                    matches = 1;
                } else if (source == VOXMATCH_STORED) {
                    int slot = parm->slot;
                    if (slot & SPCH_SENTENCE_PARM) {
                        if (bit & iSPCH_GetStoredParms(sentence)[slot & 0x7F]) {
                            matches = 1;
                        }
                    } else {
                        EventSpec spec = *(EventSpec*)parameters;
                        unsigned char* globals;
                        if (iSPCH_GetGlobalMatchParmsArray(&spec, &globals) && (int)value == globals[slot]) {
                            matches = 1;
                        }
                    }
                } else if (bit & parameters[source]) {
                    matches = 1;
                }
            }
        } else {
            break;
        }
        if (!matches) {
            break;
        }
    }
    return matches;
}

// Finds the loaded bank that speaks the phrase. The event picks the subbank or the template.
int iSPCH_GetPhraseBank(VoxPhrase* phrase, unsigned int* parameters, PhrasePickInfo* pick) {
    int handle = -1;
    short bankIndex = -1;
    unsigned short bank = phrase->bank;
    int bankType = phrase->bankType;
    int bankParm = phrase->bankParm;
    pick->templateIndex = -1;
    pick->handle = -1;
    pick->bankIndex = -1;
    switch (bankType) {
    case 0:
        pick->bankIndex = iSPCH_FindBank(bank, handle);
        pick->handle = (short)handle;
        break;
    case 1:
        pick->bankIndex = iSPCH_FindSubBank(bank, parameters[bankParm], handle);
        pick->handle = handle;
        break;
    case 2:
        bankIndex = iSPCH_FindBank(bank, handle);
        if (iSPCH_TestSubBankBounds(bankIndex, parameters[bankParm])) {
            pick->templateIndex = parameters[bankParm];
        } else {
            handle = -1;
        }
        pick->bankIndex = bankIndex;
        pick->handle = handle;
        break;
    }
    return pick->handle >= 0;
}

// Marks a sample as used, so that it is not picked again in the bank's current cycle.
void iSPCH_ClearCycleBit(VOXBANKHDR* header, int sample) {
    int byteIndex = sample / 8 + 1;
    int fieldCount = header->parameterWidth & 0x7F;
    int recordBytes = header->sampleCount * (fieldCount + 2);
    unsigned char* cycles = (unsigned char*)header
        + SPCH_ALIGN4(offsetof(VOXBANKHDR, records) + recordBytes)
        + 4 * fieldCount;
    unsigned char mask = ~(1 << (sample % 8));
    cycles[byteIndex] &= mask;
}

// Tests one bit of a table. The result is the bit's mask, or 0.
int iSPCH_TestBit(unsigned char* bits, int index) {
    unsigned char mask = 1 << (index % 8);
    return bits[index / 8] & mask;
}

// Tells whether the phrase's template includes the sample. The templates are the bank's last table.
int iSPCH_CheckTemplateSample(PhrasePickInfo* pick, VOXBANKHDR* header, int sample) {
    int result = 0;
    int templateIndex = pick->templateIndex;
    if (header->sampleBound > templateIndex) {
        int fieldCount = header->parameterWidth & 0x7F;
        int sampleCount = header->sampleCount;
        int recordBytes = sampleCount * (fieldCount + 2);
        int bitIndex = sample + sampleCount * templateIndex;
        unsigned char* bits = (unsigned char*)header
            + SPCH_ALIGN4(offsetof(VOXBANKHDR, records) + recordBytes)
            + 4 * fieldCount;
        int cycleBytes = 0;
        if (header->parameterWidth & 0x80) {
            cycleBytes = (sampleCount + 7) / 8 + 1;
        }
        bits += cycleBytes;
        if (header->queueLength) {
            bits += header->queueLength + 1;
        }
        result = iSPCH_TestBit(bits, bitIndex);
    }
    return result;
}

// Tells whether the sample may be picked: the phrase's template has to include it, and it must not
// have been used in the bank's current cycle.
int iSPCH_SampleExists(PhrasePickInfo* pick, VOXBANKHDR* header, int sample) {
    int exists = 1;
    if (sample > header->sampleCount) {
        exists = 0;
    } else if (pick->templateIndex == -1 || (exists = iSPCH_CheckTemplateSample(pick, header, sample)) != 0) {
        if (header->parameterWidth & 0x80) {
            int fieldCount = header->parameterWidth & 0x7F;
            int recordBytes = header->sampleCount * (fieldCount + 2);
            unsigned char* bits = (unsigned char*)header
                + SPCH_ALIGN4(offsetof(VOXBANKHDR, records) + recordBytes)
                + 4 * fieldCount + 1;
            exists = iSPCH_TestBit(bits, sample);
        }
    }
    return exists;
}

// Adds a sample to the list of candidates. Returns 0 when the list is full.
int iSPCH_AppendSampleCandidate(SentencePickInfo* picks, int sample) {
    int added = 0;
    if (picks->candidateCount < 255) {
        picks->candidates[picks->candidateCount] = sample;
        picks->candidateCount++;
        added = 1;
    }
    return added;
}

// Tells whether any sample of the bank can have the values the event asks for.
int iSPCH_BankHasValidSamples(VoxPhrase* phrase, VOXBANKHDR* header, unsigned int* parameters) {
    int valid = 1;
    int parmCount = header->parameterWidth & 0x7F;
    unsigned int* masks = (unsigned int*)((unsigned char*)header
        + SPCH_ALIGN4(offsetof(VOXBANKHDR, records) + header->sampleCount * (parmCount + 2)));
    for (int i = 0; i < parmCount; i++) {
        VoxMatchParm* parm = iSPCH_GetMatchParm(phrase, i);
        if (parm->source != VOXMATCH_NONE && parm->source != VOXMATCH_STORED && parm->source != VOXMATCH_OUTPUT &&
            (masks[i] & parameters[parm->source]) == 0) {
            valid = 0;
            break;
        }
    }
    return valid;
}

// Lists the bank's samples that fit the phrase and were not played recently. When all of them were,
// the one played longest ago is used again. Returns the number of samples listed.
int iSPCH_ChooseSamples(SentencePickInfo* picks, VoxSentence* sentence, PhrasePickInfo* pick, VoxPhrase* phrase,
                        unsigned int* parameters) {
    int count = 0;
    int postsParm = iSPCH_HasMatchParmToPost(phrase);
    VOXBANKHDR* header = gSpchBanks[pick->bankIndex].header;
    int oldestTime = 0;
    int oldestSample = -1;
    int sampleCount = header->sampleCount;
    if (iSPCH_BankHasValidSamples(phrase, header, parameters)) {
        int stride = (header->parameterWidth & 0x7F) + 2;
        unsigned char* values = header->records;
        values += 2;
        int i;
        for (i = 0; i < sampleCount; i++) {
            if (iSPCH_MatchSample(sentence, phrase, parameters, values) && iSPCH_SampleExists(pick, header, i)) {
                int time = iSPCHBank_GetSampleTimeInQueue(header, i);
                if (time > 0) {
                    if (time > oldestTime) {
                        oldestTime = time;
                        oldestSample = i;
                    }
                } else {
                    if (iSPCH_AppendSampleCandidate(picks, i)) {
                        count++;
                    }
                    if (postsParm) {
                        iSPCH_PostMatchParmValue(sentence, phrase, values);
                    }
                }
            }
            values += stride;
        }
        if (count == 0 && oldestSample != -1) {
            if (iSPCH_AppendSampleCandidate(picks, oldestSample)) {
                count = 1;
            }
            if (postsParm) {
                values = header->records;
                values += oldestSample * stride;
                values += 2;
                iSPCH_PostMatchParmValue(sentence, phrase, values);
            }
        }
    }
    return count;
}

// Returns how long a number of bytes of speech plays, in hundredths of a second.
int iSPCH_BytesToCentiseconds(int bytes) {
    int time = 0;
    if (gSpchBytesPerSecond != 0) {
        time = bytes * 100 / gSpchBytesPerSecond;
    }
    return time;
}

// Returns how long the chosen samples of the sentence play, in hundredths of a second.
int iSPCH_SentenceLength(VoxSentence* sentence, SentencePickInfo* picks) {
    int bytes = 0;
    int phraseCount = sentence->phraseCountAndRule >> 2;
    int i = 0;
    if (phraseCount != 0) {
        do {
            unsigned int offset;
            unsigned int size;
            PhrasePickInfo* pick = &picks->phrases[i];
            int sample = picks->candidates[pick->choice];
            if (iSPCH_GetSampleSizeData(gSpchBanks[pick->bankIndex].header, sample, &offset, &size)) {
                bytes += size;
            }
            i++;
        } while (i < phraseCount);
    }
    return iSPCH_BytesToCentiseconds(bytes);
}

// Unpacks a pick weight: the lower five bits times the scale the upper three select.
int iSPCH_ExpandPickWeight(unsigned int weight) {
    return (weight & 31) * gSpchPickWeightScales[(weight >> 5) & 7];
}

// Puts the event's sentences in a random order in which heavier ones tend to come first. Sentences
// without a weight come last.
void iSPCH_RandomizeSentences(VoxEvent* event, unsigned char* order) {
    int weights[256];
    int total;
    int count;
    int sentenceCount = event->sentenceCount;
    int i;
    if (sentenceCount > 255) {
        sentenceCount = 255;
    }
    total = 0;
    for (i = 0; i < sentenceCount; i++) {
        VoxSentence* sentence = iSPCH_GetSentence(event, i);
        weights[i] = iSPCH_ExpandPickWeight(sentence->pickWeight);
        total += iSPCH_ExpandPickWeight(sentence->pickWeight);
    }
    count = 0;
    while (total > 0) {
        int draw = iSPCH_Rand(total, -1);
        for (i = 0; i < sentenceCount; i++) {
            draw -= weights[i];
            if (draw < 0) {
                break;
            }
        }
        order[count++] = i;
        total -= weights[i];
        weights[i] = 0;
    }
    for (i = 0; i < sentenceCount; i++) {
        VoxSentence* sentence = iSPCH_GetSentence(event, i);
        if (iSPCH_ExpandPickWeight(sentence->pickWeight) == 0) {
            order[count++] = i;
        }
    }
}

// Tells whether the event may be spoken once more in a row on the channel. A limit of 0 is none.
int iSPCH_RepeatEvent(VoxEvent* event, unsigned int channel) {
    int repeat = 1;
    if (event->eventId == gSpchHistory[channel].event.event) {
        int repeatLimit = event->repeatControl & 15;
        if (repeatLimit > 0) {
            repeat = gSpchHistory[channel].repeats < repeatLimit;
        }
    }
    return repeat;
}

// Tells whether the sentence may be spoken with the channel's filter as it is. Rule 1 keeps it for
// filter 2 and rule 2 for the others.
int iSPCH_ShortRuleStatus(VoxSentence* sentence, int status) {
    int rule = sentence->phraseCountAndRule & 3;
    int allowed = 0;
    if (rule == 1 && status == 2) {
        allowed = 1;
    } else if (rule == 2 && status != 2) {
        allowed = 1;
    } else if (rule == 0) {
        allowed = 1;
    }
    return allowed;
}

// Clears the values the sentence's phrases store for each other.
void iSPCH_InitMatchParmIO(VoxSentence* sentence) {
    unsigned int* stored = iSPCH_GetStoredParms(sentence);
    for (int i = 0; i < sentence->storedParmCount; i++) {
        stored[i] = 0;
    }
}

// Tells whether the values the phrase needs from other phrases have been stored.
int iSPCH_MatchParmInputsSet(VoxSentence* sentence, VoxPhrase* phrase) {
    int set = 1;
    int parmCount = phrase->parmCount;
    for (int i = 0; i < parmCount; i++) {
        VoxMatchParm* parm = iSPCH_GetMatchParm(phrase, i);
        if (parm->source == VOXMATCH_STORED) {
            int slot = parm->slot;
            if (slot != 0xFF && (slot & SPCH_SENTENCE_PARM)) {
                unsigned int* stored = iSPCH_GetStoredParms(sentence);
                slot &= 0x7F;
                if (stored != 0 && stored[slot] == 0) {
                    set = 0;
                    break;
                }
            }
        }
    }
    return set;
}

// Tells whether the chosen samples agree on the values the phrases share. Phrases that wait for a
// value are tried again after the ones that store it.
int iSPCH_TestMatchParms(SentencePickInfo* picks, VoxSentence* sentence) {
    int matches = 1;
    int allDone = 0;
    int phraseCount;
    int i;
    unsigned int* stored = iSPCH_GetStoredParms(sentence);
    iSPCH_InitMatchParmIO(sentence);
    for (i = 0; i < SPCH_MAX_PHRASES; i++) {
        picks->phrases[i].done = 0;
    }
    phraseCount = sentence->phraseCountAndRule >> 2;
    while (!allDone) {
        allDone = 1;
        for (i = 0; i < phraseCount; i++) {
            if (!picks->phrases[i].done) {
                unsigned char* values;
                picks->phrases[i].done = 1;
                VoxPhrase* phrase = iSPCH_GetPhrase(sentence, i);
                int parmCount = phrase->parmCount;
                values = iSPCH_GetSampleParmAddr(gSpchBanks[picks->phrases[i].bankIndex].header,
                                                 picks->candidates[picks->phrases[i].choice]);
                if (values == 0) {
                    matches = 0;
                    goto done;
                }
                for (int j = 0; j < parmCount; j++) {
                    VoxMatchParm* parm = iSPCH_GetMatchParm(phrase, j);
                    int slot = parm->slot;
                    if (slot != 0xFF && (slot & SPCH_SENTENCE_PARM)) {
                        slot &= 0x7F;
                        if (parm->source == VOXMATCH_STORED) {
                            int allowed = stored[slot];
                            if (allowed == 0) {
                                picks->phrases[i].done = 0;
                                allDone = 0;
                            } else if (((allowed >> values[j]) & 1) == 0) {
                                matches = 0;
                                goto done;
                            }
                        } else if (parm->source == VOXMATCH_OUTPUT) {
                            stored[slot] = 1 << values[j];
                        }
                    }
                }
            }
        }
    }
done:
    return matches;
}

// Lists the samples that fit each phrase of the sentence. Phrases that need a value from another
// phrase wait until it is stored. Returns 0 when a phrase has no sample.
int iSPCH_SentenceGetChoices(SentencePickInfo* picks, VoxSentence* sentence, unsigned int* parameters, int status) {
    int found = 1;
    int phraseCount = sentence->phraseCountAndRule >> 2;
    int tries = 200;
    int ready;
    if (phraseCount <= SPCH_MAX_PHRASES && iSPCH_ShortRuleStatus(sentence, status)) {
        iSPCH_InitMatchParmIO(sentence);
        picks->phraseCount = phraseCount;
        do {
            ready = 1;
            tries--;
            for (int i = 0; i < phraseCount; i++) {
                VoxPhrase* phrase = iSPCH_GetPhrase(sentence, i);
                PhrasePickInfo* pick = &picks->phrases[i];
                if (!iSPCH_MatchParmInputsSet(sentence, phrase)) {
                    ready = 0;
                } else if (!pick->done) {
                    int count;
                    pick->firstCandidate = picks->candidateCount;
                    if (!iSPCH_GetPhraseBank(phrase, parameters, pick)) {
                        found = 0;
                        goto done;
                    }
                    count = iSPCH_ChooseSamples(picks, sentence, pick, phrase, parameters);
                    if (count == 0) {
                        found = 0;
                        goto done;
                    }
                    pick->candidateCount = count;
                    pick->done = 1;
                }
            }
        } while (!ready && tries > 0);
        if (tries == 0) {
            found = 0;
        }
    } else {
        found = 0;
    }
done:
    return found;
}

// Shuffles the candidates of each phrase.
void iSPCH_RandomizeSentencePicks(VoxSentence* sentence, SentencePickInfo* picks) {
    int phraseCount = sentence->phraseCountAndRule >> 2;
    for (int i = 0; i < phraseCount; i++) {
        PhrasePickInfo* pick = &picks->phrases[i];
        unsigned char* candidates = &picks->candidates[pick->firstCandidate];
        int count = pick->candidateCount;
        while (count > 1) {
            int index = iSPCH_Rand(count, -1);
            unsigned char candidate = candidates[count - 1];
            candidates[count - 1] = candidates[index];
            candidates[index] = candidate;
            count--;
        }
    }
}

// Moves on to the next combination of samples, the last phrase's first. Returns 1 when all have been
// tried.
int iSPCH_IterateChoice(VoxSentence* sentence, SentencePickInfo* picks) {
    int moved = 0;
    int finished = 0;
    int phrase = (sentence->phraseCountAndRule >> 2) - 1;
    PhrasePickInfo* pick = &picks->phrases[phrase];
    int candidateCount = pick->candidateCount;
    int end = pick->firstCandidate + candidateCount;
    do {
        pick->choice++;
        if (pick->choice < end) {
            moved = 1;
        } else {
            pick->choice = pick->firstCandidate;
            phrase--;
            if (phrase < 0) {
                moved = 1;
                finished = 1;
            }
            pick = &picks->phrases[phrase];
            candidateCount = pick->candidateCount;
            end = pick->firstCandidate + candidateCount;
        }
    } while (!moved);
    return finished;
}

// Tries the combinations of samples until one agrees on the shared values and is short enough.
int iSPCH_ChooseSentenceIteratively(VoxSentence* sentence, SentencePickInfo* picks, int maxLength) {
    int fits = 0;
    int finished = 0;
    int phraseCount = sentence->phraseCountAndRule >> 2;
    for (int i = 0; i < phraseCount; i++) {
        picks->phrases[i].choice = picks->phrases[i].firstCandidate;
    }
    while (!finished && !fits) {
        fits = 1;
        if (maxLength != 0) {
            fits = iSPCH_SentenceLength(sentence, picks) <= maxLength;
        }
        if (fits && sentence->storedParmCount != 0 && !iSPCH_TestMatchParms(picks, sentence)) {
            fits = 0;
        }
        if (!fits) {
            finished = iSPCH_IterateChoice(sentence, picks);
        }
    }
    return fits;
}

// Picks one of the phrase's candidates, avoiding the latest picks from the same bank.
int iSPCH_PickPhraseSample(PhrasePickInfo* pick) {
    pick->choice = pick->firstCandidate + iSPCH_Rand(pick->candidateCount, pick->bankIndex);
    return 1;
}

// Stores the values of the chosen samples that later events have to agree with.
void iSPCH_PostGlobalMatchParms(EventSpec* spec, SentencePickInfo* picks, VoxSentence* sentence) {
    unsigned char* globals;
    if (iSPCH_GetGlobalMatchParmsArray(spec, &globals)) {
        int phraseCount = sentence->phraseCountAndRule >> 2;
        for (int i = 0; i < phraseCount; i++) {
            VoxPhrase* phrase = iSPCH_GetPhrase(sentence, i);
            for (int j = 0; j < phrase->parmCount; j++) {
                VoxMatchParm* parm = iSPCH_GetMatchParm(phrase, j);
                if (parm->source == VOXMATCH_OUTPUT) {
                    if ((parm->slot & SPCH_SENTENCE_PARM) == 0) {
                        unsigned char* values = iSPCH_GetSampleParmAddr(gSpchBanks[picks->phrases[i].bankIndex].header,
                                                                        picks->candidates[picks->phrases[i].choice]);
                        if (values != 0) {
                            globals[parm->slot] = values[j];
                        }
                    }
                }
            }
        }
    }
}

// Chooses one sample for every phrase of the sentence.
int iSPCH_SentenceMakeChoice(EventSpec* spec, SentencePickInfo* picks, VoxSentence* sentence, int status,
                             int maxLength) {
    int chosen;
    if (maxLength > 0 || sentence->storedParmCount != 0) {
        iSPCH_RandomizeSentencePicks(sentence, picks);
        chosen = iSPCH_ChooseSentenceIteratively(sentence, picks, maxLength);
    } else {
        int phraseCount = sentence->phraseCountAndRule >> 2;
        chosen = 1;
        for (int i = 0; i < phraseCount; i++) {
            PhrasePickInfo* pick = &picks->phrases[i];
            if (pick->candidateCount == 0) {
                chosen = 0;
                goto done;
            }
            if (!iSPCH_PickPhraseSample(pick)) {
                chosen = 0;
                goto done;
            }
        }
    }
    iSPCH_PostGlobalMatchParms(spec, picks, sentence);
done:
    return chosen;
}

// Tells the game's rules about the values of the samples that are about to play.
void iSPCH_ConstantRuleSet(EventSpec* spec, VoxEvent* event, VoxSentence* sentence) {
    if (gSpchCallbacks.setRule != 0) {
        EventDatInfo* info;
        if (iSPCH_FindEventDatInfo(spec, &info)) {
            int phraseCount = sentence->phraseCountAndRule >> 2;
            unsigned int channel = info->channel;
            unsigned int dataId = info->data->dataId;
            for (int i = 0; i < phraseCount; i++) {
                VoxPhrase* phrase = iSPCH_GetPhrase(sentence, i);
                int parmCount = phrase->parmCount;
                for (int j = 0; j < parmCount; j++) {
                    int rule = iSPCH_GetMatchParm(phrase, j)->rule;
                    if (rule != 0xFF) {
                        int id = iSPCH_GetRuleID(event, rule);
                        unsigned char* values = iSPCH_GetSampleParmAddr(
                            gSpchBanks[gSpchChoices[channel].phrases[i].bankIndex].header,
                            gSpchChoices[channel].phrases[i].sample);
                        if (values != 0) {
                            unsigned int value = 1 << values[j];
                            gSpchCallbacks.setRule(spec, id, value, dataId);
                        }
                    }
                }
            }
        }
    }
}

// Asks the game to play the chosen sample of each phrase. Returns how long they play, in hundredths
// of a second.
int iSPCH_MakeSampleRequests(VoxEvent* event, VoxSentence* sentence, EventSpec* spec) {
    int bytes = 0;
    int length = 0;
    EventDatInfo* info;
    if (gSpchCallbacks.requestSample != 0 && iSPCH_FindEventDatInfo(spec, &info)) {
        int phraseCount = sentence->phraseCountAndRule >> 2;
        unsigned int channel = info->channel;
        unsigned int dataId = info->data->dataId;
        SPCHPhraseChoice* choice;
        int bankIndex;
        int i;
        for (i = 0; i < phraseCount; i++) {
            choice = &gSpchChoices[channel].phrases[i];
            int handle = choice->handle;
            bankIndex = choice->bankIndex;
            if (gSpchBanks[bankIndex].handle != handle) {
                choice->bankIndex = iSPCH_FindBankIndexFromHandle(handle);
                if (choice->bankIndex < 0) {
                    goto done;
                }
            }
        }
        for (i = 0; i < phraseCount; i++) {
            SPCHType_SampleRequestData request;
            unsigned int offset;
            unsigned int size;
            choice = &gSpchChoices[channel].phrases[i];
            int handle = choice->handle;
            int sample = choice->sample;
            bankIndex = choice->bankIndex;
            VOXBANKHDR* header = gSpchBanks[bankIndex].header;
            if ((header->parameterWidth & 0x80) && gSpchUseCycles) {
                iSPCH_ClearCycleBit(header, sample);
            }
            if (iSPCH_GetSampleSizeData(header, sample, &offset, &size)) {
                unsigned int start = offset;
                int templateSize = header->endOffset * ((header->offsetScale + 1) << 8);
                if (choice->templateIndex != -1) {
                    start += choice->templateIndex * templateSize;
                }
                bytes += size;
                request.handle = handle;
                request.offset = start;
                request.size = size;
                request.event = *spec;
                request.dataId = dataId;
                request.channel = channel;
                request.subBank = header->subBank;
                if (i == 0) {
                    request.interrupt = (event->flags & VOXEVENT_PLAY_NOW) != 0;
                } else {
                    request.interrupt = 0;
                }
                gSpchCallbacks.requestSample(&request);
                iSPCHBank_AddToQueue(header, sample);
            }
        }
        length = iSPCH_BytesToCentiseconds(bytes);
    }
done:
    return length;
}

// Starts a sentence without any candidate samples.
void iSPCH_InitSentencePicks(SentencePickInfo* picks) {
    picks->candidateCount = 0;
    picks->phraseCount = 0;
    for (int i = 0; i < SPCH_MAX_PHRASES; i++) {
        picks->phrases[i].done = 0;
    }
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

// Sets how far ahead of the clock the queue looks when it decides whether an event has expired.
void SPCH_SetQueueLookahead(unsigned int ticks) {
    gSpchQueueLookahead = ticks;
}
