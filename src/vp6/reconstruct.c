#define SATURATE_PIXEL(v) ((v) < 0 ? 0 : ((v) > 255 ? 255 : (unsigned char)(v)))

// Store an 8x8 reconstructed block in the frame's byte-valued range.
void SatUnsigned8(unsigned char *dest, const short *source, int destPitch, int srcPitch)
{
    int row;
    for (row = 0; row < 8; ++row) {
        dest[0] = SATURATE_PIXEL(source[0]);
        dest[1] = SATURATE_PIXEL(source[1]);
        dest[2] = SATURATE_PIXEL(source[2]);
        dest[3] = SATURATE_PIXEL(source[3]);
        dest[4] = SATURATE_PIXEL(source[4]);
        dest[5] = SATURATE_PIXEL(source[5]);
        dest[6] = SATURATE_PIXEL(source[6]);
        dest[7] = SATURATE_PIXEL(source[7]);
        source += srcPitch;
        dest += destPitch;
    }
}

// Add the residual to a predictor halfway between two reference blocks.
void ScalarReconInterHalfPixel2(short *block, unsigned char *dest, const unsigned char *first,
                               const unsigned char *second, const short *residue, int pitch)
{
    int row;
    short *recon = block;
    for (row = 0; row < 8; ++row) {
        recon[0] = ((first[0] + second[0]) >> 1) + residue[0];
        recon[1] = ((first[1] + second[1]) >> 1) + residue[1];
        recon[2] = ((first[2] + second[2]) >> 1) + residue[2];
        recon[3] = ((first[3] + second[3]) >> 1) + residue[3];
        recon[4] = ((first[4] + second[4]) >> 1) + residue[4];
        recon[5] = ((first[5] + second[5]) >> 1) + residue[5];
        recon[6] = ((first[6] + second[6]) >> 1) + residue[6];
        recon[7] = ((first[7] + second[7]) >> 1) + residue[7];
        first += pitch;
        second += pitch;
        residue += 8;
        recon += 8;
    }
    SatUnsigned8(dest, block, pitch, 8);
}
