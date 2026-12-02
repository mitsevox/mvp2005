// The stadium actor. Its class name comes from EA's stadium.cpp path and the actor's callers.
#ifndef STADIUM_H
#define STADIUM_H

#include "common/animation/animactor.h"
#include "eagl/base.h"

class cScene;

// An animated ballpark and its lighting state. In progress: only its irradiance colour is modeled.
class cStadium : public cAnimActor {
public:
    cStadium(cScene* scene);
    EAGL::Colour GetIrradianceColour();

private:
    char mPad360[0x10];            // 0x360 other stadium state not read here
    EAGL::Colour mIrradianceColour; // 0x370 tint for the stadium's lighting contribution
};

void CopyStadiumAssetName(char* output, int stadium);

#endif
