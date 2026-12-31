// NOT EA'S CODE. This file is ours, and it is the only one of its kind (docs/fidelity.md, "Stand-in for
// unused classes").
//
// EA's linker dropped the code that made objects of the nine classes below, but it kept the classes' virtual
// functions and tables. Nothing in the game reaches them, and the compiler only writes them for a file that
// uses the classes. MakeUnusedClasses stands in for the dropped code: it makes one object of each. The build
// takes the twelve functions and nine tables from this file's object. The game does not link the rest of it.

#include "common/ai/fielder/liveplayenum.h"
#include "gamelib/corelib/heapregistry.h"
#include "gamelib/corelib/ownedarraystorage.h"

// A class of EA's that has left no other trace than its table, in the animation code: a destructor and one
// function without a body. In progress: what it was for is unknown.
class Unk8035EC7C {
public:
    virtual ~Unk8035EC7C() {}
    virtual void Slot2() = 0;

private:
    int mUnk0; // 0x0
};

// Ours: no object of the class above can be made without one like this.
class UnusedClassStandIn : public Unk8035EC7C {
public:
    virtual void Slot2() {}
};

void MakeUnusedClasses()
{
    LivePlayEnum livePlays;
    UnusedClassStandIn standIn;
    cHeapRegistry heapRegistry;
    cLargeBlockAllocator largeBlockAllocator;
    cEmptyListAllocator emptyListAllocator;
    cPoolMemoryAllocator poolMemoryAllocator;
    cTokenizedCommand command;
    cTokenizedCommandList commandList;
    cOwnedArrayStoragePair arrayPair;
}
