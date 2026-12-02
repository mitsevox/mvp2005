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

#endif
