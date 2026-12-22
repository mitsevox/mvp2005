// libnode.h: the nodes that game events travel along. The file name and every name here are ours.
#ifndef CORELIB_LIBNODE_H
#define CORELIB_LIBNODE_H

class cGameEvent;

// EA library class the player's +0x5E4 part is built on (constructor 0x803785E4).
class cLibNode {
public:
    cLibNode();
    virtual ~cLibNode();
    virtual void Slot2(int event, cGameEvent* payload, int value);

    void DetachLinks();
    void ClearLinks();
    void RemoveIncomingLink(int index);
    void RemoveOutgoingLink(int index);

    // Unknown; cPlayer's Init calls it with (0.0f, 0, 0) on each node it holds (0x803814A4).
    void Unk803814A4(float, int, int);

    int mInt00;             // 0x00 outgoing link-list head
    int mInt04;             // 0x04 incoming link-list head
};

// A node that hears the events raised by the nodes linked to it. The game's setup, its scenes,
// their states and the players are built on it.
class cLibNodeUser : public cLibNode {
public:
    cLibNodeUser() {}
    virtual ~cLibNodeUser() {}
    // Passes the event on to OnEvent.
    virtual void Slot2(int event, cGameEvent* payload, int value) { OnEvent(event, payload, value); }
    // event is an eGameEvent; what payload and value hold depends on it.
    virtual void OnEvent(int event, cGameEvent* payload, int value) {}
};

#endif
