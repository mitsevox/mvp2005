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
    int nodeCount = 0;
    int head = 0;
    int node = symbolCount - 1;
    int i;

    for (i = 0; i < symbolCount; ++i) {
        nodes[i].child.branch.isLeaf = 1;
        nodes[i].child.branch.index = i;
        if (frequencies[i] == 0) {
            frequencies[i] = 1;
        }
        nodes[i].frequency = frequencies[i];
        nodes[i].next = -1;
    }
    nodeCount = symbolCount;
    for (i = 1; i < symbolCount; ++i) {
        InsertHuffNode(nodes, i, &head);
    }
    while (nodes[head].next != -1) {
        int first = head;
        int second = nodes[head].next;
        int frequency = nodes[first].frequency + nodes[second].frequency;

        --node;
        tree[node].zero = nodes[first].child;
        tree[node].one = nodes[second].child;
        tree[node].probability = (nodes[first].frequency << 8) / frequency;
        nodes[nodeCount].child.branch.isLeaf = 0;
        nodes[nodeCount].child.branch.index = node;
        nodes[nodeCount].frequency = frequency;
        nodes[nodeCount].next = -1;
        head = nodes[second].next;
        InsertHuffNode(nodes, nodeCount, &head);
        ++nodeCount;
    }
}

// Cache the first six decisions, with the branch byte below the bit count.
void VP6_BuildHuffLookupTable(const HUFF_NODE *tree, unsigned short *lookup)
{
    int prefix;

    for (prefix = 0; prefix < 64; ++prefix) {
        HUFF_CHILD child;
        int length = 0;
        int bit = 6;

        child.branch.index = 0;
        child.branch.isLeaf = 0;
        do {
            ++length;
            --bit;
            if ((prefix >> bit) & 1) {
                child = tree[child.branch.index].one;
            } else {
                child = tree[child.branch.index].zero;
            }
        } while (!child.branch.isLeaf && bit > 0);
        lookup[prefix] = (length << 12) | child.packed;
    }
}

// Record each symbol's full path and its length for the coefficient decoder.
void VP6_CreateCodeArray(const HUFF_NODE *tree, int node, unsigned int *codes,
    unsigned char *lengths, unsigned int code, unsigned int length)
{
    if (tree[node].zero.branch.isLeaf) {
        codes[tree[node].zero.branch.index] = code << 1;
        lengths[tree[node].zero.branch.index] = length + 1;
    } else {
        VP6_CreateCodeArray(tree, tree[node].zero.branch.index, codes, lengths, code << 1, length + 1);
    }
    code <<= 1;
    if (tree[node].one.branch.isLeaf) {
        codes[tree[node].one.branch.index] = code + 1;
        lengths[tree[node].one.branch.index] = length + 1;
    } else {
        VP6_CreateCodeArray(tree, tree[node].one.branch.index, codes, lengths, code | 1, length + 1);
    }
}
