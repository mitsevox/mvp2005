#ifndef SNDARAMMEM_H
#define SNDARAMMEM_H

struct SNDMEMREC;

// Pool bounds and allocation records are measured in 32-byte ARAM blocks.
struct SNDARAMSTATE {
    unsigned short count;
    unsigned short capacity;
    unsigned int start;
    unsigned int end;
    SNDMEMREC *allocations;
};

extern SNDARAMSTATE sndaram;

void SNDARAM_init(int capacity);
void SNDARAM_setpool(unsigned int address, int size);
void SNDARAM_restore();
void SNDARAM_constrain(unsigned int *address, int *size);
unsigned int SNDARAM_alloc(int size);
void SNDARAM_free(unsigned int address);

#endif
