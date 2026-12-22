// Starts the history of a game's speech and works out the data rate of the speech files.
#include "spch.h"

// Forgets which event each channel spoke last and how often it was repeated.
void iSPCH_InitInGame(void) {
    for (int i = 0; i < SPCH_CHANNELS; i++) {
        gSpchHistory[i].event.event = 0xFFFF;
        gSpchHistory[i].repeats = 0;
    }
}

// Returns how many bytes a second of speech takes in the given encoding.
int SPCH_GetSampleDataRate(int sampleRate, int sampleBits, CompressionType compression) {
    int byteRate = sampleRate * sampleBits / 8;
    switch (compression) {
    case COMPRESSION_NONE:
        break;
    case COMPRESSION_TEN_TO_ONE:
        byteRate /= 10;
        break;
    case COMPRESSION_SEVEN_TO_TWO:
        byteRate = byteRate * 2 / 7;
        break;
    }
    return byteRate;
}
