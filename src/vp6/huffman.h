#ifndef VP6_HUFFMAN_H
#define VP6_HUFFMAN_H

// A tree branch identifies either another node or a decoded symbol.
typedef struct {
    unsigned int index : 7;
    unsigned int isLeaf : 1;
} HUFF_CHILD;

// The bitstream probability belongs to the split between these two branches.
typedef struct {
    HUFF_CHILD zero;
    HUFF_CHILD one;
    unsigned char probability;
} HUFF_NODE;

// Working list of candidate branches, ordered by increasing frequency.
typedef struct {
    int next;
    int frequency;
    HUFF_CHILD child;
} HUFF_LIST_NODE;

void VP6_BuildHuffTree(HUFF_NODE *tree, int *frequencies, int symbolCount);
void VP6_BuildHuffLookupTable(const HUFF_NODE *tree, unsigned short *lookup);
void VP6_CreateCodeArray(const HUFF_NODE *tree, int node, unsigned int *codes,
    unsigned char *lengths, unsigned int code, unsigned int length);

#endif
