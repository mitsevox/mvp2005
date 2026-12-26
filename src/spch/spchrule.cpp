// The rules by which an event chooses between its sentences, which the game answers and is told about.
#include "spch.h"

// Tells whether any phrase of the sentence depends on one of the event's parameters.
int iSPCH_SentenceUsesParm(VoxSentence* sentence, int parm) {
    int uses = 0;
    int phraseCount = sentence->phraseCountAndRule >> 2;
    for (int i = 0; i < phraseCount; i++) {
        VoxPhrase* phrase = iSPCH_GetPhrase(sentence, i);
        if (phrase->bankParm == parm) {
            uses = 1;
            break;
        }
        int parmCount = phrase->parmCount;
        for (int j = 0; j < parmCount; j++) {
            if (iSPCH_GetMatchParm(phrase, j)->source == parm) {
                uses = 1;
                break;
            }
        }
    }
    return uses;
}

// Returns the number of the rule at a position in the event's rule table.
int iSPCH_GetRuleID(VoxEvent* event, int index) {
    VoxRule rule;
    unsigned char* rules = iSPCH_GetEventRules(event);
    rule.id = rules[3 * index];
    rule.parm = rules[3 * index + 1];
    rule.type = rules[3 * index + 2];
    return rule.id;
}

// Tells the game which of the event's rules the chosen sentence just used, and with what values.
void iSPCH_RuleSet(EventSpec* spec, VoxEvent* event, int sentence, unsigned int* parameters) {
    if (gSpchCallbacks.setRule != 0) {
        unsigned int dataId;
        VoxSentence* chosen;
        unsigned char* rules;
        int ruleCount;
        iSPCH_GetDatID(spec, &dataId);
        ruleCount = event->ruleCount;
        chosen = iSPCH_GetSentence(event, sentence);
        rules = iSPCH_GetEventRules(event);
        for (int i = 0; i < ruleCount; i++) {
            VoxRule rule;
            rule.id = rules[3 * i];
            rule.parm = rules[3 * i + 1];
            rule.type = rules[3 * i + 2];
            int id = rule.id;
            int parm = rule.parm;
            switch (rule.type) {
            case 0:
            case 3:
                if (iSPCH_SentenceUsesParm(chosen, parm)) {
                    gSpchCallbacks.setRule(spec, id, parameters[parm], dataId);
                }
                break;
            case 1:
            case 2:
                break;
            }
        }
    }
}

// Asks the game about each of the event's rules. The result has a bit for every rule that holds, and
// unknown gets a bit for every rule the game has no answer to.
unsigned int iSPCH_GetRuleSettings(EventSpec* spec, VoxEvent* event, unsigned int* parameters,
                                   unsigned int* unknown) {
    unsigned int settings = 0;
    unsigned int unanswered = 0;
    unsigned int dataId;
    unsigned char* rules;
    int ruleCount;
    int i;
    int parm;
    iSPCH_GetDatID(spec, &dataId);
    ruleCount = event->ruleCount;
    rules = iSPCH_GetEventRules(event);
    for (i = 0; i < ruleCount; i++) {
        unsigned int setting = 0;
        VoxRule rule;
        rule.id = rules[3 * i];
        rule.parm = rules[3 * i + 1];
        rule.type = rules[3 * i + 2];
        parm = rule.parm;
        if (parm != 0) {
            int answer;
            unsigned int value = parameters[parm];
            unsigned int bit = 1 << (31 - i);
            if (gSpchCallbacks.testRule != 0) {
                answer = gSpchCallbacks.testRule(spec, rule.id, value, dataId);
            } else {
                answer = -1;
            }
            if (answer == 0) {
                setting = 0;
            } else if (answer > 0) {
                setting = bit;
            } else {
                unanswered |= bit;
            }
            settings |= setting;
        }
    }
    for (i = 0; i < ruleCount; i++) {
        unsigned int setting = 0;
        VoxRule rule;
        rule.id = rules[3 * i];
        rule.parm = rules[3 * i + 1];
        rule.type = rules[3 * i + 2];
        parm = rule.parm;
        if (parm == 0) {
            int answer;
            unsigned int bit = 1 << (31 - i);
            if (gSpchCallbacks.testRule != 0) {
                answer = gSpchCallbacks.testRule(spec, rule.id, 0, dataId);
            } else {
                answer = -1;
            }
            if (answer == 0) {
                setting = 0;
            } else if (answer > 0) {
                setting = bit;
            } else {
                unanswered |= bit;
            }
            settings |= setting;
        }
    }
    *unknown = unanswered;
    return settings;
}

// Reads which rules a sentence asks for and which of them it tests, as bits from the top down.
void iSPCH_GetSentenceRuleSettings(VoxEvent* event, int sentence, unsigned int* values, unsigned int* mask) {
    int ruleBytes;
    unsigned char* valueBits;
    unsigned char* maskBits;
    *values = 0;
    *mask = 0;
    ruleBytes = (event->ruleCount + 7) / 8;
    valueBits = iSPCH_GetSentenceRules(event);
    valueBits += sentence * ruleBytes;
    maskBits = valueBits + ruleBytes * event->sentenceCount;
    if (ruleBytes <= 4) {
        for (int i = 0; i < ruleBytes; i++) {
            *values += valueBits[i] << (8 * (3 - i));
            *mask += maskBits[i] << (8 * (3 - i));
        }
    }
}

// Tests the sentence's rules against the current settings, leaving out the ones in ignored.
int iSPCH_CheckSentenceRules(VoxEvent* event, int sentence, unsigned int rules, unsigned int ignored) {
    unsigned int required;
    unsigned int tested;
    iSPCH_GetSentenceRuleSettings(event, sentence, &required, &tested);
    tested &= ~ignored;
    required &= tested;
    return (tested & rules) == required;
}
