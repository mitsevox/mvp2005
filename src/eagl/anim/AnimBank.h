#ifndef EAGL_ANIM_ANIMBANK_H
#define EAGL_ANIM_ANIMBANK_H

namespace EAGL {
class DynamicLoader;
}

namespace EAGLAnim {

class AnimMemoryMap;

// Sorted animation-name directory. In progress: layout follows the target lookup and load callback.
class AnimBank {
public:
    static void Constructor(void* data, EAGL::DynamicLoader* loader, const char* name);
    static void Destructor(void* data);
    int GetAnimIndex(const char* name);
    // The animation with a name, or 0 when the bank has none.
    AnimMemoryMap* GetAnim(const char* name)
    {
        int index = GetAnimIndex(name);
        if (index == -1)
            return 0;
        return mAnims[index];
    }

private:
    friend class FnDefaultAnimBank;

    char mPad00[4]; // Leading bank metadata outside the lookup and load callback.
    int mNumAnims;
    int mUnk08; // FnDefaultAnimBank only passes it on. Its meaning is not known yet.
    char mPad0C[4]; // Bank data outside the animation directory.
    AnimMemoryMap** mAnims;
    char** mAnimNames;
};

// What the players ask a bank for, whatever way the bank is stored.
class FnAnimBank {
public:
    virtual void SetAnimBank(AnimBank* bank) = 0;
    virtual int GetNumAnims() = 0;
    virtual AnimMemoryMap* GetAnim(int index) = 0;
    virtual char* GetAnimName(int index) = 0;
    virtual AnimMemoryMap* GetAnim(const char* name) = 0;
    virtual int GetAnimIndex(const char* name) = 0;
    virtual int Unk8035EE7C() = 0;
};

// Reads a bank that is stored as a plain list.
class FnDefaultAnimBank : public FnAnimBank {
public:
    FnDefaultAnimBank() : mBank(0) {}
    virtual ~FnDefaultAnimBank() {}
    virtual void SetAnimBank(AnimBank* bank) { mBank = bank; }
    virtual int GetNumAnims() { return mBank->mNumAnims; }
    virtual AnimMemoryMap* GetAnim(int index) { return mBank->mAnims[index]; }
    virtual char* GetAnimName(int index) { return mBank->mAnimNames[index]; }
    virtual AnimMemoryMap* GetAnim(const char* name) { return mBank->GetAnim(name); }
    virtual int GetAnimIndex(const char* name) { return mBank->GetAnimIndex(name); }
    virtual int Unk8035EE7C() { return mBank->mUnk08; }

private:
    AnimBank* mBank;
};

} // namespace EAGLAnim

#endif
