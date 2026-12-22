// clientgroup.h: a named client that holds other clients and passes calls on to them, and a list of
// such clients. Nothing in the game makes either; only their code and vtables are left (0x806618A0
// and 0x80661900). Names are ours (evidence.tsv).
#ifndef CLIENTGROUP_H
#define CLIENTGROUP_H

#include "common/animation/animactor.h"

class cClientGroup : public cAnimClientBase {
public:
    virtual ~cClientGroup() {}

    virtual void Advance(float time) {}
    virtual void Update() {}
    virtual void UpdateClients(cClientGroup* parent, float time);
    virtual void AddClient(cClientGroup* client, int priority);
    virtual void Enable() { mEnabled = 1; }
    virtual void Disable() { mEnabled = 0; }

private:
    int mEnabled;            // 0x1C
    cNodeList mClients;      // 0x20
};

class cClientGroupList {
public:
    virtual ~cClientGroupList() {}
    virtual void Update();

private:
    cNodeList mClients;      // 0x00
    int mUnk1C;              // 0x1C unknown: not read by the code that is left
    int mUnk20;              // 0x20 the same
};

#endif
