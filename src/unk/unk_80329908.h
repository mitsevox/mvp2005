// unk_80329908.h: an object that looks after another one while that is going on. On this console the
// other one is never made, and its functions are empty. What it was is unknown.
#ifndef UNK_80329908_H
#define UNK_80329908_H

// In progress: only what the code below reads and writes is described.
class Unk80329AAC {
public:
    ~Unk80329AAC();
    void Unk80329AE0();
    int Unk80329AE4();

    int mState;          // 0x00 at 11 it has finished
private:
    char mPad04[0x23670];
    int mUnk23674;       // cleared as it goes
};

class Unk80329908 {
public:
    Unk80329908();
    virtual ~Unk80329908();

    static Unk80329908* Get();
    static void Destroy();
    void Update();
    void Unk80329AA8();

private:
    static Unk80329908* sInstance;

    int mUnk0;             // nothing here sets it
    Unk80329AAC* mObject;  // 0x04
};

#endif
