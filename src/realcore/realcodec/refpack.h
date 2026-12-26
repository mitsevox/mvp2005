#ifndef REALCORE_REALCODEC_REFPACK_H
#define REALCORE_REALCODEC_REFPACK_H

int REF_decode(void* destination, const void* source, int* packedSize);

extern "C" {
// Packs the input. Without writeOutput it only gives the packed size.
int RefPackEncodeOrMeasure(const unsigned char* input, int length, char* packed, int writeOutput);
int sizerefpack(const void* packed, int* packedSize);
int unpackz(const void* source, void* destination);
int unpack(const void* source, void* destination);
int unpacksizez(const void* source);
int unpacksize(const void* source);
}

#endif
