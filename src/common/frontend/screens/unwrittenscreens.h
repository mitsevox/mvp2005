// unwrittenscreens.h: screens whose code is not written yet. The screen factory
// (fescreenfactory.cpp) makes them all the same, so each stands here with its constructor and its
// size and nothing else. A screen leaves this file for its own when its code is written.
#ifndef UNWRITTENSCREENS_H
#define UNWRITTENSCREENS_H

#include "common/frontend/feoneteamscreen.h"
#include "common/frontend/fescreen.h"
#include "common/frontend/screens/fesavebase.h"
#include "common/frontend/screens/fesimprogress.h"

// FPLAYERPROGRESS.
class cFEFPlayerProgress : public cFESimProgress {
public:
    cFEFPlayerProgress(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

private:
    char mPad370[0xE08]; // Not read yet.
};

// MINIPLAYSEL.
class cFEMiniPlaySel : public cFEOneTeamScreen {
public:
    cFEMiniPlaySel(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

private:
    char mPad1CC[0xB2C]; // Not read yet.
};

// PITCHEREFFECT.
class cFEPitcherEffect : public cFEMenuScreen {
public:
    cFEPitcherEffect(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
};

// GAMESTATUS.
class cFEGameStatus : public cFEMenuScreen {
public:
    cFEGameStatus(const char* name, bool visible, bool enabled, int x, int y, int width,
                  int height, int layer);
};

// IGSTANDINGS.
class cFEIGStandings : public cFEMenuScreen {
public:
    cFEIGStandings(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
};

// TEAMSMATCHUP.
class cFETeamsMatchup : public cFEMenuScreen {
public:
    cFETeamsMatchup(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
};

// BATTINGLINEUP.
class cFEBattingLineup : public cFEMenuScreen {
public:
    cFEBattingLineup(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

private:
    char mPad134[0x8]; // Not read yet.
};

// PITCHERINFO.
class cFEPitcherInfo : public cFEMenuScreen {
public:
    cFEPitcherInfo(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
};

// PITCHERINBULL.
class cFEPitcherInBull : public cFEMenuScreen {
public:
    cFEPitcherInBull(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
};

// DEFENSIVEPOS.
class cFEDefensivePos : public cFEMenuScreen {
public:
    cFEDefensivePos(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
};

// PLAYERGRP.
class cFEPlayerGrp : public cFEMenuScreen {
public:
    cFEPlayerGrp(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

private:
    char mPad134[0xC]; // Not read yet.
};

// JUMBOBIO.
class cFEJumboBio : public cFEMenuScreen {
public:
    cFEJumboBio(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);
};

// DUEUP.
class cFEDueUp : public cFEMenuScreen {
public:
    cFEDueUp(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);
};

// QUICKMENULEFT and QUICKMENURIGHT.
class cFEQuickMenu : public cFEMenuScreen {
public:
    cFEQuickMenu(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

private:
    char mPad134[0x1BC]; // Not read yet.
};

// INGAMEOVERLAY.
class cFEIngameOverlay : public cFEMenuScreen {
public:
    cFEIngameOverlay(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

private:
    char mPad134[0x13C]; // Not read yet.
};

// INGAMEROSTER.
class cFEIngameRoster : public cFEMenuScreen {
public:
    cFEIngameRoster(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

private:
    char mPad134[0x114]; // Not read yet.
};

// START.
class cFEStart : public cFESaveBase {
public:
    cFEStart(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);

private:
    char mPad1D8[0x428]; // Not read yet.
};

// BACKGROUND.
class cFEBackground : public cFEMenuScreen {
public:
    cFEBackground(const char* name, bool visible, bool enabled, int x, int y, int width,
                  int height, int layer);
};

// TITLE.
class cFETitle : public cFESaveBase {
public:
    cFETitle(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);

private:
    char mPad1D8[0x2C]; // Not read yet.
};

#endif
