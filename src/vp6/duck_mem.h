#ifndef VP6_DUCK_MEM_H
#define VP6_DUCK_MEM_H

#ifdef __cplusplus
extern "C" {
#endif

void *duck_malloc(int size, int);
void duck_free(void *buffer);

#ifdef __cplusplus
}
#endif

// The decoder over-allocates by 32 bytes and starts each buffer on a cache line.
#define ALIGN32(p) (((unsigned long)(p) + 31) & ~31UL)

#endif
