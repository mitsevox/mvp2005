// Questions about a sentence's phrases and an event's rules.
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
