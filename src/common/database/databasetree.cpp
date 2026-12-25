// databasetree.cpp: the players' statistics of earlier seasons (hist.dat). A red-black tree keeps a node
// for each player, and each node has a chain with the years that player batted or pitched. The path and
// the names are ours (evidence.tsv).
#include "common/database/databasetree.h"
#include "common/database/databasetablemanager.h"
#include "realcore/realsystem/synctask.h"
#include "gamelib/gamelib.h"
#include "common/assetmanager/assetmanager.h"

extern "C" DatabaseTreeAttachment* ClaimDatabaseTreeAttachment();

// The years of all players, and the place where the search for a free one starts.
DatabaseTreeAttachment* gTreeAttachments = 0;
unsigned int gNextTreeAttachment = 0;
// The end of every branch: its links lead back to itself.
DatabaseTreeNode gEmptyTreeNode = { &gEmptyTreeNode, &gEmptyTreeNode, &gEmptyTreeNode };

// Finds the attachment that matches all three parts of the key.
DatabaseTreeAttachment* DatabaseTreeNode::FindAttachment(int key, int byteKey, int kind) const
{
    DatabaseTreeAttachment* attachment = mAttachments;
    while (attachment) {
        if (attachment->mKey == key && attachment->mByteKey == byteKey && attachment->mKind == kind)
            return attachment;
        attachment = attachment->mNext;
    }
    return 0;
}

// Counts the head and consecutive live links, then prunes the oldest to make room.
void DatabaseTreeNode::AppendAttachment(DatabaseTreeAttachment* attachment)
{
    if (mAttachments) {
        DatabaseTreeAttachment* tail = mAttachments;
        int count = 1;
        while (tail->mNext && tail->mNext->mInUse) {
            tail = tail->mNext;
            ++count;
        }
        while (count > 5) {
            DatabaseTreeAttachment* head = mAttachments;
            mAttachments = head->mNext;
            if (head == tail)
                tail = 0;
            --count;
            head->Release();
        }
        if (tail) {
            tail->mNext = attachment;
            attachment->mNext = 0;
        } else {
            mAttachments = attachment;
            attachment->mNext = 0;
        }
    } else {
        mAttachments = attachment;
    }
}

// Releases the attachments when the node slot itself is destroyed.
DatabaseTreeNode::~DatabaseTreeNode()
{
    ClearAttachments();
}

// Returns the entire attachment chain to the shared pool.
void DatabaseTreeNode::ClearAttachments()
{
    while (mAttachments) {
        DatabaseTreeAttachment* head = mAttachments;
        mAttachments = head->mNext;
        head->Release();
    }
}

// Scans the attachment pool once for a free slot, then resets the selected slot.
extern "C" DatabaseTreeAttachment* ClaimDatabaseTreeAttachment()
{
    unsigned int start = gNextTreeAttachment;
    while (gTreeAttachments[gNextTreeAttachment].mInUse) {
        if (++gNextTreeAttachment == 0x5000)
            gNextTreeAttachment = 0;
        if (gNextTreeAttachment == start)
            break;
    }
    gTreeAttachments[gNextTreeAttachment].mInUse = 1;
    gTreeAttachments[gNextTreeAttachment].mNext = 0;
    DatabaseTreeAttachment* attachment = &gTreeAttachments[gNextTreeAttachment];
    attachment->mByteKey = 0xff;
    attachment->mKey = 0;
    gTreeAttachments[gNextTreeAttachment].mKind = 0;
    gTreeAttachments[gNextTreeAttachment].mUnknownState = 0;
    return &gTreeAttachments[gNextTreeAttachment];
}

// Makes this attachment slot available for reuse.
void DatabaseTreeAttachment::Release()
{
    mInUse = 0;
}

// Starts the tree at its shared sentinel and initializes both slot pools.
DatabaseNodeTree::DatabaseNodeTree()
{
    mLastFound = mRoot = &gEmptyTreeNode;
    mNextNode = 0;
    ResetStorage();
}

// Erases the remaining nodes before member destruction releases the inline slots.
DatabaseNodeTree::~DatabaseNodeTree()
{
    while (mRoot != &gEmptyTreeNode)
        Erase(mRoot->mKey);
}

// Claims and resets a free node, reusing the initial slot if the pool is full.
DatabaseTreeNode* DatabaseNodeTree::ClaimNode()
{
    unsigned int start = mNextNode;
    for (;;) {
        unsigned int index = mNextNode;
        if (!mNodes[index].mInUse)
            break;
        mNextNode = index + 1;
        if (mNextNode == 3750)
            mNextNode = 0;
        if (mNextNode == start)
            break;
    }
    mNodes[mNextNode].mInUse = 1;
    mNodes[mNextNode].mParent = 0;
    mNodes[mNextNode].mLeft = 0;
    mNodes[mNextNode].mRight = 0;
    mNodes[mNextNode].mAttachments = 0;
    return &mNodes[mNextNode];
}

// Releases a node's attachments before marking the node slot free.
void DatabaseNodeTree::ReleaseNode(DatabaseTreeNode* node)
{
    node->ClearAttachments();
    node->mInUse = 0;
}

// Clears both pools and restores the empty-tree sentinel.
void DatabaseNodeTree::ResetStorage()
{
    memset(gTreeAttachments, 0, sizeof(*gTreeAttachments) * 0x5000);
    gNextTreeAttachment = 0;
    memset(mNodes, 0, sizeof(mNodes));
    mNextNode = 0;
    mLastFound = mRoot = &gEmptyTreeNode;
}

// Rotates a subtree and reconnects it to its parent or the tree root.
void DatabaseNodeTree::Rotate(DatabaseTreeNode* node, DatabaseTreeLink opposite, DatabaseTreeLink direction)
{
    DatabaseTreeNode* child = (node->*direction)();
    (node->*direction)() = (child->*opposite)();
    if ((child->*opposite)() != &gEmptyTreeNode)
        (child->*opposite)()->mParent = node;

    if (child != &gEmptyTreeNode)
        child->mParent = node->mParent;
    if (node->mParent != &gEmptyTreeNode) {
        DatabaseTreeNode** parentLink;
        if (node == (node->mParent->*opposite)())
            parentLink = &(node->mParent->*opposite)();
        else
            parentLink = &(node->mParent->*direction)();
        *parentLink = child;
    } else {
        mRoot = child;
    }

    (child->*opposite)() = node;
    if (node != &gEmptyTreeNode)
        node->mParent = child;
}

// Recolors or rotates the inserted node and its ancestors for the selected side.
void DatabaseNodeTree::FixInsertionSide(DatabaseTreeNode*& node, DatabaseTreeLink inside, DatabaseTreeLink outside)
{
    DatabaseTreeNode* uncle = (node->mParent->mParent->*outside)();
    if (uncle->mColor == NODE_RED) {
        node->mParent->mColor = NODE_BLACK;
        uncle->mColor = NODE_BLACK;
        node->mParent->mParent->mColor = NODE_RED;
        node = node->mParent->mParent;
    } else {
        if (node == (node->mParent->*outside)()) {
            node = node->mParent;
            Rotate(node, inside, outside);
        }
        node->mParent->mColor = NODE_BLACK;
        node->mParent->mParent->mColor = NODE_RED;
        Rotate(node->mParent->mParent, outside, inside);
    }
}

// Repairs the red-black tree after insertion and leaves the root black.
void DatabaseNodeTree::FixInsertion(DatabaseTreeNode*& node)
{
    while (node != mRoot && node->mParent->mColor == NODE_RED) {
        if (node->mParent == node->mParent->mParent->mLeft)
            FixInsertionSide(node, &DatabaseTreeNode::LeftLink, &DatabaseTreeNode::RightLink);
        else
            FixInsertionSide(node, &DatabaseTreeNode::RightLink, &DatabaseTreeNode::LeftLink);
    }
    mRoot->mColor = NODE_BLACK;
}

// Gives an attachment to the node of a key. A new key gets a red node first, as a leaf.
void DatabaseNodeTree::InsertAttachment(int key, DatabaseTreeAttachment* attachment)
{
    DatabaseTreeNode* parent = &gEmptyTreeNode;
    DatabaseTreeNode* place = mRoot;
    DatabaseTreeNode* node = &gEmptyTreeNode;
    if (mLastFound->mKey == key) {
        node = place = mLastFound;
    } else {
        while (place != &gEmptyTreeNode) {
            if (key == place->mKey) {
                node = place;
                break;
            }
            parent = place;
            place = key < place->mKey ? place->mLeft : place->mRight;
        }
        if (node == &gEmptyTreeNode) {
            node = ClaimNode();
            node->mParent = parent;
            node->mLeft = &gEmptyTreeNode;
            node->mRight = &gEmptyTreeNode;
            node->mColor = NODE_RED;
            node->mKey = key;
            node->mAttachments = 0;
        }
    }
    node->AppendAttachment(attachment);
    if (node != place) {
        if (parent != &gEmptyTreeNode) {
            DatabaseTreeNode*& link = key < parent->mKey ? parent->mLeft : parent->mRight;
            link = node;
        } else {
            mRoot = node;
        }
        FixInsertion(node);
    }
    mLastFound = node;
}

// Recolors or rotates around the removed node's replacement and its sibling.
void DatabaseNodeTree::FixRemovalSide(DatabaseTreeNode*& node, DatabaseTreeLink farLink, DatabaseTreeLink nearLink)
{
    DatabaseTreeNode* sibling = (node->mParent->*farLink)();
    if (sibling->mColor == NODE_RED) {
        sibling->mColor = NODE_BLACK;
        node->mParent->mColor = NODE_RED;
        Rotate(node->mParent, nearLink, farLink);
        sibling = (node->mParent->*farLink)();
    }

    if ((sibling->*nearLink)()->mColor == NODE_BLACK && (sibling->*farLink)()->mColor == NODE_BLACK) {
        sibling->mColor = NODE_RED;
        node = node->mParent;
    } else {
        if ((sibling->*farLink)()->mColor == NODE_BLACK) {
            sibling->mLeft->mColor = NODE_BLACK;
            sibling->mColor = NODE_RED;
            Rotate(sibling, farLink, nearLink);
            sibling = (node->mParent->*farLink)();
        }
        sibling->mColor = node->mParent->mColor;
        node->mParent->mColor = NODE_BLACK;
        (sibling->*farLink)()->mColor = NODE_BLACK;
        Rotate(node->mParent, nearLink, farLink);
        node = mRoot;
    }
}

// Repairs the red-black tree after removal and blackens the final node.
void DatabaseNodeTree::FixRemoval(DatabaseTreeNode*& node)
{
    while (node != mRoot && node->mColor == NODE_BLACK) {
        if (node == node->mParent->mLeft)
            FixRemovalSide(node, &DatabaseTreeNode::RightLink, &DatabaseTreeNode::LeftLink);
        else
            FixRemovalSide(node, &DatabaseTreeNode::LeftLink, &DatabaseTreeNode::RightLink);
    }
    node->mColor = NODE_BLACK;
}

// Erases a key and copies its successor's key and attachments if both children exist.
void DatabaseNodeTree::Erase(int key)
{
    DatabaseTreeNode* entry = FindNode(key);
    if (entry == &gEmptyTreeNode)
        return;

    DatabaseTreeNode* replacement;
    if (entry->mLeft == &gEmptyTreeNode || entry->mRight == &gEmptyTreeNode) {
        replacement = entry;
    } else {
        replacement = entry->mRight;
        while (replacement->mLeft != &gEmptyTreeNode)
            replacement = replacement->mLeft;
    }

    DatabaseTreeNode* child;
    if (replacement->mLeft != &gEmptyTreeNode)
        child = replacement->mLeft;
    else
        child = replacement->mRight;

    child->mParent = replacement->mParent;
    if (replacement->mParent != &gEmptyTreeNode) {
        DatabaseTreeNode** parentLink = &replacement->mParent->mRight;
        if (replacement == replacement->mParent->mLeft)
            parentLink = &replacement->mParent->mLeft;
        *parentLink = child;
    } else {
        mRoot = child;
    }

    if (replacement != entry) {
        entry->mKey = replacement->mKey;
        entry->ClearAttachments();
        for (DatabaseTreeAttachment* attachment = replacement->mAttachments;
             attachment; attachment = attachment->mNext) {
            DatabaseTreeAttachment* copy = ClaimDatabaseTreeAttachment();
            *copy = *attachment;
            copy->mNext = 0;
            entry->AppendAttachment(copy);
        }
    }

    if (replacement->mColor == NODE_BLACK)
        FixRemoval(child);
    if (replacement == mLastFound)
        mLastFound = &gEmptyTreeNode;
    if (replacement != &gEmptyTreeNode)
        ReleaseNode(replacement);
}

// Uses the last successful lookup before traversing the ordered keys.
DatabaseTreeNode* DatabaseNodeTree::FindNode(int key)
{
    if (key == mLastFound->mKey)
        return mLastFound;

    DatabaseTreeNode* node = mRoot;
    while (node != &gEmptyTreeNode) {
        if (key == node->mKey) {
            mLastFound = node;
            break;
        }
        if (key < node->mKey)
            node = node->mLeft;
        else
            node = node->mRight;
    }
    return node;
}

// Counts actual nodes below this root, skipping the shared sentinel.
int DatabaseNodeTree::CountSubtree(const DatabaseTreeNode* node) const
{
    int count = 0;
    if (node->mLeft != &gEmptyTreeNode)
        count = CountSubtree(node->mLeft);
    if (node != &gEmptyTreeNode)
        ++count;
    if (node->mRight != &gEmptyTreeNode)
        count += CountSubtree(node->mRight);
    return count;
}

// Writes keys in tree order, each followed by its attachment count and records.
void DatabaseNodeTree::WriteNodes(char*& cursor, DatabaseTreeNode* node, DatabaseBufferTransfer& transfer)
{
    if (node->mLeft != &gEmptyTreeNode)
        WriteNodes(cursor, node->mLeft, transfer);

    if (node != &gEmptyTreeNode) {
        unsigned char count = 0;
        DatabaseTreeAttachment* attachment = node->mAttachments;
        while (attachment) {
            ++count;
            attachment = attachment->mNext;
        }

        attachment = node->mAttachments;
        transfer.TransferBytes(cursor, &node->mKey, sizeof(node->mKey));
        transfer.TransferBytes(cursor, &count, sizeof(count));
        while (attachment) {
            transfer.TransferBytes(cursor, attachment, sizeof(*attachment));
            attachment = attachment->mNext;
        }
    }

    if (node->mRight != &gEmptyTreeNode)
        WriteNodes(cursor, node->mRight, transfer);
}

// Reads each stored node key and its attachment records.
void DatabaseNodeTree::ReadNodes(char*& cursor, int count, DatabaseBufferTransfer& transfer)
{
    for (int i = 0; i < count; ++i) {
        SYNCTASK_run(0);
        int key;
        transfer.TransferBytes(cursor, &key, sizeof(key));
        unsigned char attachmentCount;
        ReadDatabaseCursorBytes(lbl_8061930C, cursor, &attachmentCount, sizeof(attachmentCount));
        for (int j = 0; j < attachmentCount; ++j) {
            DatabaseTreeAttachment* entry = ClaimDatabaseTreeAttachment();
            transfer.TransferBytes(cursor, entry, sizeof(*entry));
            if (!transfer.GetSkipCopy()) {
                entry->mNext = 0;
                InsertAttachment(key, entry);
            }
        }
    }
}

// Sets the lookup fields on an attachment before inserting it under the tree key.
void DatabaseNodeTree::AddAttachment(int key, int attachmentKey, int byteKey,
                                    DatabaseTreeAttachment* attachment, unsigned int kind)
{
    attachment->mKey = attachmentKey;
    attachment->mByteKey = byteKey;
    attachment->mNext = 0;
    attachment->mKind = kind;
    InsertAttachment(key, attachment);
}

// Replaces the first attachment kind, allocating a link when needed.
void DatabaseNodeTreeOwner::WriteAttachmentKind1(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1]) {
        int byteKey = lbl_8061930C->GetTeamRow(relatedKey);
        DatabaseTreeNode* node = mTree->FindNode(key);
        DatabaseTreeAttachment* attachment =
            node ? node->FindAttachment(attachmentKey, byteKey, ATTACHMENT_BATTING) : 0;
        if (!attachment) {
            attachment = ClaimDatabaseTreeAttachment();
            mTree->AddAttachment(key, attachmentKey, byteKey, attachment, ATTACHMENT_BATTING);
        }
        attachment->mPayload = input;
    }
}

// Replaces the second attachment kind, allocating a link when needed.
void DatabaseNodeTreeOwner::WriteAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1]) {
        int byteKey = lbl_8061930C->GetTeamRow(relatedKey);
        DatabaseTreeNode* node = mTree->FindNode(key);
        DatabaseTreeAttachment* attachment =
            node ? node->FindAttachment(attachmentKey, byteKey, ATTACHMENT_PITCHING) : 0;
        if (!attachment) {
            attachment = ClaimDatabaseTreeAttachment();
            mTree->AddAttachment(key, attachmentKey, byteKey, attachment, ATTACHMENT_PITCHING);
        }
        attachment->mPayload = input;
    }
}

// Adds a game's batting to a player's year with one club, or starts the year with it.
void DatabaseNodeTreeOwner::MergeAttachmentKind1(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1] || input.mWords[2]) {
        DatabaseTreeAttachmentPayload before;
        if (ReadAttachmentKind1(key, attachmentKey, relatedKey, before)) {
            DatabaseTreeAttachmentPayload total;
            total.mBatting.mAtBats = before.mBatting.mAtBats + input.mBatting.mAtBats;
            total.mBatting.mGames = before.mBatting.mGames + input.mBatting.mGames;
            total.mBatting.mSteals = before.mBatting.mSteals + input.mBatting.mSteals;
            total.mBatting.mCaughtStealing =
                before.mBatting.mCaughtStealing + input.mBatting.mCaughtStealing;
            total.mBatting.mHits = before.mBatting.mHits + input.mBatting.mHits;
            total.mBatting.mRunsBattedIn =
                before.mBatting.mRunsBattedIn + input.mBatting.mRunsBattedIn;
            total.mBatting.mRuns = before.mBatting.mRuns + input.mBatting.mRuns;
            total.mBatting.mHomeRuns = before.mBatting.mHomeRuns + input.mBatting.mHomeRuns;
            total.mBatting.mTotalBases = before.mBatting.mTotalBases + input.mBatting.mTotalBases;
            total.mBatting.mStrikeouts = before.mBatting.mStrikeouts + input.mBatting.mStrikeouts;
            total.mBatting.mWalks = before.mBatting.mWalks + input.mBatting.mWalks;
            total.mBatting.mSacrificeFlies =
                before.mBatting.mSacrificeFlies + input.mBatting.mSacrificeFlies;
            WriteAttachmentKind1(key, attachmentKey, relatedKey, total);
        } else {
            WriteAttachmentKind1(key, attachmentKey, relatedKey, input);
        }
    }
}

// Adds a game's pitching to a player's year with one club, or starts the year with it. Blown saves,
// home runs and starts are left out of the sum, so those three get whatever the stack held.
void DatabaseNodeTreeOwner::MergeAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                                 const DatabaseTreeAttachmentPayload& input)
{
    if (input.mWords[0] || input.mWords[1] || input.mWords[2]) {
        DatabaseTreeAttachmentPayload before;
        if (ReadAttachmentKind2(key, attachmentKey, relatedKey, before)) {
            DatabaseTreeAttachmentPayload total;
            unsigned int outs = before.mPitching.mOuts + input.mPitching.mOuts;
            total.mPitching.mEarnedRuns = before.mPitching.mEarnedRuns + input.mPitching.mEarnedRuns;
            total.mPitching.mWalks = before.mPitching.mWalks + input.mPitching.mWalks;
            total.mPitching.mInnings =
                before.mPitching.mInnings + input.mPitching.mInnings + outs / 3;
            total.mPitching.mOuts = outs % 3;
            total.mPitching.mStrikeouts = before.mPitching.mStrikeouts + input.mPitching.mStrikeouts;
            total.mPitching.mGames = before.mPitching.mGames + input.mPitching.mGames;
            total.mPitching.mWins = before.mPitching.mWins + input.mPitching.mWins;
            total.mPitching.mLosses = before.mPitching.mLosses + input.mPitching.mLosses;
            total.mPitching.mSaves = before.mPitching.mSaves + input.mPitching.mSaves;
            WriteAttachmentKind2(key, attachmentKey, relatedKey, total);
        } else {
            WriteAttachmentKind2(key, attachmentKey, relatedKey, input);
        }
    }
}

// Finds what one key has of a kind with a team. Copies it and gives 1, or clears the copy and gives 0.
int DatabaseNodeTree::ReadAttachment(int key, int attachmentKey, int teamID, DatabaseTreeAttachment* output,
                                     int kind)
{
    do {
        DatabaseTreeNode* node = FindNode(key);
        if (node == &gEmptyTreeNode)
            break;
        DatabaseTreeAttachment* attachment =
            node->FindAttachment(attachmentKey, (unsigned char)lbl_8061930C->GetTeamRow(teamID), kind);
        if (!attachment)
            break;
        *output = *attachment;
        return 1;
    } while (0);
    memset(output, 0, sizeof(*output));
    return 0;
}

// Copies the payload of the attachment tagged kind one.
int DatabaseNodeTreeOwner::ReadAttachmentKind1(int key, int attachmentKey, int relatedKey,
                                              DatabaseTreeAttachmentPayload& output)
{
    DatabaseTreeAttachment attachment;
    int found = mTree->ReadAttachment(key, attachmentKey, relatedKey, &attachment, ATTACHMENT_BATTING);
    output = attachment.mPayload;
    return found;
}

// Copies the payload of the attachment tagged kind two.
int DatabaseNodeTreeOwner::ReadAttachmentKind2(int key, int attachmentKey, int relatedKey,
                                              DatabaseTreeAttachmentPayload& output)
{
    DatabaseTreeAttachment attachment;
    int found = mTree->ReadAttachment(key, attachmentKey, relatedKey, &attachment, ATTACHMENT_PITCHING);
    output = attachment.mPayload;
    return found;
}

// Clears entries whose related lookup field differs from the filter.
int DatabaseNodeTreeOwner::CollectFilteredRelatedKeys(int nodeKey, int attachmentKey, int filter,
                                                      unsigned int* output)
{
    int count = CollectRelatedKeys(nodeKey, attachmentKey, output);
    for (int i = 0; i < count; ++i) {
        if (output[i] && filter != lbl_8061930C->GetTeamLevel(output[i]))
            output[i] = 0;
    }
    return count;
}

// Adds up what a player did in a year with the clubs of one level. The totals of a year are added a
// whole word at a time, so none of them may run over into the next. 1 when there was any.
template <int kind>
int DatabaseNodeTreeOwner::SumAttachments(int key, int attachmentKey, int filter,
                                          DatabaseTreeAttachmentPayload& output)
{
    unsigned int relatedKeys[128];
    memset(&output, 0, sizeof(output));
    bool found = false;
    int count = CollectFilteredRelatedKeys(key, attachmentKey, filter, relatedKeys);
    for (int i = 0; i < count; ++i) {
        DatabaseTreeAttachmentPayload year;
        memset(&year, 0, sizeof(year));
        if (relatedKeys[i]) {
            if (kind == ATTACHMENT_BATTING)
                ReadAttachmentKind1(key, attachmentKey, relatedKeys[i], year);
            else
                ReadAttachmentKind2(key, attachmentKey, relatedKeys[i], year);
            output.mWords[0] += year.mWords[0];
            output.mWords[1] += year.mWords[1];
            output.mWords[2] += year.mWords[2];
            found |= true;
        }
    }
    return found;
}

// Returns the combined first-kind payload for the selected related keys.
int DatabaseNodeTreeOwner::SumAttachmentKind1(int key, int attachmentKey, int filter,
                                              DatabaseTreeAttachmentPayload& output)
{
    return SumAttachments<ATTACHMENT_BATTING>(key, attachmentKey, filter, output);
}

// Returns the combined second-kind payload for the selected related keys.
int DatabaseNodeTreeOwner::SumAttachmentKind2(int key, int attachmentKey, int filter,
                                              DatabaseTreeAttachmentPayload& output)
{
    return SumAttachments<ATTACHMENT_PITCHING>(key, attachmentKey, filter, output);
}

// Collects distinct related keys from attachments with the requested key.
int DatabaseNodeTreeOwner::CollectRelatedKeys(int nodeKey, int attachmentKey, unsigned int* output)
{
    DatabaseTreeNode* node = mTree->FindNode(nodeKey);
    if (node == &gEmptyTreeNode)
        return 0;

    bool ownsOutput = output == 0;
    if (ownsOutput)
        output = new ((cMemHeap*)0) unsigned int[128];
    DatabaseTreeAttachment* attachment = node->mAttachments;
    int count = 0;
    if (attachment) {
        unsigned int* next = output;
        do {
            if (attachment->mKey == attachmentKey) {
                unsigned int key = lbl_8061930C->FindLookupKeyBySecondValue(attachment->mByteKey);
                bool found = false;
                for (int i = count - 1; i >= 0; --i) {
                    if (output[i] == key) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    *next++ = key;
                    ++count;
                }
            }
            attachment = attachment->mNext;
        } while (attachment);
    }
    if (ownsOutput && output)
        ::operator delete(output);
    return count;
}

// Orders attachment keys for the signed short sort.
extern "C" int CompareDatabaseTreeAttachmentKeys(const void* first, const void* second)
{
    short firstKey = *static_cast<const short*>(first);
    short secondKey = *static_cast<const short*>(second);
    if (firstKey > secondKey)
        return 1;
    if (firstKey < secondKey)
        return -1;
    return 0;
}

// Collects each attachment key once, then sorts the result.
int DatabaseNodeTreeOwner::CollectSortedAttachmentKeys(int key, unsigned short* output)
{
    DatabaseTreeNode* node = mTree->FindNode(key);
    if (node == &gEmptyTreeNode)
        return 0;
    bool ownsOutput = output == 0;
    if (ownsOutput)
        output = new ((cMemHeap*)0) unsigned short[30];
    DatabaseTreeAttachment* attachment = node->mAttachments;
    int count = 0;
    if (attachment) {
        unsigned short* next = output;
        do {
            bool found = false;
            for (int i = count - 1; i >= 0; --i) {
                if (output[i] == attachment->mKey) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                *next++ = attachment->mKey;
                ++count;
            }
            attachment = attachment->mNext;
        } while (attachment);
    }
    qsort(output, count, sizeof(*output), CompareDatabaseTreeAttachmentKeys);
    if (ownsOutput && output)
        ::operator delete(output);
    return count;
}

// Allocates the attachment pool and constructs the tree that uses it.
DatabaseNodeTreeOwner::DatabaseNodeTreeOwner()
{
    gTreeAttachments = static_cast<DatabaseTreeAttachment*>(
        ::operator new[](0x5000 * sizeof(DatabaseTreeAttachment), 0));
    mTree = new ((cMemHeap*)0) DatabaseNodeTree;
}

// Tears down the tree before releasing its shared attachment pool.
DatabaseNodeTreeOwner::~DatabaseNodeTreeOwner()
{
    if (mTree) {
        delete mTree;
        mTree = 0;
    }
    if (gTreeAttachments) {
        ::operator delete(gTreeAttachments);
        gTreeAttachments = 0;
    }
}

// Erases the indexed node for this key from the owned tree.
void DatabaseNodeTreeOwner::EraseNode(int key)
{
    mTree->Erase(key);
}

// Writes the occupied node count before the tree, or reads and rebuilds the tree.
void DatabaseNodeTreeOwner::Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
{
    if (transfer.GetMode() == 1) {
        int count = mTree->CountSubtree(mTree->GetRoot());
        transfer.TransferBytes(cursor, &count, sizeof(count));
        mTree->WriteNodes(cursor, mTree->GetRoot(), transfer);
    } else {
        if (!transfer.GetSkipCopy())
            ResetTree();
        int count = 0;
        ReadDatabaseCursorBytes(lbl_8061930C, cursor, &count, sizeof(count));
        mTree->ReadNodes(cursor, count, transfer);
    }
}

// Resets the owned tree and its shared attachment pool.
void DatabaseNodeTreeOwner::ResetTree()
{
    mTree->ResetStorage();
}

// Rebuilds the tree from its archived records and releases the input buffer.
void DatabaseNodeTreeOwner::LoadTreeArchive()
{
    char* buffer = static_cast<char*>(LoadResource("database\\hist.dat", 0x100, 4, 0));
    char* cursor = buffer;
    DatabaseBufferReader reader;
    Transfer(cursor, reader);
    ReleaseResourceArchiveBuffer(buffer, 4);
}
