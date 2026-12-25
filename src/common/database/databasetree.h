// databasetree.h: the players' statistics of earlier seasons (databasetree.cpp).
#ifndef DATABASE_TREE_H
#define DATABASE_TREE_H

#include "common/database/databaserows.h"
#include "realcore/realmem.h"

class DatabaseBufferTransfer;

// What an attachment holds: a player's year of batting or of pitching with one club.
enum { ATTACHMENT_BATTING = 1, ATTACHMENT_PITCHING = 2 };

// Native pool slots link a packed lookup key to a three-word payload.
struct DatabaseTreeAttachment
{
    void Release();

    DatabaseTreeAttachment* mNext;
    unsigned int mKey : 16;
    unsigned int mByteKey : 8;
    unsigned int mKind : 2;
    unsigned int mUnknownState : 2; // Two bits reset when claiming a pool slot.
    unsigned int : 3; // These bits have no established role.
    unsigned int mInUse : 1;
    DatabaseTreeAttachmentPayload mPayload;
};

// The two colours of the nodes. No path from the root has two red nodes in a row.
enum { NODE_BLACK, NODE_RED };

// The native tree uses fixed 24-byte nodes with a separate attachment chain.
struct DatabaseTreeNode
{
    ~DatabaseTreeNode();
    DatabaseTreeAttachment* FindAttachment(int key, int byteKey, int kind) const;
    void ClearAttachments();
    void AppendAttachment(DatabaseTreeAttachment* attachment);
    // The pointer to a child, so that one function can turn the tree both ways.
    DatabaseTreeNode*& LeftLink() { return mLeft; }
    DatabaseTreeNode*& RightLink() { return mRight; }

    DatabaseTreeNode* mParent;
    DatabaseTreeNode* mLeft;
    DatabaseTreeNode* mRight;
    unsigned int mColor : 31;
    unsigned int mInUse : 1;
    int mKey;
    DatabaseTreeAttachment* mAttachments;
};

typedef DatabaseTreeNode*& (DatabaseTreeNode::*DatabaseTreeLink)();

// The native tree constructor initializes the search roots and the inline node pool.
class DatabaseNodeTree
{
public:
    DatabaseNodeTree();
    virtual ~DatabaseNodeTree();
    void AddAttachment(int key, int attachmentKey, int byteKey,
                       DatabaseTreeAttachment* attachment, unsigned int kind);
    DatabaseTreeNode* GetRoot() { return mRoot; }
    DatabaseTreeNode* FindNode(int key);
    void Erase(int key);
    void ReleaseNode(DatabaseTreeNode* node);
    void InsertAttachment(int key, DatabaseTreeAttachment* attachment);
    int ReadAttachment(int key, int attachmentKey, int teamID, DatabaseTreeAttachment* output, int kind);
    void WriteNodes(char*& cursor, DatabaseTreeNode* node, DatabaseBufferTransfer& transfer);
    void ResetStorage();
    void ReadNodes(char*& cursor, int count, DatabaseBufferTransfer& transfer);
    int CountSubtree(const DatabaseTreeNode* node) const;

private:
    DatabaseTreeNode* ClaimNode();
    void Rotate(DatabaseTreeNode* node, DatabaseTreeLink opposite, DatabaseTreeLink direction);
    void FixInsertionSide(DatabaseTreeNode*& node, DatabaseTreeLink inside, DatabaseTreeLink outside);
    void FixInsertion(DatabaseTreeNode*& node);
    void FixRemovalSide(DatabaseTreeNode*& node, DatabaseTreeLink farLink, DatabaseTreeLink nearLink);
    void FixRemoval(DatabaseTreeNode*& node);

    DatabaseTreeNode* mRoot;
    DatabaseTreeNode* mLastFound;
    DatabaseTreeNode mNodes[3750];
    unsigned int mNextNode;
};

// The manager allocates this owner for the tree and its shared attachment pool.
class DatabaseNodeTreeOwner
{
public:
    DatabaseNodeTreeOwner();
    virtual ~DatabaseNodeTreeOwner();
    int ReadAttachmentKind1(int key, int attachmentKey, int relatedKey, DatabaseTreeAttachmentPayload& output);
    int ReadAttachmentKind2(int key, int attachmentKey, int relatedKey, DatabaseTreeAttachmentPayload& output);
    void WriteAttachmentKind1(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void WriteAttachmentKind2(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void MergeAttachmentKind1(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    void MergeAttachmentKind2(int key, int attachmentKey, int relatedKey,
                              const DatabaseTreeAttachmentPayload& input);
    template <int kind>
    int SumAttachments(int key, int attachmentKey, int filter, DatabaseTreeAttachmentPayload& output);
    int SumAttachmentKind1(int key, int attachmentKey, int filter, DatabaseTreeAttachmentPayload& output);
    int SumAttachmentKind2(int key, int attachmentKey, int filter, DatabaseTreeAttachmentPayload& output);
    int CollectSortedAttachmentKeys(int key, unsigned short* output);
    int CollectRelatedKeys(int nodeKey, int attachmentKey, unsigned int* output);
    int CollectFilteredRelatedKeys(int nodeKey, int attachmentKey, int filter, unsigned int* output);
    void LoadTreeArchive();
    void EraseNode(int key);
    void ResetTree();
    void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

private:
    DatabaseNodeTree* mTree;
};

#endif
