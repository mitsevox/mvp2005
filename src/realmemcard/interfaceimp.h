#ifndef REALMEMCARD_INTERFACEIMP_H
#define REALMEMCARD_INTERFACEIMP_H

#include "gc_driver.h"
#include "memcard_memvectors.h"

namespace Realmc {

// What the game tells the worker: the outcome of its part of a load or save, or the button that the
// player chose of up to four.
enum UserMessage {
    kUserMessageNone = 0,
    kUserMessageWriteDone = 1,
    kUserMessageReadDone = 2,
    // The game has code for these three, but none is sent. What would send them is only cleared, and
    // the empty choice of a dialog without a button, 4 too, belongs to dialogs that want no answer.
    kUserMessageUnk3 = 3,
    kUserMessageUnk4,
    kUserMessageUnk5,
    kUserMessageFileGood = 6,
    kUserMessageFileDamaged = 7,
    kUserMessageCancelWait = 8,
    kUserMessageSetFlag = 9,
    kUserMessageOption1 = 10,
    kUserMessageOption2,
    kUserMessageOption3,
    kUserMessageOption4
};

// Supplies the synchronization object used when queuing a card request.
class MutexInterface {
public:
    virtual MutexInterface* CreateInstance() = 0;
    virtual int AddRef() { return 0; }
    virtual int Release() { return 0; }
    virtual void Lock() = 0;
    virtual void Unlock() = 0;
};

// The game supplies the four platform services consumed by the memory-card library.
struct SystemInterface {
    SystemInterface() : mAllocator(0), mThread(0), mMutex(0), mGetLocaleString(0) {}
    EA::Allocator::IAllocator* mAllocator;
    ThreadInterface* mThread;
    MutexInterface* mMutex;
    char* (*mGetLocaleString)(int);
};

struct StartGameInfo;
class BlockCalculator;
class GCMessage;

// The operations a game can ask of the memory-card library. Every request is queued and answered
// later by a message from GetMessage. The Trc requests also run the prompts the console maker asks
// for.
class BaseInterface {
public:
    virtual int AddRef() = 0;
    virtual int Release() = 0;
    virtual void TrcStartGame(const StartGameInfo& settings) = 0;
    virtual void TrcCardExists(const CardID& card) = 0;
    virtual void TrcGetCardInfo(const CardID& card) = 0;
    virtual void TrcLoadFile(const CardID& card, const FileInfo& file) = 0;
    virtual void TrcSaveFile(const CardID& card, const FileInfo& file) = 0;
    virtual void TrcDeleteFile(const CardID& card, const FileInfo& file) = 0;
    virtual void TrcListFiles(const CardID& card, const FileInfo& file) = 0;
    virtual void CardExists(const CardID& card) = 0;
    virtual void GetCardInfo(const CardID& card) = 0;
    virtual void OpenFile(const CardID& card, const FileInfo& file, FileOpenMode mode) = 0;
    virtual void CloseFile(OpenFileDescriptor* file) = 0;
    virtual void DeleteFile(const CardID& card, const char*, const char* fileName) = 0;
    virtual void Read(OpenFileDescriptor* file, void* buffer, int count) = 0;
    virtual void Write(OpenFileDescriptor* file, void* buffer, int count) = 0;
    virtual void Seek(OpenFileDescriptor* file, int offset, SeekFrom from) = 0;
    virtual void Flush(OpenFileDescriptor* file) = 0;
    virtual void SetFileAttribute(const CardID& card, const char*, const char* fileName,
                                  FileAttribute attributes) = 0;
    virtual void FindFile(const CardID& card, const char*, const char* fileName) = 0;
    virtual GCMessage* GetMessage(int elapsed) = 0;
    virtual void SendMessage(UserMessage message, int argument) = 0;
    virtual bool IsBusy() = 0;
    virtual unsigned short* GetCardName(const CardID& card) = 0;
    virtual unsigned int GetBlockSize(const CardID& card) = 0;
    virtual BlockCalculator* GetBlockCalculator() = 0;
    virtual ~BaseInterface() {}
};

// The GameCube factory reuses the installed card interface.
class Interface {
public:
    static BaseInterface* CreateInstance(const SystemInterface& system);
};

// Holds the game's services and counts the users of the shared memory-card interface.
class InterfaceImp : public BaseInterface {
    friend class GCInterface;

public:
    explicit InterfaceImp(const SystemInterface& system);
    virtual ~InterfaceImp();

    static void operator delete(void* memory, unsigned int size) {
        FreeMemSize(memory, size);
    }

    virtual int AddRef();
    virtual int Release();
    virtual void Mount(const CardID& card) = 0;
    virtual void Unmount(const CardID& card) = 0;
    virtual void ClearTask() = 0;
    void CheckVersion();

protected:
    SystemInterface mSystem;
    int mRefCount;
    MutexInterface* mpMutex; // Guards the request queue.
};

}

extern Realmc::InterfaceImp* lbl_806EEA60; // The one card interface that every caller shares.

#endif
