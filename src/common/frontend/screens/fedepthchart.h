// fedepthchart.h: DEPTHCHART, one of the menu screens. The factory (0x800BCF98) builds
// cFEDepthchart for that name.
#ifndef FEDEPTHCHART_H
#define FEDEPTHCHART_H

#include "common/frontend/fescreen.h"

// The depth chart of a team: who plays each position first, second and third. In progress.
class cFEDepthchart : public cFEMenuScreen {
public:
    cFEDepthchart(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual void Unk230(int value, int value2);
    virtual bool Unk248(cFEElement* element);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    void Unk80456D6C(int team);
    void Unk80457010(int value, int value2);
    int GetPositionOfRow(int row);

private:
    char mPad134[0xc]; // Not read yet.
    int mUnk140;
    char mPad144[0x54]; // Not read yet.
    int mUnk198[10];
    cFEGroup* mLeftOverlay;
    char mPad1C4[0x8]; // Not read yet.
    int mUnk1CC;
    char mPad1D0[0x4]; // Not read yet.
};

#endif
