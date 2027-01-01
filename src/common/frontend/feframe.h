// feframe.h: a frame that stretches (element type 14, "FRAME" in the layouts). The names are ours
// (evidence.tsv).
#ifndef FEFRAME_H
#define FEFRAME_H

#include "common/frontend/feelement.h"

// A box drawn from nine pictures, F1 to F9, three rows of three, so that it can have any size: the
// corners stay as they are and the middle row and column stretch. The nine come once for each state
// the frame can be in, in the groups NO, PR, HI, DI and SE.
class cFEFrame : public cFEGroup {
public:
    cFEFrame(const char* name, int depth, bool visible, bool enabled, int x, int y, int width,
             int height, bool followsPointer, bool absolute, bool keepsX, float alpha);
    virtual ~cFEFrame() {}

    virtual void Draw();
    virtual void Init();
    virtual void SetWidth(int width);
    virtual void SetHeight(int height);
    virtual bool CheckPointer(cFEScreen* screen);

private:
    void StretchWidth(int width, cFEGroup* parts);
    void StretchHeight(int height, cFEGroup* parts);
    void InitParts(cFEGroup* parts);

    cFEGroup* mNormalParts;
    cFEGroup* mPressedParts;
    cFEGroup* mHighlightedParts;
    cFEGroup* mDisabledParts;
    cFEGroup* mSelectedParts;
};

#endif
