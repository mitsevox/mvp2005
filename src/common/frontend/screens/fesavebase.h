// fesavebase.h: What the screens that use the memory card are built on. It has no name in the
// game's data; ours is recorded in evidence.tsv.
#ifndef FESAVEBASE_H
#define FESAVEBASE_H

#include "common/frontend/fecardaccess.h"
#include "common/frontend/fescreen.h"

class cFEPopup;
class cTextRecordSource;

// Asks in a popup what the driver of the card wants to know, and hands the answer back.
class cFESaveBase : public cFEMenuScreen, public cFECardAccess {
public:
    cFESaveBase(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer, bool archiveLoaded);
    virtual ~cFESaveBase();

    virtual void OnEnter();

protected:
    static bool MayLeave();
    static void OnAnswer(int choice, cFEMenuScreen* owner);
    void Ask(cTextRecordSource* question);
    void CloseQuestion();

    enum { MAX_RECORDS = 20 };

    cFEPopup* mPopup;          // 0x180
    int mAnswers[MAX_RECORDS]; // 0x184 what each choice of the question stands for
    int mIsAsking;             // 0x1D4
};

#endif
