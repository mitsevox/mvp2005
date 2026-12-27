// Hands what happens in up to three scenes to the listeners that make their sounds. The file's name is
// ours.
#include "common/audio/gamesounds.h"

#include "realcore/realmem.h"
#include "common/audio/baseballsounds.h"
#include "common/audio/minigamesounds.h"

int gNoGameSoundsSlot = -1;
GameSounds* gGameSounds = 0;

// Starts with every slot free.
GameSounds::GameSounds()
{
    mLastSlot = gNoGameSoundsSlot;
    mEnabled = false;
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        mSlots[i].mClient = 0;
        mSlots[i].mScene = 0;
        mSlots[i].mIndex = -1;
        mSlots[i].mSounds = 0;
    }
}

// Destroy has let go of the listeners before this.
GameSounds::~GameSounds()
{
}

// Makes the one object there is.
void GameSounds::Create()
{
    gGameSounds = new ((cMemHeap*)0) GameSounds;
}

// The one object there is.
GameSounds* GameSounds::Get()
{
    return gGameSounds;
}

// There is nothing to get ready.
void GameSounds::Start()
{
}

// Takes every scene off and frees the object.
void GameSounds::Destroy()
{
    for (int i = 0; i < NUM_SOUND_SCENES; ++i) {
        Remove(i);
    }
    if (gGameSounds) {
        delete gGameSounds;
        gGameSounds = 0;
    }
}

// Finds a free slot for a scene and makes the listener for its kind of game. The scenes of a derby share
// one listener. Returns the slot, or gNoGameSoundsSlot without one.
int GameSounds::Add(GameSoundsClient* client, cTPScene* scene)
{
    bool found = false;
    int result = gNoGameSoundsSlot;
    int slot;
    if (mEnabled == true) {
        for (slot = 0; slot < NUM_SOUND_SCENES; ++slot) {
            if (!mSlots[slot].mClient) {
                found = true;
                break;
            }
        }
        if (found) {
            int mode = scene->mMode;
            switch (mode) {
            case 0:
                if (slot > mLastSlot) {
                    mLastSlot = slot;
                }
                mSlots[slot].mClient = client;
                mSlots[slot].mScene = scene;
                mSlots[slot].mSounds = new ((cMemHeap*)0) BaseballSounds;
                mSlots[slot].mIndex = mSlots[slot].mSounds->AddScene(mSlots[slot].mScene);
                result = slot;
                break;
            case 2:
            case 3:
            case 4: {
                if (slot > mLastSlot) {
                    mLastSlot = slot;
                }
                mSlots[slot].mClient = client;
                mSlots[slot].mScene = scene;
                found = false;
                int other;
                for (other = 0; other <= mLastSlot; ++other) {
                    if (mSlots[other].mClient && mSlots[other].mScene->mMode == mode && other != slot) {
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    mSlots[slot].mSounds = new ((cMemHeap*)0) DerbySounds(mode);
                } else {
                    mSlots[slot].mSounds = mSlots[other].mSounds;
                }
                mSlots[slot].mIndex = mSlots[slot].mSounds->AddScene(mSlots[slot].mScene);
                result = slot;
                break;
            }
            case 9:
                if (slot > mLastSlot) {
                    mLastSlot = slot;
                }
                mSlots[slot].mClient = client;
                mSlots[slot].mScene = scene;
                mSlots[slot].mSounds = new ((cMemHeap*)0) FieldingSounds(mode);
                mSlots[slot].mIndex = mSlots[slot].mSounds->AddScene(mSlots[slot].mScene);
                result = slot;
                break;
            case 8:
                if (slot > mLastSlot) {
                    mLastSlot = slot;
                }
                mSlots[slot].mClient = client;
                mSlots[slot].mScene = scene;
                mSlots[slot].mSounds = new ((cMemHeap*)0) PitchingSounds(mode);
                mSlots[slot].mIndex = mSlots[slot].mSounds->AddScene(mSlots[slot].mScene);
                result = slot;
                break;
            case 6:
            case 7:
                if (slot > mLastSlot) {
                    mLastSlot = slot;
                }
                mSlots[slot].mClient = client;
                mSlots[slot].mScene = scene;
                mSlots[slot].mSounds = new ((cMemHeap*)0) BattingSounds(mode);
                mSlots[slot].mIndex = mSlots[slot].mSounds->AddScene(mSlots[slot].mScene);
                result = slot;
                break;
            }
            for (slot = 0; slot < NUM_SOUND_SCENES; ++slot) {
                if (mSlots[slot].mClient) {
                    mLastSlot = slot;
                }
            }
        }
    }
    return result;
}

// Takes a scene off. Its listener goes too, unless another scene shares it.
void GameSounds::Remove(int slot)
{
    bool removed = false;
    int i = 0;
    bool shared = false;
    if (mEnabled == true && slot >= 0 && slot <= mLastSlot && mSlots[slot].mClient) {
        int mode = mSlots[slot].mScene->mMode;
        switch (mode) {
        case 0:
            mSlots[slot].mSounds->RemoveScene(mSlots[slot].mIndex);
            delete mSlots[slot].mSounds;
            mSlots[slot].mSounds = 0;
            mSlots[slot].mClient = 0;
            mSlots[slot].mScene = 0;
            mSlots[slot].mIndex = -1;
            removed = true;
            break;
        case 2:
        case 3:
        case 4:
        case 6:
        case 7:
        case 8:
            for (i = 0; i <= mLastSlot; ++i) {
                if (mSlots[i].mClient && mSlots[i].mScene->mMode == mode && i != slot) {
                    shared = true;
                    break;
                }
            }
            mSlots[slot].mSounds->RemoveScene(mSlots[slot].mIndex);
            if (!shared) {
                delete mSlots[slot].mSounds;
            }
            mSlots[slot].mSounds = 0;
            mSlots[slot].mClient = 0;
            mSlots[slot].mScene = 0;
            mSlots[slot].mIndex = -1;
            removed = true;
            break;
        }
        if (removed == true) {
            for (i = 0; i < NUM_SOUND_SCENES; ++i) {
                if (mSlots[i].mClient) {
                    mLastSlot = i;
                }
            }
        }
    }
}

// Something has happened in a scene.
void GameSounds::OnEvent(int slot, int event, cGameEvent* payload, int value)
{
    if (mEnabled == true && slot >= 0 && slot <= mLastSlot && mSlots[slot].mClient) {
        mSlots[slot].mSounds->OnEvent(mSlots[slot].mIndex, event, payload, value);
    }
}

// A scene's game has become more or less tense.
void GameSounds::SetIntensity(int slot, float intensity)
{
    if (mEnabled == true && slot >= 0 && slot <= mLastSlot && mSlots[slot].mClient) {
        mSlots[slot].mSounds->SetIntensity(mSlots[slot].mIndex, intensity);
    }
}

// A scene starts a new game.
void GameSounds::StartGame(int slot)
{
    if (mEnabled == true && slot >= 0 && slot <= mLastSlot && mSlots[slot].mClient) {
        mSlots[slot].mSounds->StartGame();
    }
}

// Runs the listeners for a tick.
void GameSounds::Update()
{
    if (mEnabled == true) {
        for (int i = 0; i <= mLastSlot; ++i) {
            if (mSlots[i].mClient) {
                mSlots[i].mSounds->Update();
            }
        }
    }
}

// Someone has skipped a script.
void GameSounds::OnSkip()
{
    if (mEnabled == true) {
        for (int i = 0; i <= mLastSlot; ++i) {
            if (mSlots[i].mClient) {
                mSlots[i].mSounds->OnSkip();
            }
        }
    }
}
