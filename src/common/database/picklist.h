// picklist.h: a list of values with one of them picked, as a screen steps through teams or
// players. The code is pooled (0x80353BDC to 0x80354FD0). The path and every name here are ours
// (evidence.tsv).
#ifndef PICKLIST_H
#define PICKLIST_H

#include "realcore/realmem.h"

#include <stdlib.h>

class DatabaseBufferTransfer;

// The list, on storage that its derived class owns. The functions that move the pick return the
// value it moved to.
template <class T>
class cPickListBase {
public:
    cPickListBase(T* values, unsigned int capacity) : mValues(values), mCapacity(capacity) { Clear(); }

    virtual T First()
    {
        mPosition = 0;
        return mValues[0];
    }
    virtual T Last();
    virtual T Get() { return mValues[mPosition]; }
    virtual bool IsFirst();
    virtual bool IsLast();
    virtual T Unk30();
    virtual T Unk38();
    virtual bool IsPicked(T value);
    virtual void StepBack();
    virtual void Step() { mPosition = (mPosition + 1) % mCount; }
    virtual unsigned int GetPosition() { return mPosition; }
    virtual void SetPosition(unsigned int position) { mPosition = position; }
    // The place of a value in the list, or -1.
    virtual int Find(T value);
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    void Clear()
    {
        MEM_clear(mValues, mCapacity * sizeof(T));
        mCount = 0;
        mPosition = 0;
    }

    unsigned int GetCount() const { return mCount; }
    T& operator[](unsigned int position) { return mValues[position]; }

    // Takes one value out and closes the gap. Returns the value.
    T RemoveAt(unsigned int position)
    {
        T value = (*this)[position];
        if (position < mCount) {
            for (unsigned int i = position; i < mCount; ++i)
                mValues[i] = mValues[i + 1];
            --mCount;
        }
        return value;
    }
    // The place of a value chosen at random.
    unsigned int PickPosition() const
    {
        if (mCount != 0)
            return rand() % mCount;
        return 0;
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

    virtual T First()
    {
        this->mPosition = 0;
        return this->mValues[0];
    }
    virtual T Get() { return this->mValues[this->mPosition]; }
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
