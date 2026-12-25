#include "common/frontend/screens/fecredits.h"

#include "common/render/native_render_api.h"
#include "common/audio/audio.h"
#include "common/frontend/fecreditsfile.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"

extern const char* lbl_806221E4; // the file with the credits
// Where on the screen the film behind the credits is.
extern float lbl_806221E8;
extern float lbl_806221EC;
extern float lbl_806221F0;
extern float lbl_806221F4;

// Reads the file with all the names. Nothing scrolls until the screen is told to.
cFECredits::cFECredits(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mFile = 0;
    mHeading = 0;
    mNavBar = 0;
    mPersonCell = 0;
    mSongCell = 0;
    mCategory1Text1 = 0;
    mCategory1Text2 = 0;
    mCategory2Text3 = 0;
    mCategory2Text4 = 0;
    mRecord = 0;
    mTextIndex = 0;
    mLineCount = 0;
    mNextFrame = 0;
    mScrolls = 0;
    mStopped = 0;
    mUnk170 = 0;
    mUnk174 = 0;
    mCanSkip = 0;
    mFile = new cFECreditsFile(lbl_806221E4);
}

// Frees the file and brings the club logos of the menus back.
cFECredits::~cFECredits() {
    if (mFile) {
        delete mFile;
        mFile = 0;
    }
    mFile = 0;
    ReloadMenuLogos();
}

// Finds everything on the screen. A widescreen picture has the film somewhere else.
void cFECredits::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (gRenderManager->GetWideAspectMode() && !gRenderManager->GetWideAspectOverride()) {
        lbl_806221E8 = 520.0f;
        lbl_806221EC = 180.0f;
        lbl_806221F0 = 680.0f;
        lbl_806221F4 = 360.0f;
    }
    mPersonCell = GetPath("PAGE/PERSONCELL")->AsGridGroup();
    mSongCell = GetPath("PAGE/SONGCELL")->AsGridGroup();
    mCategory1Text1 = GetPath("CATEGORY1/TX1")->AsText();
    mCategory1Text2 = GetPath("CATEGORY1/TX2")->AsText();
    mCategory2Text3 = GetPath("CATEGORY2/TX3")->AsText();
    mCategory2Text4 = GetPath("CATEGORY2/TX4")->AsText();
    mPersonCell->SetVisible(false);
    mSongCell->SetVisible(false);
    cFEGridGroup* grid = Get("SCROLLINGGRID", true)->AsGridGroup();
    for (int i = 0; i < MAX_LINES; i++) {
        mLines[i] = grid->GetCell(i, 0)->GetType(FEELEMENT_TEXT, true)->AsText();
        mLineRecords[i] = 0;
    }
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddBack();
    mNextFrame = cFEManager::sFrameCount + 180;
}

// Sets which text of the record comes next.
void cFECredits::SetTextIndex(int value) {
    mTextIndex = value;
}

// Goes on to the next record of the file; the last one is followed by the first.
void cFECredits::NextRecord() {
    if (mRecord + 1 >= mFile->GetCount()) {
        mRecord = 0;
        mTextIndex = 0;
    } else {
        mRecord++;
        mTextIndex = 0;
    }
}

// Moves the old title of the page out and the new one in, and then shows the people or the songs
// that follow it.
void cFECredits::ShowCategory(cFECreditsRecord* record) {
    FindAnim("CATEGORYIN")->Start();
    FindAnim("CATEGORYOUT")->Start();
    mCategory2Text3->SetText(mCategory1Text1->GetText());
    mCategory2Text4->SetText(mCategory1Text2->GetText());
    mCategory1Text1->SetText(record->GetText(0));
    mCategory1Text2->SetText(record->GetText(0));
    NextRecord();
    cFECreditsRecord* next = GetRecord(mRecord);
    if (!next->IsCategory()) {
        if (next->IsPerson() || next->IsHeading())
            ShowPeople(next);
        else if (next->IsSong())
            ShowSongs(next);
    }
}

// Fills the page with people. When a group goes on from the page before, its heading is repeated,
// and a heading with room for no more than one person below it waits for the next page.
void cFECredits::ShowPeople(cFECreditsRecord* record) {
    cFEGroup* cell;
    cFEText* text;
    int count = 0;
    int row = 0;
    int rows = mPersonCell->GetCellRowCount();
    if (record->IsPerson()) {
        unsigned short heading[400];
        unsigned short format[100];
        USTR_frombytes(format, (const unsigned char*)"%s Cont.");
        row = 1;
        count = 1;
        USTR_sprintf(heading, format, mHeading->GetText(0));
        cell = mPersonCell->GetCell(0, 0);
        text = cell->GetType(FEELEMENT_TEXT, true)->AsText();
        text->SetText(heading);
        text->ShowColor(mHeading->GetColor());
    }
    while (row < rows) {
        if (record->IsHeading()) {
            mHeading = record;
            if (row + 2 >= rows)
                break;
        }
        count = row + 1;
        cell = mPersonCell->GetCell(row, 0);
        text = cell->GetType(FEELEMENT_TEXT, true)->AsText();
        text->SetText(record->GetText(0));
        text->ShowColor(record->GetColor());
        NextRecord();
        record = GetRecord(mRecord);
        if (!record->IsPerson() && !record->IsHeading())
            break;
        row = count;
    }
    mPersonCell->SetRowCount(count, false);
    mPersonCell->SetVisible(true);
}

// Shows one song, and a second one below an empty line if it fits.
void cFECredits::ShowSongs(cFECreditsRecord* record) {
    int row = 0;
    int rows = mSongCell->GetCellRowCount();
    if (ShowSong(record, mSongCell, &row)) {
        record = GetRecord(mRecord);
        if (record->IsSong() && row < rows) {
            mSongCell->GetCell(row, 0)->GetType(FEELEMENT_TEXT, true)->AsText()->SetText(" ");
            row++;
            mSongCell->SetRowCount(row, false);
            ShowSong(record, mSongCell, &row);
        }
    }
}

// Writes the texts of a song below each other from a row on, the title in its own font and color,
// and moves the row behind them. Returns false when they do not fit.
bool cFECredits::ShowSong(cFECreditsRecord* record, cFEGridGroup* grid, int* row) {
    cFEGroup* cell;
    int rows = grid->GetCellRowCount();
    int count = record->GetTextCount();
    if (rows - *row < count)
        return false;
    cell = grid->GetCell(*row, 0);
    cFEText* text = cell->GetType(FEELEMENT_TEXT, true)->AsText();
    text->SetText(record->GetText(0));
    text->ShowColor(record->GetColor());
    text->SetFont(record->GetFont());
    int i;
    for (i = 1; i < count; i++) {
        cell = grid->GetCell(i + *row, 0);
        text = cell->GetType(FEELEMENT_TEXT, true)->AsText();
        text->SetText(record->GetText(i));
        text->ShowColor(record->GetSecondColor());
    }
    *row = i + *row;
    grid->SetRowCount(*row, false);
    grid->SetVisible(true);
    NextRecord();
    return true;
}

// Shows a page that has no title of its own.
void cFECredits::ShowRecord(cFECreditsRecord* record) {
    if (record->IsPerson() || record->IsHeading())
        ShowPeople(record);
    else if (record->IsSong())
        ShowSongs(record);
}

// Takes the lines away that have left at the top, and writes the next record on the free ones.
void cFECredits::AddLines() {
    bool isDone = true;
    int count = mLineCount;
    for (int i = 0; i < count; i++) {
        if (mLines[0]->mY < 50)
            DropFirstLine();
    }
    if (mLineCount < MAX_LINES) {
        cFECreditsRecord* record = GetRecord(mRecord);
        int index = mTextIndex;
        if (record->IsCategory()) {
            cFEText* line = AddLine(record);
            if (line) {
                line->SetFont(record->GetFont());
                line->SetText(record->GetText(index));
            }
        } else if (record->IsPerson() || record->IsHeading()) {
            while (index < record->GetTextCount()) {
                cFEText* line = AddLine(record);
                if (line) {
                    line->SetFont(record->GetFont());
                    line->SetText(record->GetText(index++));
                } else {
                    isDone = false;
                    SetTextIndex(index);
                    break;
                }
            }
        }
        if (isDone)
            NextRecord();
    }
}

// Takes the next free line for a text of a record, 0 if there is none.
cFEText* cFECredits::AddLine(cFECreditsRecord* record) {
    if (mLineCount + 1 < MAX_LINES) {
        mLineRecords[mLineCount] = record;
        cFEText* line = mLines[mLineCount];
        mLineCount++;
        return line;
    }
    return 0;
}

// Puts the first line back below the screen, to be used again as the last one.
void cFECredits::DropFirstLine() {
    cFEText* line = mLines[0];
    line->SetY(420);
    mLines[0] = 0;
    for (int i = 0; i < MAX_LINES - 1; i++) {
        mLineRecords[i] = mLineRecords[i + 1];
        mLines[i] = mLines[i + 1];
    }
    mLineRecords[MAX_LINES - 1] = 0;
    mLines[MAX_LINES - 1] = line;
    mLineCount--;
}

// Keeps the film going, and turns the page every three seconds, or moves the lines up when they
// scroll. A line waits until the one above it has made room.
void cFECredits::Update() {
    cFEMenuScreen::Update();
    cFEMoviePlayer::Get()->mOnFinished = PlayFilm;
    mCanSkip = 1;
    cFEMoviePlayer::Get()->Play(8, 0);
    cFEMoviePlayer::Get()->SetWindow(lbl_806221E8, lbl_806221EC, lbl_806221F0, lbl_806221F4);
    cFEScreenAnim* enter = FindAnim("ENTER");
    if (!mStopped && !enter->mPlaying && mEnabled) {
        mNavBar->Add(3, 14841);
        mNavBar->Add(0, 14840);
        if (cFEManager::sFrameCount >= mNextFrame) {
            mNextFrame = cFEManager::sFrameCount + 180;
            if (mScrolls) {
                int bottom = 0;
                AddLines();
                for (int i = 0; i < mLineCount; i++) {
                    cFEText* line = mLines[i];
                    int y = line->mY;
                    int height = line->mHeight;
                    int top = y - 3;
                    if (top < bottom)
                        break;
                    bottom = top + height + mLineRecords[i]->GetSpacing();
                    y = top;
                    line->SetY(y);
                }
            } else {
                ShowNextPage();
            }
        }
    }
}

// Shows as much of the file as fits, from the next record on.
void cFECredits::ShowNextPage() {
    mPersonCell->SetVisible(false);
    mSongCell->SetVisible(false);
    cFECreditsRecord* record = GetRecord(mRecord);
    if (record->IsCategory())
        ShowCategory(record);
    else
        ShowRecord(record);
}

// Stops the film behind the credits and leaves the screen.
bool cFECredits::OnBack(int pad) {
    cFEMoviePlayer::Get()->mOnFinished = 0;
    cFEMoviePlayer::Get()->Play(-1, 1);
    cFEMoviePlayer::Get()->ResetWindow();
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Turns the page by hand, which then stays for three seconds.
bool cFECredits::OnAccept(int pad) {
    if (mCanSkip) {
        ShowNextPage();
        FrontendAudio::Get()->Play(163);
        mNextFrame = cFEManager::sFrameCount + 180;
    }
    return true;
}

// Takes the button and does nothing with it.
bool cFECredits::OnButton2(int pad) {
    return true;
}

// Stops the pages and lets them go on again.
bool cFECredits::OnButton3(int pad) {
    if (mCanSkip) {
        if (mStopped) {
            mNavBar->Add(3, 14841);
            mStopped = 0;
        } else {
            mNavBar->Add(3, 14494);
            mStopped = 1;
        }
        FrontendAudio::Get()->Play(163);
    }
    return true;
}

// Plays the film behind the credits, and again each time it is over.
void cFECredits::PlayFilm() {
    cFEMoviePlayer::Get()->Play(-1, 1);
    cFEMoviePlayer::Get()->mOnFinished = PlayFilm;
    cFEMoviePlayer::Get()->Play(8, 0);
    cFEMoviePlayer::Get()->SetWindow(lbl_806221E8, lbl_806221EC, lbl_806221F0, lbl_806221F4);
}

// A record of the file with the credits.
inline cFECreditsRecord* cFECredits::GetRecord(int index) {
    return mFile->GetRecord(index);
}
