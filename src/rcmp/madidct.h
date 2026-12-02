#ifndef RCMP_MADIDCT_H
#define RCMP_MADIDCT_H

extern int idctinput[64];

extern "C" void idctcompute(int* samples, int stride);

#endif
