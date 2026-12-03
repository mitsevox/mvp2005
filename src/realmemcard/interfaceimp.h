#ifndef REALMEMCARD_INTERFACEIMP_H
#define REALMEMCARD_INTERFACEIMP_H

#include "memcard_memvectors.h"

namespace Realmc {

// Supplies the synchronization object used when queuing a card request.
class MutexInterface {
public:
    virtual MutexInterface* CreateInstance() = 0;
    virtual int AddRef() = 0;
    virtual int Release() = 0;
    virtual void Lock() = 0;
    virtual void Unlock() = 0;
    virtual ~MutexInterface();
};

class ThreadInterface;
class GCInterface;

// The game supplies the four platform services consumed by the memory-card library.
struct SystemInterface {
    EA::Allocator::IAllocator* mAllocator;
    ThreadInterface* mThread;
    MutexInterface* mMutex;
    char* (*mGetLocaleString)(int);
};

// In progress. The GameCube factory reuses the installed card interface.
class Interface {
public:
    static GCInterface* CreateInstance(const SystemInterface& system);
};

// In progress. This base exposes the card interface to its clients.
// Only the first virtual entry is declared here.
class BaseInterface {
public:
    virtual int AddRef() = 0;
};

// In progress. Tracks users of the shared memory-card interface.
class InterfaceImp : public BaseInterface {
public:
    virtual int AddRef();
    void CheckVersion();

protected:
    char mPad04[0x10]; // System services and their stored configuration are unrecovered.
    int mRefCount;
    MutexInterface* mpMutex;
};

}

#endif
