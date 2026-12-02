// Both SN maps place this approximation in sndi_cos.o.

// Approximates cosine for an angle in radians using terms through the twelfth power.
float SNDI_cos(float angle) {
    const float turn = 6.2831855f;
    while (angle > turn) {
        angle -= turn;
    }

    float x2 = angle * angle;
    float x4 = x2 * x2;
    float x6 = x2 * x4;
    float x8 = x4 * x4;
    float x10 = x2 * x8;
    float x12 = x6 * x6;
    return 1.0f - x2 / 2.0f + x4 / 24.0f - x6 / 720.0f + x8 / 40320.0f - x10 / 3628800.0f + x12 * 0.0000000020876758f;
}
