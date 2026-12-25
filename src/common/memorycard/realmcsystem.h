// realmcsystem.h: the services that the game gives to EA's memory card library (realmemcard): memory,
// a lock and a thread. The names are ours.
#ifndef REALMCSYSTEM_H
#define REALMCSYSTEM_H

#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/realsystem.h"
#include "realmemcard/interfaceimp.h"

#include <string.h>

// Gives the library memory from the game's own heap.
class cRealmcAllocator : public EA::Allocator::IAllocator {
public:
    static cRealmcAllocator* Instance() {
        static cRealmcAllocator allocator;
        return &allocator;
    }

    // Looks for the name and the alignment in the caller's list.
    virtual void* Alloc(size_t size, const EA::TagValuePair& flags) {
        const char* name = 0;
        int alignment = 0;
        if (flags.mTag != EA::Allocator::ATT_NULL) {
            const EA::TagValuePair* pair = &flags;
            while (pair) {
                switch (pair->mTag) {
                case EA::Allocator::ATT_NAME:
                    name = (const char*)pair->mValue.mPointer;
                    break;
                case EA::Allocator::ATT_ALIGNMENT:
                    alignment = pair->mValue.mInt;
                    break;
                }
                pair = pair->mNext;
            }
        }
        return MEM_allocalign(name, size, alignment, 0, 0x100);
    }
    virtual void Free(void* block, size_t size) { MEM_free(block); }
    virtual int AddRef() { return 0; }
    virtual int Release() { return 0; }
};

// The lock of the library's list of requests.
class cRealmcMutex : public Realmc::MutexInterface {
public:
    cRealmcMutex() : mMutex(), mRefCount(1) {
        memset(&mMutex, 0, sizeof(mMutex));
        MUTEX_create(&mMutex);
    }

    virtual ~cRealmcMutex() { MUTEX_destroy(&mMutex); }

    static cRealmcMutex* Instance() {
        static cRealmcMutex mutex;
        return &mutex;
    }

    virtual Realmc::MutexInterface* CreateInstance() {
        return new ((cMemHeap*)0x100) cRealmcMutex;
    }
    virtual int AddRef() { return ++mRefCount; }
    virtual int Release() {
        int count = --mRefCount;
        if (count > 0)
            return count;
        delete this;
        return 0;
    }
    virtual void Lock() { MUTEX_lock(&mMutex); }
    virtual void Unlock() { MUTEX_unlock(&mMutex); }

private:
    MUTEX mMutex;
    int mRefCount;
};

// The thread that the library does its work in.
class cRealmcThread : public Realmc::ThreadInterface {
public:
    enum { STACK_SIZE = 100 * 1024 };

    cRealmcThread()
        : mRefCount(1), mStackSize(STACK_SIZE), mStack(0), mThread(), mPriority(NORM_PRIORITY),
          mIsRunning(0) {}

    virtual ~cRealmcThread() {
        if (mIsRunning) {
            WaitForEnd(0);
            THREAD_destroy(&mThread);
        }
    }

    static cRealmcThread* Instance() {
        static cRealmcThread thread;
        return &thread;
    }

    virtual Realmc::ThreadInterface* Create() {
        return new ((cMemHeap*)0x100) cRealmcThread;
    }
    virtual int Release() {
        int count = --mRefCount;
        if (count > 0)
            return count;
        delete this;
        return 0;
    }
    virtual int AddRef() { return ++mRefCount; }
    virtual void SetStackSize(int size) { mStackSize = size; }
    virtual void Begin(int (*entry)(void*)) {
        mEntry = entry;
        mStack = MEM_allocalign("MC_ThreadInterfaceStack", mStackSize, 16, 0, 0x100);
        THREAD_createparam(&mThread, Run, this, mStack, mStackSize, mPriority);
        mIsRunning = 1;
    }
    virtual void WaitForEnd(int timeout) {
        THREAD_waitexit(&mThread, 0);
        MEM_free(mStack);
        mIsRunning = 0;
    }
    virtual void Yield(int milliseconds) { THREAD_yield(milliseconds); }
    virtual void SetPriority(int priority) {
        mPriority = priority;
        THREAD_setpriority(&mThread, mPriority);
    }

private:
    typedef int (*Entry)(void*);

    // Waits until Begin has finished, then runs the library's function.
    static void* Run(void* parameter) {
        cRealmcThread* thread = (cRealmcThread*)parameter;
        while (!thread->IsRunning())
            THREAD_yield(1);
        return (void*)thread->GetEntry()(thread);
    }
    Entry GetEntry() { return mEntry; }
    int IsRunning() { return mIsRunning; }

    int mRefCount;
    Entry mEntry;
    int mStackSize;
    void* mStack;
    THREAD mThread;
    int mPriority;
    int mIsRunning;
};

#endif
