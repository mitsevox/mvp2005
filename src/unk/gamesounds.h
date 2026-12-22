#ifndef UNK_GAMESOUNDS_H
#define UNK_GAMESOUNDS_H

class GameSoundsClient;
class SceneSounds;
class cGameEvent;
class cTPScene;

// How many scenes can have sounds at once.
enum
{
    NUM_SOUND_SCENES = 3
};

// Hands the events of the scenes to the listeners that make their sounds.
class GameSounds
{
public:
    GameSounds();
    ~GameSounds();

    static void Create();
    static GameSounds* Get();
    void Start();
    void Destroy();
    int Add(GameSoundsClient* client, cTPScene* scene);
    void Remove(int slot);
    void OnEvent(int slot, int event, cGameEvent* payload, int value);
    void SetIntensity(int slot, float intensity);
    void StartGame(int slot);
    void Update();
    void OnSkip();

    void Enable() { mEnabled = true; }

private:
    struct Slot
    {
        GameSoundsClient* mClient; // 0 for a slot that is free.
        cTPScene* mScene;
        int mIndex;                // The listener's number for the scene.
        SceneSounds* mSounds;
    };

    Slot mSlots[NUM_SOUND_SCENES];
    int mLastSlot;
    bool mEnabled;
};

extern int gNoGameSoundsSlot;
extern GameSounds* gGameSounds;

#endif
