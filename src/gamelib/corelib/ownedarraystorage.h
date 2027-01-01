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

// Two of them, deleted together. In progress: only its destructor is left in this build.
class cOwnedArrayStoragePair {
public:
    virtual ~cOwnedArrayStoragePair()
    {
        delete mFirst;
        delete mSecond;
    }

private:
    cOwnedArrayStorage* mFirst;  // 0x0
    cOwnedArrayStorage* mSecond; // 0x4
    int mUnk8;                   // 0x8
};

// A command read from text. In progress.
class cTokenizedCommand {
public:
    int mUnk0;                  // 0x0
    int mUnk4;                  // 0x4
    cTokenizedCommand* mNext;   // 0x8
    virtual ~cTokenizedCommand() {}
};

// A chain of commands it owns. In progress: only its destructor is left in this build.
class cTokenizedCommandList {
public:
    virtual ~cTokenizedCommandList()
    {
        while (mCommands) {
            cTokenizedCommand* command = mCommands;
            mCommands = command->mNext;
            delete command;
        }
    }

private:
    int mUnk0;                    // 0x0
    cTokenizedCommand* mCommands; // 0x4
    int mUnk8;                    // 0x8
};

// Turns text into commands (EA's tokenizer/tokenizedcommandfactory.cpp). In progress: the two
// other virtuals are empty.
class cTokenizedCommandFactory {
public:
    virtual ~cTokenizedCommandFactory();
    virtual void UnusedFactoryHook1() {}
    virtual void UnusedFactoryHook2() {}

private:
    char* mBuffer;                // 0x0
    cTokenizedCommand* mCommands; // 0x4 the first of the commands it owns
    int mUnk8;                    // 0x8
};

#endif
