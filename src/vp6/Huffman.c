#include "huffman.h"

// Insert before the first branch at least as frequent, preserving the tie rule.
void InsertHuffNode(HUFF_LIST_NODE *nodes, int node, int *head)
{
    int current = *head;
    int previous = current;
    while (current != -1 && nodes[node].frequency > nodes[current].frequency) {
        previous = current;
        current = nodes[current].next;
    }
    if (current == *head) {
        *head = node;
        nodes[node].next = current;
    } else {
        nodes[previous].next = node;
        nodes[node].next = current;
    }
}

// Merge the two least frequent branches until only the root remains.
void VP6_BuildHuffTree(HUFF_NODE *tree, int *frequencies, int symbolCount)
{
    HUFF_LIST_NODE nodes[64];
    int head = 0;
    int freeNode;
    int node = symbolCount - 1;
    int i;

    for (i = 0; i < symbolCount; ++i) {
        nodes[i].child.isLeaf = 1;
        nodes[i].child.index = i;
        if (frequencies[i] == 0) {
            frequencies[i] = 1;
        }
        nodes[i].frequency = frequencies[i];
        nodes[i].next = -1;
    }
    for (i = 1; i < symbolCount; ++i) {
        InsertHuffNode(nodes, i, &head);
    }
    freeNode = symbolCount;
    while (nodes[head].next != -1) {
        int next = nodes[head].next;
        int frequency = nodes[head].frequency + nodes[next].frequency;
        --node;
        tree[node].zero = nodes[head].child;
        tree[node].one = nodes[next].child;
        tree[node].probability = (nodes[head].frequency << 8) / frequency;
        nodes[freeNode].child.isLeaf = 0;
        nodes[freeNode].child.index = node;
        nodes[freeNode].frequency = frequency;
        nodes[freeNode].next = -1;
        head = nodes[next].next;
        InsertHuffNode(nodes, freeNode, &head);
        ++freeNode;
    }
}

// Cache the first six decisions, with the branch byte below the bit count.
void VP6_BuildHuffLookupTable(const HUFF_NODE *tree, unsigned short *lookup)
{
    int prefix;
    for (prefix = 0; prefix < 64; ++prefix) {
        HUFF_CHILD child;
        int length = 0;
        int bit;
        child.index = 0;
        for (bit = 6; bit != 0; --bit) {
            int node = child.index;
            ++length;
            if ((prefix >> (bit - 1)) & 1) {
                child = tree[node].one;
            } else {
                child = tree[node].zero;
            }
            if (child.isLeaf) {
                break;
            }
        }
        lookup[prefix] = (length << 12) | (child.index << 1) | child.isLeaf;
    }
}

// Record each symbol's full path and its length for the coefficient decoder.
void VP6_CreateCodeArray(const HUFF_NODE *tree, int node, unsigned int *codes,
    unsigned char *lengths, unsigned int code, unsigned int length)
{
    if (tree[node].zero.isLeaf) {
        codes[tree[node].zero.index] = code << 1;
        lengths[tree[node].zero.index] = length + 1;
    } else {
        VP6_CreateCodeArray(tree, tree[node].zero.index, codes, lengths, code << 1, length + 1);
    }
    code <<= 1;
    if (tree[node].one.isLeaf) {
        codes[tree[node].one.index] = code + 1;
        lengths[tree[node].one.index] = length + 1;
    } else {
        VP6_CreateCodeArray(tree, tree[node].one.index, codes, lengths, code | 1, length + 1);
    }
}
