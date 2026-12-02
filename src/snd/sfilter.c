// Both SN maps place the chain updates in sfilter.o. The split end remains provisional.
#include "snd/cmn/sndfilter.h"

// Places a filter before the first stage of equal or greater priority.
extern "C" void SFILTER_add(SNDFILTERLINK **head, SNDFILTERLINK *filter) {
    SNDFILTERLINK *next = *head;
    SNDFILTERLINK *prev = 0;
    while (next && next->priority < filter->priority) {
        prev = next;
        next = prev->next;
    }
    filter->next = next;
    if (next) {
        next->prev = filter;
    }
    if (!prev) {
        *head = filter;
    } else {
        prev->next = filter;
        filter->prev = prev;
    }
}

// Unlinks a filter if it is present in the chain.
extern "C" void SFILTER_remove(SNDFILTERLINK **head, SNDFILTERLINK *filter) {
    SNDFILTERLINK *prev = *head;
    if (filter == prev) {
        *head = prev->next;
        return;
    }
    SNDFILTERLINK *next = prev->next;
    while (next && next != filter) {
        prev = next;
        next = prev->next;
    }
    if (next && next == filter) {
        if (filter->next) {
            filter->next->prev = prev;
        }
        prev->next = prev->next->next;
    }
}
