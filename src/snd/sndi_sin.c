// Both SN maps place this approximation in sndi_sin.o.

// Approximates sine for an angle in radians using terms through the thirteenth power.
float SNDI_sin(float angle) {
    const float turn = 6.2831855f;
    while (angle > turn) {
        angle -= turn;
    }

    float x2 = angle * angle;
    float x3 = x2 * angle;
    float x5 = x2 * x3;
    float x7 = x2 * x5;
    float x9 = x2 * x7;
    float x11 = x2 * x9;
    float x13 = x2 * x11;
    return angle - x3 / 6.0f + x5 * 0.00833333f - x7 / 5040.0f + x9 / 362880.0f - x11 / 39916800.0f + x13 * 0.00000000016059f;
}
