#ifndef EAGL_ANIM_MEMORYPOOLMANAGER_H
#define EAGL_ANIM_MEMORYPOOLMANAGER_H

#include "eagl/anim/AnimTypeId.h"
#include "eagl/base.h"

// Whether playing backwards takes steps back, not a bin from its start.
extern "C" int gStepsBack;

namespace EAGLAnim {

class AnimMemoryMap;
class FnAnim;

// Owns the interface for allocating animation channels and their playback data.
// The declarations follow the virtual dispatch order at 0x80685688 in the retail DOL.
class MemoryPoolManager {
public:
    static void* operator new(unsigned int size) {
        return EAGLInternal::EAGLMalloc(size, 0);
    }

    virtual ~MemoryPoolManager();
    virtual void InitAux(unsigned int size);
    virtual void CleanupAux();
    virtual unsigned int GetUsedPoolSizeAux();
    virtual unsigned int GetFreePoolSizeAux();
    virtual void* NewBlockAux(unsigned int size);
    virtual void FreeBlockAux(void* block);
    virtual void* NewBlockByIdxAux(unsigned short index);
    virtual void FreeBlockByIdxAux(unsigned short index, void* block);
    virtual FnAnim* NewFnAnimAux(AnimTypeId::Type type);
    virtual FnAnim* NewFnAnimAux(AnimMemoryMap* map);
    virtual void DeleteFnAnimAux(FnAnim* animation);
    virtual void InitAnimMemoryMapAux(AnimMemoryMap* map);
    virtual void ResetPoolAux();

    static void operator delete(void* pointer, unsigned int size) {
        EAGLInternal::EAGLFree(pointer, size);
    }
};

// Installs and releases the shared animation services.
class Initializer {
public:
    static void InitInternal(unsigned int poolSize, bool);
    static void CleanupInternal();
};

// Empties the memory that the playing animations are made in.
void ResetPool();
// How much of it is used, in bytes.
unsigned int GetUsedPoolSize();

// Makes the players and gives them their memory.
extern MemoryPoolManager* gMemoryPoolManager;

} // namespace EAGLAnim

#endif
