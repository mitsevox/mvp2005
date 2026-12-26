// fefticker.h: FTICKER, one of the menu screens. The factory (0x800BCF98) builds cFEFTicker for
// that name.
#ifndef FEFTICKER_H
#define FEFTICKER_H

#include "common/frontend/fescreen.h"

class cFEText;

// The line of news that runs across the franchise screens.
class cFEFTicker : public cFEMenuScreen {
public:
    // What the line tells. The last two take turns.
    enum eTopic {
        TOPIC_TEST = -1, // only digits; nothing asks for it
        TOPIC_NONE,
        TOPIC_TRANSACTIONS = 2,
        TOPIC_GAMES
    };

    cFEFTicker(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExited();
    virtual void OnTopBarChange(int value, int value2);

    // Collects the news of one topic for the line.
    void SetTopic(int topic);
    void SetStopped(int stopped) { mStopped = stopped; }
    int IsStopped() const { return mStopped; }

private:
    enum {
        MAX_NEWS = 5, // of each kind of transaction
        MAX_GAMES = 20,
        MAX_TEXT = 2000
    };

    int mTopic;
    int mStopped;
    cFEText* mScrollText;
    unsigned short mText[MAX_TEXT];
    float mTextWidth;
    int mTextX; // where the line is now
};

#endif
