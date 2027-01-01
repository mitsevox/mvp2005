// unusedobject.h: an object that looks after another one while that is going on. On this console
// the other one is never made, and its functions are empty.
#ifndef UNUSEDOBJECT_H
#define UNUSEDOBJECT_H

// Nothing makes one in this build.
class cUnusedObject {
public:
    ~cUnusedObject();
    void Update();
    int IsBusy();

    int mState;          // 0x00 at 11 it has finished
private:
    char mPad04[0x23670];
    int mUnk23674;       // cleared as it goes
};

class cUnusedObjectOwner {
public:
    cUnusedObjectOwner();
    virtual ~cUnusedObjectOwner();

    static cUnusedObjectOwner* Get();
    static void Destroy();
    void Update();
    void OnObjectGone();

private:
    static cUnusedObjectOwner* sInstance;

    int mUnk0;             // nothing here sets it
    cUnusedObject* mObject; // 0x04 never made in this build
};

#endif
