// Both SN maps place the pan lookup in spantoaz.o. The following object remains provisional.
extern unsigned short sndpantoazimuthtab[128];

// Converts an SND pan index to the corresponding azimuth.
int SNDI_pantoazimuth(int pan) {
    return sndpantoazimuthtab[pan];
}
