// fefplayerprogress.h: FPLAYERPROGRESS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPlayerProgress for that name.
#ifndef FEFPLAYERPROGRESS_H
#define FEFPLAYERPROGRESS_H

#include "common/database/picklist.h"
#include "common/frontend/screens/fesimprogress.h"

class cDatabaseTableManager;
class cFENavBar;
class cFEPlayerInfoBar;
class cFEShape;
class cFEShapeList;

// What a player was rated at one moment, to compare with later.
class cPlayerSnapshot {
public:
    enum { NUM_RATINGS = 6, NUM_PITCHES = 5, STAMINA = 5 };

    void SetPlayer(unsigned int player) { mPlayer = player; }
    unsigned int GetPlayer() const { return mPlayer; }
    void SetOverall(float overall);
    float GetOverall() const;
    // For a pitcher the ratings of his pitches and his stamina. For the others the power, contact
    // and speed against each kind of pitcher.
    void SetRating(int index, int rating);
    unsigned char GetRating(int index) const;
    // The type of each of a pitcher's pitches.
    void SetPitchType(int pitch, int type);
    unsigned char GetPitchType(int pitch) const;
    // Reads the ratings that a player has now.
    void Read(const cDatabaseTableManager* database, unsigned int player);

private:
    unsigned int mPlayer;
    short mOverall; // in thousandths
    unsigned char mRatings[NUM_RATINGS];
    unsigned char mPitchTypes[NUM_PITCHES];
};

// Plays spring training and shows how each player of the organization has changed in it.
class cFEFPlayerProgress : public cFESimProgress {
public:
    cFEFPlayerProgress(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);
    virtual ~cFEFPlayerProgress() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    void StartTraining();
    int FindSnapshot(unsigned int player);
    void ListPlayers();
    void UpdateInfoButton();
    void ShowPlayer(unsigned int player);
    void OpenInfo();
    void CloseInfo();
    void SortPlayers();
    static void OnTrainingEnd(int cancelled, int value);

private:
    // What the buttons of the navigation bar do.
    enum eCommand { COMMAND_OPEN_INFO, COMMAND_CLOSE_INFO, COMMAND_SORT };
    // The arrow beside a player's rating.
    enum eChange { CHANGE_BETTER, CHANGE_NONE, CHANGE_WORSE };
    enum { MAX_PLAYERS = 126 };

    cFEPlayerInfoBar* mPlayerInfoBar;
    cFESimProgress* mSimProgress;
    cFENavBar* mNavBar;
    cFEGroup* mPlayerInfo;
    cFEText* mName;
    cFEShape* mFace;
    cFEGridGroup* mStats;
    cFEGridGroup* mProgression;
    cFEShapeList* mTeamLogo;
    unsigned int mOrganization;
    int mSortColumn; // the column the players are sorted by, -1 for none yet
    bool mSortDescending;
    cPlayerSnapshot mSnapshots[MAX_PLAYERS]; // how they were before
    cPickListOf<int, 250> mPlayers;
};

#endif
