#ifndef SNDDRV_H
#define SNDDRV_H

int SNDDRV_getmastervoice(int voice);
int SNDDRV_getsamplechan(int voice);
int SNDDRV_dmapost(unsigned long direction, void *source, void *destination, unsigned long size, int slot);

void SNDI_mutexalloc();
void SNDI_mutexfree();
void SNDI_mutexlock();
void SNDI_mutexunlock();

#endif
