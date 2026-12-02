// Measure local contrast using every other pixel and row of the prediction block.
unsigned int Var16Point(const unsigned char *pixels, int pitch)
{
    unsigned int sum = 0;
    unsigned int sumOfSquares = 0;
    int row;
    for (row = 0; row < 4; ++row) {
        unsigned int a = pixels[0];
        unsigned int b = pixels[2];
        unsigned int c = pixels[4];
        unsigned int d = pixels[6];
        sum += a;
        sum += b;
        sum += c;
        sum += d;
        sumOfSquares += a * a;
        sumOfSquares += b * b;
        sumOfSquares += c * c;
        sumOfSquares += d * d;
        pixels += pitch * 2;
    }
    return (16 * sumOfSquares - sum * sum) >> 8;
}
