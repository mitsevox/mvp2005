#ifndef TEAMAI_H
#define TEAMAI_H

#include "common/ai/general/aibase.h"

class cAIManager;
class cScene;

// The scene and manager shared by team AI roles. Layout follows the constructor and vtable at
// 0x801B5A44 and 0x8065FD38. The class name is inferred from its callers.
class cTeamAI : public cAIBase {
public:
    cTeamAI(cAIManager* manager, cScene* scene);
    virtual ~cTeamAI();

protected:
    cAIManager* mManager;  // 0x04 the AI manager coordinating the teams
    cScene* mScene;        // 0x08 the scene supplying players and game state
};

#endif
