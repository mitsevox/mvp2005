/* These bank-table routines keep their existing provisional object edges. */
#include "spchsamp.h"

/* Begin speech initialization with an empty bank table and handle sequence. */
void iSPCH_InitBankTable(void) {
    lbl_806243F8 = 0;
    lbl_80624400 = 0;
    lbl_80624404 = 0;
    lbl_806243FC = 0;
}

/* Discard the bank table and its handle sequence when speech shuts down. */
void iSPCH_ResetBankTable(void) {
    lbl_806243F8 = 0;
    lbl_80624400 = 0;
    lbl_80624404 = 0;
    lbl_806243FC = 0;
}

/* Reserve space for one handle and bank header pointer per loaded bank. */
unsigned int SPCH_GetBankMemorySize(unsigned int count) {
    return count * sizeof(SPCHBankEntry);
}

/* Look up the bank ID without requiring a subbank match. */
short iSPCH_FindBank(unsigned short bank, int *handle) {
    int first = 0;
    int last = lbl_80624404 - 1;
    if (lbl_806243F8 != 0 && lbl_80624404 != 0) {
        while (first <= last) {
            int middle = (first + last) / 2;
            unsigned short entryBank = lbl_806243F8[middle].header->bank;
            if (bank == entryBank) {
                *handle = lbl_806243F8[middle].handle;
                return middle;
            }
            if (bank > entryBank) {
                first = middle + 1;
            } else {
                last = middle - 1;
            }
        }
    }
    return -1;
}

/* Find the exact bank and subbank pair in the sorted table. */
short iSPCH_FindSubBank(unsigned short bank, unsigned short subBank, int *handle) {
    int first = 0;
    int last = lbl_80624404 - 1;
    if (lbl_806243F8 != 0 && lbl_80624404 != 0) {
        while (first <= last) {
            int middle = (first + last) / 2;
            VOXBANKHDR *header = lbl_806243F8[middle].header;
            if (bank == header->bank && subBank == header->subBank) {
                *handle = lbl_806243F8[middle].handle;
                return middle;
            }
            if (bank > lbl_806243F8[middle].header->bank ||
                (bank == lbl_806243F8[middle].header->bank && subBank > lbl_806243F8[middle].header->subBank)) {
                first = middle + 1;
            } else {
                last = middle - 1;
            }
        }
    }
    return -1;
}

/* A sample is in bounds only when its subbank supplies a numeric limit. */
int iSPCH_TestSubBankBounds(int bank, unsigned int sample) {
    int inBounds = 0;
    if (lbl_806243F8 != 0 && bank >= 0) {
        unsigned short bound = lbl_806243F8[bank].header->sampleBound;
        if (bound != 0xFFFF) {
            inBounds = sample < bound;
        }
    }
    return inBounds;
}
