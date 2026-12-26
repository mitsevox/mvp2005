// One bank of sounds in memory. The file's name is ours.
#include "common/audio/soundbank.h"

#include "common/assetmanager/assetmanager.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"

// What AllocHeader has made for the bank that is being added.
void* gNewBankHeader = 0;

// An empty bank: no file, no handle, no mode using it.
SoundBank::SoundBank()
{
    mpHeader = 0;
    mHandle = -1;
    mLoaded = false;
    mType = TYPE_NONE;
    mpPath = 0;
    mFileSize = -1;
    for (int i = 0; i < NUM_AUDIO_MODES; i++) {
        mUsedByMode[i] = false;
    }
}

// A bank that is still loaded is taken from the sound library first.
SoundBank::~SoundBank()
{
    if (IsLoaded() == true) {
        Unload();
    }
}

// Reads the file into sound memory and hands it to the sound library.
bool SoundBank::Load(const char* path, int type, const char* streamPath, int streamOffset)
{
    void* file = 0;
    int length = 0;
    bool ok = true;
    mType = type;
    if (!ResourceFileExists(path, 0)) {
        ok = false;
    }
    if (ok == true) {
        mFileSize = GetResourceFileSize(path);
        if (streamPath) {
            ok = false;
            if (ResourceFileExists(streamPath, 0)) {
                ok = true;
            }
        }
        if (ok == true) {
            file = LoadResource(path, 0x400, 14, &length);
            if (length <= 0 || !file) {
                ok = false;
            }
            if (ok == true) {
                switch (type) {
                case TYPE_SND:
                    ok = AddSndBank(&file, path);
                    break;
                case TYPE_AEMS:
                    ok = AddAemsBank(&file, path, streamPath, streamOffset);
                    break;
                default:
                    ok = false;
                    break;
                }
            }
        }
    }
    mLoaded = ok;
    if (!ok) {
        if (file) {
            MEM_free(file);
        }
        mpHeader = 0;
        mHandle = -1;
    } else {
        mpPath = path;
    }
    return mLoaded;
}

// Takes the bank from the sound library and makes it empty again.
void SoundBank::Unload()
{
    if (IsLoaded() == true) {
        switch (mType) {
        case TYPE_SND:
            SNDbankremove(mHandle);
            if (mpHeader) {
                delete[] (char*)mpHeader;
            }
            break;
        case TYPE_AEMS:
            SNDAEMS_removemodulebank(mHandle);
            if (mpHeader) {
                delete[] (char*)mpHeader;
            }
            break;
        }
    }
    mHandle = -1;
    mpHeader = 0;
    mLoaded = false;
    mpPath = 0;
    mType = TYPE_NONE;
    for (int i = 0; i < NUM_AUDIO_MODES; i++) {
        mUsedByMode[i] = false;
    }
}

// The library calls this for the part of an AEMS bank it wants to keep, so the file can be freed.
void* SoundBank::AllocHeader(void* bank, int size, int flags)
{
    gNewBankHeader = new ((cMemHeap*)0x400) char[size];
    return gNewBankHeader;
}

// A bank can report that it needs only its header from now on (7); then the rest of the file is freed.
bool SoundBank::AddSndBank(void** file, const char* path)
{
    bool ok = true;
    int result = SNDbankadd(&mHandle, *file);
    if (result < 0) {
        ok = false;
    } else if (result == 7) {
        mpHeader = new ((cMemHeap*)0x400) char[SNDbankheadersize(mHandle)];
        if (!mpHeader) {
            ok = false;
        } else if (SNDbankheadercopy(mpHeader, mHandle) < 0) {
            ok = false;
            delete[] (char*)mpHeader;
        } else {
            MEM_free(*file);
            *file = 0;
        }
    } else {
        mpHeader = *file;
    }
    return ok;
}

// An AEMS bank needs the events of TPEVENTS.CSI to be there first.
bool SoundBank::AddAemsBank(void** file, const char* path, const char* streamPath, int streamOffset)
{
    bool ok = true;
    if (SoundBankManager::Get()->AreInterfacesRegistered() == true) {
        mpHeader = *file;
        mHandle = SNDAEMS_addmodulebank(*file, (char*)streamPath, streamOffset, AllocHeader);
        if (mHandle >= 0) {
            if (gNewBankHeader) {
                mpHeader = gNewBankHeader;
                gNewBankHeader = 0;
                MEM_free(*file);
                *file = 0;
            }
        } else {
            ok = false;
        }
    } else {
        ok = false;
    }
    return ok;
}
