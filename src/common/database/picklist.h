// picklist.h: a list of values with one of them picked, as a screen steps through teams or
// players. The code is pooled (0x80353BDC to 0x80354FD0). The path and every name here are ours
// (evidence.tsv).
#ifndef PICKLIST_H
#define PICKLIST_H

#include "realcore/realmem.h"

class DatabaseBufferTransfer;

// The list, on storage that its derived class owns. The functions that move the pick return the
// value it moved to.
template <class T>
class cPickListBase {
public:
    cPickListBase(T* values, unsigned int capacity) : mValues(values), mCapacity(capacity) { Clear(); }

    virtual T First();
    virtual T Last();
    virtual T Get();
    virtual bool IsFirst();
    virtual bool IsLast();
    virtual T Unk30();
    virtual T Unk38();
    virtual bool IsPicked(T value);
    virtual void StepBack();
    virtual void Step();
    virtual unsigned int GetPosition();
    virtual void SetPosition(unsigned int position);
    // The place of a value in the list, or -1.
    virtual int Find(T value);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void Clear()
    {
        MEM_clear(mValues, mCapacity * sizeof(T));
        mCount = 0;
        mPosition = 0;
    }

protected:
    T* mValues;             // 0x0
    unsigned int mCount;    // 0x4
    unsigned int mCapacity; // 0x8
    unsigned int mPosition; // 0xC the value picked
};

// The list that the database and the menus hold.
template <class T>
class cPickList : public cPickListBase<T> {
public:
    cPickList(T* values, unsigned int capacity) : cPickListBase<T>(values, capacity) { Clear(); }

    virtual T First();
    virtual T Get();
    virtual ~cPickList() {}

    void Clear()
    {
        cPickListBase<T>::Clear();
        mUnk14 = 0;
    }

protected:
    int mUnk14; // 0x14
};

// The same list with room for N values of its own.
template <class T, int N>
class cPickListOf : public cPickList<T> {
public:
    cPickListOf() : cPickList<T>(mStorage, N) {}
    virtual ~cPickListOf() {}

protected:
    T mStorage[N]; // 0x18
};

#endif
