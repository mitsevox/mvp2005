#ifndef UNK_8016FF40_H
#define UNK_8016FF40_H

// A node in the shared list of text records.
class cTextRecordNode
{
public:
    virtual ~cTextRecordNode();
    void SetText(const unsigned short* text);
    static void DeleteAll();
    static cTextRecordNode* GetAt(unsigned int index);
    static unsigned int Count();
    void AppendToList();

private:
    cTextRecordNode* mNext;
    unsigned short* mText;
    unsigned char mUnk08[4]; // The incoming word's purpose is unresolved.
};

// Holds its own text and may refer to the shared record list.
class cTextRecordSource
{
public:
    virtual ~cTextRecordSource();
    virtual void ReleaseText();
    void SetText(const unsigned short* text);
    void SetRecords(cTextRecordNode* records);
    unsigned int CountRecords();
    cTextRecordNode* GetRecord(unsigned int index);

private:
    unsigned char mUnk00[0xC]; // The three leading words are unresolved.
    unsigned short* mText;
    cTextRecordNode* mRecords;
};

#endif
