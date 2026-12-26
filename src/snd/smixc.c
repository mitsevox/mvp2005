// Adds the input to the destination at the supplied gain.
extern "C" void mixc(int count, const float *input, float *output, float gain) {
    for (int i = 0; i < count; ++i) {
        output[i] += input[i] * gain;
    }
}
