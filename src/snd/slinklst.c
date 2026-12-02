// Both SN maps place the five list routines in slinklst.o. Neighboring files remain provisional.
#include "snd/cmn/sndcmn.h"

// Starts an empty list with no head or tail.
void SNDLINKI_init(SNDLINKLIST *list) {
    list->phead = 0;
    list->ptail = 0;
    list->items = 0;
}

// Inserts a node at the head, extending both ends when the list is empty.
void SNDLINKI_push(SNDLINKLIST *list, SNDLINKNODE *node) {
    node->pnext = list->phead;
    node->pprev = 0;
    if (list->phead) {
        list->phead->pprev = node;
    } else {
        list->ptail = node;
    }
    list->phead = node;
    ++list->items;
}

// Appends a node at the tail.
void SNDLINKI_pushtail(SNDLINKLIST *list, SNDLINKNODE *node) {
    node->pnext = 0;
    node->pprev = list->ptail;
    if (list->ptail) {
        list->ptail->pnext = node;
    } else {
        list->phead = node;
    }
    list->ptail = node;
    ++list->items;
}

// Takes the head of the list, or returns null when it is empty.
SNDLINKNODE *SNDLINKI_pop(SNDLINKLIST *list) {
    SNDLINKNODE *node = list->phead;
    if (node) {
        list->phead = node->pnext;
        if (!list->phead) {
            list->ptail = 0;
        } else {
            list->phead->pprev = 0;
        }
        --list->items;
    }
    return node;
}

// Unlinks an existing member and repairs both neighboring links.
void SNDLINKI_remove(SNDLINKLIST *list, SNDLINKNODE *node) {
    if (node == list->phead) {
        list->phead = node->pnext;
    }
    if (node == list->ptail) {
        list->ptail = node->pprev;
    }
    if (node->pprev) {
        node->pprev->pnext = node->pnext;
    }
    if (node->pnext) {
        node->pnext->pprev = node->pprev;
    }
    --list->items;
}
