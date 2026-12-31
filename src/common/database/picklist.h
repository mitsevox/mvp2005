// picklist.h: a list of values with one of them picked. A club's batting order, bullpen and
// pitching staff are kept in such lists, and the league's players are ranked in one. The code is
// pooled (0x80353234 to 0x803551FC). The path and every name here are ours (evidence.tsv).
#ifndef PICKLIST_H
#define PICKLIST_H

#include "common/database/databaseindex.h"
#include "realcore/realmem.h"

#include <stdlib.h>
#include <string.h>

// Writes size bytes to a saved-game stream and moves the cursor past them.
inline void WriteCursorBytes(char*& cursor, const void* bytes, unsigned int size)
{
    memcpy(cursor, bytes, size);
    cursor += size;
}

// Reads size bytes from a saved-game stream and moves the cursor past them.
inline void ReadCursorBytes(char*& cursor, void* bytes, unsigned int size)
{
    memcpy(bytes, cursor, size);
    cursor += size;
}

// The list, on storage that its owner supplies. The pick goes round at either end, as the turn at
// bat does.
template <class T>
class cPickListBase {
public:
    cPickListBase(T* values, unsigned int capacity)
        : mValues(values), mCapacity(capacity)
    {
        Clear();
    }

    // Pick the first or the last value and return it.
    virtual T First()
    {
        mPosition = 0;
        return mValues[mPosition];
    }
    virtual T Last()
    {
        mPosition = mCount ? mCount - 1 : 0;
        return mValues[mPosition];
    }
    // The value picked.
    virtual T Get() { return mValues[mPosition]; }
    virtual int IsFirst() { return mPosition == 0; }
    virtual int IsLast()
    {
        return mCount ? mPosition == mCount - 1 : mPosition == 0;
    }
    // Step and StepBack under other names; what sets the two pairs apart is unknown.
    virtual void Unk30() { Step(); }
    virtual void Unk38() { StepBack(); }
    virtual int IsPicked(T value) { return Get() == value; }
    virtual void StepBack()
    {
        unsigned int last = mCount - 1;
        mPosition = (mPosition + last) % mCount;
    }
    virtual void Step() { mPosition = (mPosition + 1) % mCount; }
    virtual int GetPosition() { return mPosition; }
    virtual void SetPosition(unsigned int position) { mPosition = position; }
    // The place of a value in the list, or -1.
    virtual int Find(T value)
    {
        for (unsigned int i = 0; i < mCount; ++i) {
            if (mValues[i] == value)
                return i;
        }
        return -1;
    }
    // Saves the list to a saved game or loads it from one.
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer)
    {
        T item;
        if (transfer.GetMode() == 1) {
            WriteCursorBytes(cursor, &mCount, sizeof(mCount));
            WriteCursorBytes(cursor, &mPosition, sizeof(mPosition));
            for (unsigned int i = 0; i < mCount; ++i) {
                item = (*this)[i];
                transfer.TransferBytes(cursor, &item, sizeof(T));
            }
        } else {
            unsigned int count;
            unsigned int current;
            ReadCursorBytes(cursor, &count, sizeof(count));
            ReadCursorBytes(cursor, &current, sizeof(current));
            if (!transfer.GetSkipCopy()) {
                mCount = count;
                mPosition = current;
                Clear();
            }
            for (unsigned int i = 0; i < count; ++i) {
                transfer.TransferBytes(cursor, &item, sizeof(T));
                if (!transfer.GetSkipCopy())
                    Append(item);
            }
            if (!transfer.GetSkipCopy())
                mPosition = current;
        }
    }

    unsigned int GetCount() const { return mCount; }
    unsigned int GetCapacity() const { return mCapacity; }
    T GetPicked() const { return mValues[mPosition]; }
    int IsFull() const { return mCount >= mCapacity; }
    const T& operator[](unsigned int index) const { return mValues[index]; }

    void Clear()
    {
        MEM_clear(mValues, mCapacity * sizeof(T));
        mCount = 0;
        mPosition = 0;
    }

    void Rewind() { mPosition = 0; }

    // A full list ignores the value.
    void Append(T value)
    {
        if (mCount < mCapacity) {
            mValues[mCount] = value;
            ++mCount;
        }
    }

    // An index past the end extends the list to reach it.
    void Set(unsigned int index, T value)
    {
        if (index >= mCount)
            mCount = index + 1;
        mValues[index] = value;
    }

    // Changes the places of two values.
    void Swap(unsigned int first, unsigned int second)
    {
        T value = (*this)[first];
        Set(first, (*this)[second]);
        Set(second, value);
    }

    // Takes one value out and closes the gap.
    void Remove(unsigned int index)
    {
        if (index < mCount) {
            for (unsigned int i = index; i < mCount; ++i)
                mValues[i] = mValues[i + 1];
            --mCount;
        }
    }

    // The same, and returns the value.
    T RemoveAt(unsigned int index)
    {
        T value = (*this)[index];
        Remove(index);
        return value;
    }

    // Puts a value at an index and moves the ones from there on one place up. A full list
    // ignores the value.
    void InsertAt(unsigned int index, T value)
    {
        if (mCount < GetCapacity()) {
            for (unsigned int i = mCount; i > index; --i)
                mValues[i] = mValues[i - 1];
            mValues[index] = value;
            ++mCount;
        }
    }

    // The place of a value chosen at random.
    unsigned int PickPosition() const
    {
        if (mCount != 0)
            return rand() % mCount;
        return 0;
    }

    // How far a place chosen at random is behind an index, which can be the place itself.
    unsigned int PickOffset(unsigned int index) const
    {
        return mCount != index ? rand() % (mCount - index) : 0;
    }

    T* mValues;              // 0x0 the owner's array
    unsigned int mCount;     // 0x4 values in use
    unsigned int mCapacity;  // 0x8 values the array holds
    unsigned int mPosition;  // 0xC the value picked
};

// The list that the database and the menus hold.
template <class T>
class cPickList : public cPickListBase<T> {
public:
    cPickList(T* values, unsigned int capacity) : cPickListBase<T>(values, capacity) { Clear(); }
    virtual ~cPickList() {}

    virtual T First()
    {
        mPosition = 0;
        return mValues[mPosition];
    }
    virtual T Get() { return mValues[mPosition]; }

    void Clear()
    {
        cPickListBase<T>::Clear();
        mIsFilled = 0;
    }

    // Adds the values of another list.
    void AppendList(const cPickListBase<T>& other)
    {
        for (unsigned int i = 0; i < other.GetCount(); ++i)
            Append(other[i]);
        mIsFilled = 1;
    }

    void SetFilled() { mIsFilled = 1; }
    int IsFilled() const { return mIsFilled; }

protected:
    int mIsFilled;  // 0x14 set when the list has been filled
};

// The same list with room for N values of its own.
template <class T, int N>
class cPickListOf : public cPickList<T> {
public:
    cPickListOf() : cPickList<T>(mStorage, N) {}
    virtual ~cPickListOf() {}

protected:
    T mStorage[N];  // 0x18
};

// A list with room for N teams.
template <int N>
class cTeamList : public cPickList<int> {
public:
    cTeamList() : cPickList<int>(mStorage, N) {}
    virtual ~cTeamList() {}

protected:
    int mStorage[N];  // 0x18
};

// A list with room for N organizations.
template <int N>
class cOrganizationList : public cPickList<int> {
public:
    cOrganizationList() : cPickList<int>(mStorage, N) {}

protected:
    int mStorage[N];  // 0x18
};

// A list with room for N players.
template <int N>
class cPlayerList : public cPickList<int> {
public:
    cPlayerList() : cPickList<int>(mStorage, N) {}
    virtual ~cPlayerList() {}

protected:
    int mStorage[N];  // 0x18
};

#endif
