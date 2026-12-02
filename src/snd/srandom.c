// Both SN maps place the seed and generator in srandom.o.

extern unsigned int SNDIrandseedorig[6];
extern unsigned int SNDIrandseed[6];

// Reseeds the six generator words from their original offsets.
void SNDI_randomseed(unsigned int seed) {
    for (int i = 0; i < 6; ++i) {
        SNDIrandseed[i] = SNDIrandseedorig[i] + seed;
    }
}
