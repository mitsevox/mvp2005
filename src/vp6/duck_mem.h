#ifndef VP6_DUCK_MEM_H
#define VP6_DUCK_MEM_H

#ifdef __cplusplus
extern "C" {
#else
/* The C allocation entry points call these SN C++ exports. */
void *Alloc__3Vp6i(int size);
void Free__3Vp6Pv(void *buffer);
#endif

void *duck_malloc(int size, int);
void duck_free(void *buffer);

#ifdef __cplusplus
}
#endif

// The decoder over-allocates by 32 bytes and starts each buffer on a cache line.
#define ALIGN32(p) (((unsigned long)(p) + 31) & ~31UL)

#endif
