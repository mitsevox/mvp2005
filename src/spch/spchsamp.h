#ifndef SPCHSAMP_H
#define SPCHSAMP_H

// In progress. The speech bank readers expose this prefix of the sample table. The records are
// followed, on word boundaries, by one mask per parameter, the cycle groups, the queue of recent
// samples and the templates.
struct VOXBANKHDR {
    unsigned short bank;
    unsigned short subBank;
    unsigned char parameterWidth; // The low seven bits count the parameters; the top bit says cycles are used.
    unsigned char sampleCount;
    unsigned char queueLength;
    unsigned char offsetScale;
    unsigned short endOffset;
    unsigned short sampleBound;
    unsigned char records[1]; // Each holds a two-byte offset and the sample's parameters.
};

// Entries associate a loaded bank's packed header with its handle.
struct SPCHBankEntry {
    int handle;
    VOXBANKHDR* header;
};

#endif
