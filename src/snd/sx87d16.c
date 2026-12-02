// The SN maps place the decoder in sx87d16.o. The adjoining splits remain provisional.

// Converts signed 16-bit PCM samples to the floating-point mixer representation.
extern "C" void decode16x87(int count, const short *input, float *output) {
    for (int i = 0; i < count; ++i) {
        output[i] = input[i];
    }
}
