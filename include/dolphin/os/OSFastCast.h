#ifndef _DOLPHIN_OSFASTCAST_H_
#define _DOLPHIN_OSFASTCAST_H_

#ifdef __cplusplus
extern "C" {
#endif

/* The quantization registers fast float casts load and store through: u8, u16, s8 and s16. */
#ifndef __MWERKS__
static inline void OSInitFastCast(void) {
    asm("li      3, 0x0004\n"
        "oris    3, 3, 0x0004\n"
        "mtspr   914, 3\n"
        "li      3, 0x0005\n"
        "oris    3, 3, 0x0005\n"
        "mtspr   915, 3\n"
        "li      3, 0x0006\n"
        "oris    3, 3, 0x0006\n"
        "mtspr   916, 3\n"
        "li      3, 0x0007\n"
        "oris    3, 3, 0x0007\n"
        "mtspr   917, 3\n"
        : : : "r3");
}
#endif

#ifdef __cplusplus
}
#endif

#endif
