// feitemlist.h: the entries a text list or shape list steps through. The class and method names are
// ours (evidence.tsv).
#ifndef FEITEMLIST_H
#define FEITEMLIST_H

// How many entries a list has and which one shows. The list elements derive from it to keep the
// entries themselves. In progress: virtual functions named by their slot are not read yet.
class cFEItemList {
public:
    cFEItemList(bool wraps);

    // Step to the next or previous entry; at the end a list that wraps starts over.
    virtual bool Next();
    virtual bool Previous();
    virtual void Remove(int index) = 0;
    virtual void Unk020() = 0;
    virtual int GetIndex() { return mIndex; }
    virtual void SetIndex(int index);
    virtual void Unk038() = 0;
    virtual void Unk040() = 0;
    virtual void Unk048() = 0;
    virtual void Unk050() = 0;
    virtual int Unk058() = 0;
    virtual void Unk060() = 0;
    virtual int GetCount() { return mCount; }
    virtual void SetCount(int count) { mCount = count; }
    virtual void Clear();
    virtual void Unk080(bool value) { mUnkBit1 = value; }
    virtual void Unk088() = 0;
    virtual void Unk090() = 0;
    virtual bool Unk098() { return mUnkBit1; }
    virtual void Unk0A0(int value, bool value2);
    virtual int Unk0A8() { return Unk058(); }
    virtual void Unk0B0(bool value) = 0;

    void SetUnk0C(int value, bool value2); // 0x800D0074

private:
    int mIndex;
    int mCount;
    unsigned int mWraps : 1;
    unsigned int mUnkBit1 : 1;
    unsigned int mUnkBit2 : 1;
    unsigned int mUnkBit3 : 1;
    unsigned int mUnkBits : 28;
    int mUnk0C;
    int mUnk10[4];
    int mUnk20;
};

#endif
