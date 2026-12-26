// feboxscores.h: BOXSCORES, one of the menu screens. The factory (0x800BCF98) builds cFEBoxScores
// for that name.
#ifndef FEBOXSCORES_H
#define FEBOXSCORES_H

#include "common/frontend/fescreen.h"

// The box scores of the games that were played. The first column stays in place while the others
// scroll.
class cFEBoxScores : public cFEMenuScreen {
public:
    cFEBoxScores(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);

private:
    int mRow;    // 0x134 what the box score showed first before the buttons were handled
    int mColumn; // 0x138
};

#endif
