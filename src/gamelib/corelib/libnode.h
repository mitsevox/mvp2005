// libnode.h: the nodes that game events travel along. The file name and every name here are ours.
#ifndef CORELIB_LIBNODE_H
#define CORELIB_LIBNODE_H

class cGameEvent;

// EA library class the player's +0x5E4 part is built on (constructor 0x803785E4).
class cLibNode {
public:
    cLibNode();
    virtual ~cLibNode();
    // Hears an event raised on a node this one is linked to. A plain node ignores it.
    virtual void HandleEvent(int event, void* payload, int value) {}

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
    virtual void HandleEvent(int event, void* payload, int value);
    // event is an eGameEvent; what payload and value hold depends on it.
    virtual void OnEvent(int event, cGameEvent* payload, int value);
};

// Tells every node linked to source about an event, and then listener, if there is one.
void RaiseEvent(cLibNode* source, int event, void* payload, int value, cLibNode* listener);

#endif
