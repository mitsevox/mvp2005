#include "criticalpath.h"
#include "dframer.h"

// The optional mode-probability adjustment is signed and quantized in steps of four.
int VP6_decodeModeDiff(PB_INSTANCE *pbi)
{
    BOOL_CODER *br = &pbi->br;
    int sign;

    if (VP6_DecodeBool(br, 205) == 0) {
        return 0;
    }
    sign = -2 * VP6_DecodeBool128(br) + 1;
    if (VP6_DecodeBool(br, 171) == 0) {
        return (unsigned int)sign << (3 - VP6_DecodeBool(br, 83));
    }
    if (VP6_DecodeBool(br, 199) == 0) {
        if (VP6_DecodeBool(br, 140)) {
            return sign * 12;
        }
        if (VP6_DecodeBool(br, 125)) {
            return sign * 16;
        }
        if (VP6_DecodeBool(br, 104)) {
            return sign * 20;
        }
        return sign * 24;
    }
    return sign * VP6_bitread(br, 7) * 4;
}
