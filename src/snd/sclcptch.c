// Both SN maps place this pitch conversion in sclcptch.o. The following split remains provisional.
extern unsigned char lbl_806262F4[256];

// Converts tuning in cents to the mixer's pitch multiplier with twelve fractional bits.
int iSNDdetunetolinear(int detune) {
    int factor = 4096;
    while (detune >= 1200) {
        detune -= 1200;
        factor <<= 1;
    }
    while (detune <= -1200) {
        detune += 1200;
        factor >>= 1;
    }
    int step = (detune * 13981) >> 16;
    if (step < -255) {
        step = -255;
    }
    if (step < 0) {
        factor = (factor * (256 + lbl_806262F4[256 + step])) >> 9;
    } else {
        factor = (factor * (256 + lbl_806262F4[step])) >> 8;
    }
    return factor;
}
