#ifndef VP6_DECODER_H
#define VP6_DECODER_H

struct PB_INSTANCE;

#ifdef __cplusplus
extern "C" {
#endif

void VP6_VPDeInitLibrary(void);
int VP6_StopDecoder(struct PB_INSTANCE **pbi);

#ifdef __cplusplus
}
#endif

#endif
