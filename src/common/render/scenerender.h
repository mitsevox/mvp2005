// scenerender.h: the headers of the objects that draw a scene's crowd and flags, and the actor of the
// ballpark's big screen. The file name is ours.
#ifndef SCENERENDER_H
#define SCENERENDER_H

#include "common/animation/animactor.h"
#include "common/render/crowdrender.h"
#include "common/render/flagrender.h"

// The actor of the ballpark's big screen. It draws the screen itself, with a new picture on it in every
// frame.
class cJumbotronActor : public cAnimActor {
public:
    cJumbotronActor(cTPScene* scene);
    virtual ~cJumbotronActor();
    virtual void ClientSlot5();
    virtual void Update();
};

#endif
