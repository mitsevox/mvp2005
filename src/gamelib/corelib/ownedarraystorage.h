#ifndef CORELIB_OWNEDARRAYSTORAGE_H
#define CORELIB_OWNEDARRAYSTORAGE_H

// In progress. The teardown loads the array pointer from the first word. The element
// type and remaining owner layout are unresolved.
class cOwnedArrayStorage {
public:
    ~cOwnedArrayStorage();

private:
    char* mArray;
};

// A command read from text. In progress.
class cTokenizedCommand {
public:
    int mUnk0;                  // 0x0
    int mUnk4;                  // 0x4
    cTokenizedCommand* mNext;   // 0x8
    virtual ~cTokenizedCommand() {}
};

// Turns text into commands (EA's tokenizer/tokenizedcommandfactory.cpp). In progress: the two
// other virtuals are empty.
class cTokenizedCommandFactory {
public:
    virtual ~cTokenizedCommandFactory();
    virtual void Slot2() {}
    virtual void Slot3() {}

private:
    char* mBuffer;                // 0x0
    cTokenizedCommand* mCommands; // 0x4 the first of the commands it owns
    int mUnk8;                    // 0x8
};

#endif
