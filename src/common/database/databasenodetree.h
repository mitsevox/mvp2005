// databasenodetree.h: the numbers that a player had in each year with each club, in a tree with the
// player as the key. The path and the names are ours.
#ifndef COMMON_DATABASE_DATABASENODETREE_H
#define COMMON_DATABASE_DATABASENODETREE_H

#include "common/database/databaserows.h"

class DatabaseNodeTree;

// The manager allocates this owner for the tree and its shared attachment pool.
class DatabaseNodeTreeOwner
{
public:
    DatabaseNodeTreeOwner();
    virtual ~DatabaseNodeTreeOwner();
    int ReadAttachmentKind1(int key, int attachmentKey, int relatedKey,
                            DatabaseTreeAttachmentPayload& output);
    int ReadAttachmentKind2(int key, int attachmentKey, int relatedKey,
                            DatabaseTreeAttachmentPayload& output);
    void WriteAttachmentKind1(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void WriteAttachmentKind2(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void MergeAttachmentKind1(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void MergeAttachmentKind2(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    int SumAttachmentKind1(int key, int attachmentKey, int filter,
                           DatabaseTreeAttachmentPayload& output);
    int SumAttachmentKind2(int key, int attachmentKey, int filter,
                           DatabaseTreeAttachmentPayload& output);
    int CollectSortedAttachmentKeys(int key, unsigned short* output);
    int CollectRelatedKeys(int nodeKey, int attachmentKey, unsigned int* output);
    int CollectFilteredRelatedKeys(int nodeKey, int attachmentKey, int filter,
                                   unsigned int* output);
    void LoadTreeArchive();
    void EraseNode(int key);
    void ResetTree();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

private:
    DatabaseNodeTree* mTree;
};

#endif
