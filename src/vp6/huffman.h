#ifndef VP6_HUFFMAN_H
#define VP6_HUFFMAN_H

// A tree branch identifies either another node or a decoded symbol.
// The lookup tables keep the same two fields as one packed byte.
typedef union {
    struct {
        unsigned int index : 7;
        unsigned int isLeaf : 1;
    } branch;
    unsigned int packed : 8;
} HUFF_CHILD;

// How the decoder reads an entry of a lookup table, which is built as a plain 16-bit word: how many bits the
// code takes, then the same two fields as a branch.
typedef struct {
    unsigned short length : 4;
    unsigned short unused : 6;
    unsigned short index : 5;
    unsigned short isLeaf : 1;
} HUFF_LOOKUP_ENTRY;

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
