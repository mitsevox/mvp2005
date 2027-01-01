#include "interfaceimp.h"
#include "locale.h"

namespace Realmc {

InterfaceImp* gInterface = 0;
static int sUnusedInterfaceImpWord = 0; // Nothing reads it.
static char* (*sGetLocaleString)(int) = 0; // The game's function that gives a text of the library.

// Reads one decimal component of a localized version string.
int GetVersionNumber(const short*& version) {
    int number = 0;
    while (*version == ' ' || *version == '.') {
        ++version;
    }
    for (; *version >= '0' && *version <= '9'; ++version) {
        number *= 10;
        number += *version - '0';
    }
    return number;
}

// Reads the three components of each installed version string.
void InterfaceImp::CheckVersion() {
    const short* version = reinterpret_cast<const short*>(sGetLocaleString(1));
    const short* otherVersion = reinterpret_cast<const short*>(sGetLocaleString(2));

    GetVersionNumber(version);
    GetVersionNumber(version);
    GetVersionNumber(version);
    GetVersionNumber(otherVersion);
    GetVersionNumber(otherVersion);
    GetVersionNumber(otherVersion);
}

// Takes a share in each of the game's services and makes the lock for the request queue.
InterfaceImp::InterfaceImp(const SystemInterface& system) : mSystem(system), mRefCount(1), mpMutex(0) {
    mSystem.mAllocator->AddRef();
    mSystem.mMutex->AddRef();
    mSystem.mThread->AddRef();
    sGetLocaleString = mSystem.mGetLocaleString;
    Locale::SetLocaleGetStrCallback(mSystem.mGetLocaleString);
    mpMutex = mSystem.mMutex->CreateInstance();
}

// Gives the services back to the game.
InterfaceImp::~InterfaceImp() {
    mpMutex->Release();
    mSystem.mThread->Release();
    mSystem.mMutex->Release();
    mSystem.mAllocator->Release();
}

// Keeps the shared interface alive for another caller.
int InterfaceImp::AddRef() {
    return ++mRefCount;
}

// Drops the queued work and closes the interface once its last caller leaves.
int InterfaceImp::Release() {
    ClearTask();
    mRefCount--;
    if (mRefCount == 0) {
        if (this == gInterface) {
            gInterface = 0;
        }
        delete this;
    }
    return mRefCount;
}

}
