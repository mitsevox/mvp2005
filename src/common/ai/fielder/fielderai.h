// Public fielding AI. The manager constructs it, and it forwards game events to its
// owned private AI. The name follows the private fielder source path and manager usage.
#ifndef FIELDERAI_H
#define FIELDERAI_H

#include "common/ai/general/aibase.h"

class cFielderAIPrivate;
class cPlayer;
class cScene;

// In progress: retail vtable 0x80660BF8. Only the owned private AI pointer is
// modeled here. Objects are supplied by the manager.
class cFielderAI : public cAIBase {
public:
    virtual void Update();
    virtual ~cFielderAI();

    void Reset();
    void Restart();
    void ResetForPlay();
    void ClearWindupState();
    void PreparePitch();
    void Unk801DBB08();
    void BeginMode4();
    void EnterMode7();
    void StartWindup();
    void EnterMode7Unless8(int);
    void EnterMode8UnlessRestricted(int event);
    void EnterMode8IfRequested(int first, int second);
    void StartBallInPlay(int);
    void Unk801DBC48();
    void Unk801DBC6C();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void Unk801DBD14();
    void RestoreRecentFielderFlag();
    void Unk801DBD5C();
    void Unk801DBD80();
    void RefreshFielder(cPlayer* player);
    void Unk801DBE78(cPlayer*, cPlayer*, int);
    void OnFielderRosterChange(cPlayer*, cPlayer*);
    bool HasLivePlayState();
    bool Unk801DBEE0();
    bool Unk801DBF68();
    bool HasUnk128();
    int GetMode();
    bool IsMode3_5Or6();
    float GetCachedUnk7B8();
    int GetUnk78C();
    bool Unk801DC13C();
    bool Unk801DC160();
    float GetUnkA8();
    int GetTrackedFielderSlot();
    bool Unk801DCB20();
    bool Unk801DCB48();
    bool Unk801DCB70();
    void RecordRecentFielder(cPlayer* player);
    void Unk801DCBC4(cPlayer* player);
    void Unk801DCBE8();
    cScene* GetScene();

private:
    cFielderAIPrivate* mPrivate;  // 0x04 owned fielding state
};

#endif
