/* FIFA and UEFA place these sentence-rule handlers in spchrule.o. */
#include "spch.h"

/* Read the packed values and masks for the rule tests in this sentence. */
void iSPCH_GetSentenceRuleSettings(VoxEvent *event, int sentence, unsigned int *values, unsigned int *mask) {
    int ruleCount, sentenceCount, width;
    unsigned char *table, *maskTable;
    int i;
    *values = 0;
    *mask = 0;
    ruleCount = event->ruleCount;
    sentenceCount = event->sentenceCount;
    width = (ruleCount + 7) / 8;
    table = event->tables + ((2 * sentenceCount + 3) & ~3) + ((3 * ruleCount + 3) & ~3);
    table += sentence * width;
    maskTable = table + sentenceCount * width;
    if (width <= 4) {
        for (i = 0; i < width; i++) {
            *values += (unsigned int)table[i] << ((3 - i) * 8);
            *mask += (unsigned int)maskTable[i] << ((3 - i) * 8);
        }
    }
}

/* Test the sentence's rule bits that the caller has not already masked out. */
int iSPCH_CheckSentenceRules(VoxEvent *event, int sentence, unsigned int rules, unsigned int mask) {
    unsigned int required, test;
    iSPCH_GetSentenceRuleSettings(event, sentence, &required, &test);
    test &= ~mask;
    required &= test;
    return (test & rules) == required;
}
