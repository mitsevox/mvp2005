#define PROBABILITY(a, b) (((a) * (b)) >> 8)

// Convert the coefficient decisions into weights for the Huffman tree.
void BoolTreeToHuffCodes(const unsigned char *probability, int *frequency)
{
    unsigned int remaining, branch;

    frequency[11] = PROBABILITY((unsigned int)probability[0], probability[1]);
    frequency[0] = PROBABILITY((unsigned int)probability[0], 255 - probability[1]);
    remaining = 255 - probability[0];
    frequency[1] = PROBABILITY(remaining, probability[2]);
    remaining = PROBABILITY(remaining, 255 - probability[2]);
    branch = PROBABILITY(remaining, probability[3]);
    frequency[2] = PROBABILITY(branch, probability[4]);
    branch = PROBABILITY(branch, 255 - probability[4]);
    frequency[3] = PROBABILITY(branch, probability[5]);
    frequency[4] = PROBABILITY(branch, 255 - probability[5]);
    remaining = PROBABILITY(remaining, 255 - probability[3]);
    branch = PROBABILITY(remaining, probability[6]);
    frequency[5] = PROBABILITY(branch, probability[7]);
    frequency[6] = PROBABILITY(branch, 255 - probability[7]);
    remaining = PROBABILITY(remaining, 255 - probability[6]);
    branch = PROBABILITY(remaining, probability[8]);
    frequency[7] = PROBABILITY(branch, probability[9]);
    frequency[8] = PROBABILITY(branch, 255 - probability[9]);
    remaining = PROBABILITY(remaining, 255 - probability[8]);
    frequency[9] = PROBABILITY(remaining, probability[10]);
    frequency[10] = PROBABILITY(remaining, 255 - probability[10]);
}

// Convert the zero-run decisions into weights for the separate Huffman tree.
void ZerosBoolTreeToHuffCodes(const unsigned char *probability, int *frequency)
{
    unsigned int branch;

    branch = PROBABILITY((unsigned int)probability[0], probability[1]);
    frequency[0] = PROBABILITY(branch, probability[2]);
    frequency[1] = PROBABILITY(branch, 255 - probability[2]);
    branch = PROBABILITY((unsigned int)probability[0], 255 - probability[1]);
    frequency[2] = PROBABILITY(branch, probability[3]);
    frequency[3] = PROBABILITY(branch, 255 - probability[3]);
    branch = PROBABILITY(255U - probability[0], probability[4]);
    branch = PROBABILITY(branch, probability[5]);
    frequency[4] = PROBABILITY(branch, probability[6]);
    frequency[5] = PROBABILITY(branch, 255 - probability[6]);
    branch = PROBABILITY(255U - probability[0], probability[4]);
    branch = PROBABILITY(branch, 255 - probability[5]);
    frequency[6] = PROBABILITY(branch, probability[7]);
    frequency[7] = PROBABILITY(branch, 255 - probability[7]);
    branch = PROBABILITY(255U - probability[0], 255 - probability[4]);
    frequency[8] = branch;
}
