#include "common/frontend/screens/fesportstrax.h"

#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/clamp.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/season.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "gamelib/corelib/libnodelinks.h"
#include "common/audio/audio.h"
#include "common/input/controllers.h"

#include <string.h>

// The names of the songs, as text ids.
static const int sSongNames[] = {14181, 14184, 14187, 14190, 14193, 14196, 14199,
                                 14202, 14205, 14208, 14211, 14214, 14217};

// The first banner of the program has nothing yet to go on from.
int cFESportstrax::sIsFirst = 1;
cFESportstrax* cFESportstrax::sInstance = 0;

// What is left to show of a song. The banner can be built again meanwhile.
struct cSongState {
    int mSong;      // 0x00 its id: the ids of gSongIds (audio.h) count from 1
    int mIsNew;     // 0x04 it has just started
    int mIsOver;    // 0x08 the banner has been up long enough
    int mUnkC;      // 0x0C unused
    int mShowFrame; // 0x10 the frame of the front end from which the banner is up
    int mHideFrame; // 0x14 and until which
    int mCanSkip;   // 0x18
};
static cSongState sSong;

// The banner, or 0 when there is none.
cFESportstrax* cFESportstrax::GetInstance() {
    return sInstance;
}

// Listens for the songs that start. The first banner of the program takes the one that plays now.
cFESportstrax::cFESportstrax(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    sInstance = this;
    mUnk158 = 0;
    ConnectLibNodes(this, SongPlayer::Get());
    if (sIsFirst) {
        int song = SongPlayer::Get()->GetCurrentSongId();
        if (song)
            sSong.mIsNew = SongPlayer::Get()->IsSongOn(song - 1) ? 1 : 0;
        else
            sSong.mIsNew = 0;
        SetSong(song);
        mSongChanged = 0;
        sSong.mIsOver = 1;
        sSong.mShowFrame = -1;
        sSong.mHideFrame = -1;
        sSong.mCanSkip = 1;
        sIsFirst = 0;
    }
}

// Fills in the song and puts the banner where the player left it.
void cFESportstrax::Init() {
    cFEMenuScreen::Init();
    SetVisible(false);
    mAll = Get("ALL", true)->AsGroup();
    mHomeX = mAll->mX;
    mHomeY = mAll->mY;
    mAll->Get("BAND", true)->AsTextList()->SetIndex(sSong.mSong - 1);
    unsigned short text[50];
    USTR_frombytes(text, (const unsigned char*)"");
    AppendText(text, "\"");
    AppendText(text, lbl_8061977C->GetText(sSongNames[sSong.mSong - 1]));
    AppendText(text, "\"");
    mAll->Get("SONGNAME", true)->AsText()->SetText(text);
    mAll->Get("ALBUMNAME", true)->AsTextList()->SetIndex(sSong.mSong - 1);
    if (!IsShowing() || cFEManager::sFrameCount <= sSong.mShowFrame)
        SetVisible(false);
    else
        Unk801431A4();
    cGameSettings* settings = lbl_806192E0->mGames[0]->GetSettings();
    int x = settings->mSongBannerPosition[0];
    int y = settings->mSongBannerPosition[1];
    if (x >= 15 && x <= 625)
        mAll->SetX(x);
    if (y >= 8 && y <= 472)
        mAll->SetY(y);
}

// Stays hidden when the banner has been up already.
void cFESportstrax::OnEnter() {
    cFEMenuScreen::OnEnter();
    if (!IsShowing())
        SetVisible(false);
}

// Slides the banner in when a song starts and out again seven seconds later, and moves it with the
// right sticks of the controllers.
void cFESportstrax::Update() {
    int x = mAll->mX;
    int y = mAll->mY;
    mAll->SetX(mHomeX);
    mAll->SetY(mHomeY);
    cFEMenuScreen::Update();
    mAll->SetX(x);
    mAll->SetY(y);
    bool isNew = false;
    if (sSong.mIsNew) {
        isNew = true;
        sSong.mIsNew = 0;
        sSong.mShowFrame = cFEManager::sFrameCount;
        sSong.mHideFrame = cFEManager::sFrameCount + 420;
        sSong.mIsOver = 0;
    }
    if (IsShowing()) {
        cFEScreen* unplugged = cFEManager::Get()->FindScreen("UNPLUGGEDCTRL");
        if (!unplugged || !unplugged->IsVisible()) {
            float moveX = 0.0f;
            float moveY = 0.0f;
            int countX = 0;
            int countY = 0;
            for (int i = 0; i < 4; ++i) {
                if (CheckControllerAvailable(i, 0)) {
                    float stickY = ReadControllerValue(i, 52);
                    float stickX = ReadControllerValue(i, 53);
                    if (!IsControllerControlActive(i, 26)) {
                        stickY = 0.0f;
                        stickX = 0.0f;
                    }
                    if (stickY != 0.0f) {
                        moveY += stickY;
                        ++countY;
                    }
                    if (stickX != 0.0f) {
                        moveX += stickX;
                        ++countX;
                    }
                }
            }
            if (countY > 0) {
                moveY /= countY;
                int top = mAll->mY + (int)(moveY * 30.0f);
                int bottom = 472 - mAll->mHeight;
                if (top > bottom)
                    top = bottom;
                else if (top < 8)
                    top = 8;
                mAll->SetY(top);
            }
            if (countX > 0) {
                moveX /= countX;
                int left = mAll->mX + (int)(moveX * 30.0f);
                int right = 625 - mAll->mWidth;
                if (left > right)
                    left = right;
                else if (left < 15)
                    left = 15;
                mAll->SetX(left);
            }
        }
        if (cFEManager::sFrameCount > sSong.mHideFrame) {
            Finish();
            cFEScreenAnim* hide = FindAnim("HIDE");
            if (!hide->mPlaying && IsVisible()) {
                if (cSeason::Get()->mState == SEASON_RUNNING)
                    SetVisible(false);
                else
                    hide->Start();
            }
        } else if (cFEManager::sFrameCount >= sSong.mShowFrame) {
            cFEScreenAnim* hide = FindAnim("HIDE");
            if (hide->mPlaying) {
                hide->Finish();
                SetVisible(false);
            }
            Get("SPORTSTRAXBOX", true)
                ->AsGroup()
                ->Get("BAND", true)
                ->AsTextList()
                ->SetIndex(sSong.mSong - 1);
            unsigned short text[50];
            USTR_frombytes(text, (const unsigned char*)"");
            AppendText(text, "\"");
            AppendText(text, lbl_8061977C->GetText(sSongNames[sSong.mSong - 1]));
            AppendText(text, "\"");
            Get("SPORTSTRAXBOX", true)->AsGroup()->Get("SONGNAME", true)->AsText()->SetText(text);
            Get("SPORTSTRAXBOX", true)
                ->AsGroup()
                ->Get("ALBUMNAME", true)
                ->AsTextList()
                ->SetIndex(sSong.mSong - 1);
            if (mSongChanged) {
                Unk801431A4();
                mSongChanged = 0;
            }
            if (lbl_8061930C->GetSavedGameOptions()->GetVolume(VOLUME_GROUP_MUSIC) > 0.0f) {
                cFEScreenAnim* show = FindAnim("SHOW");
                if (isNew && !show->mPlaying) {
                    if (!IsVisible()) {
                        if (cSeason::Get()->mState == SEASON_RUNNING)
                            FindAnim("INSTANTSHOW")->Start();
                        else
                            show->Start();
                    }
                }
                if (!IsVisible())
                    SetVisible(true);
            }
        }
    } else if (IsVisible() && !FindAnim("HIDE")->mPlaying) {
        SetVisible(false);
    }
}

// Keeps the place of the banner.
void cFESportstrax::OnExit() {
    OnExited();
    cFEMenuScreen::OnExit();
}

// Keeps the place of the banner for the next menu.
void cFESportstrax::OnExited() {
    cGameSettings* settings = lbl_806192E0->mGames[0]->GetSettings();
    settings->SetSongBannerPosition(0, mAll->mX);
    settings->SetSongBannerPosition(1, mAll->mY);
    mUnk158 = 0;
    mUnk14C = 0;
    mUnk150 = 0;
}

// Skips to the next song, two seconds after the last one started at the earliest.
bool cFESportstrax::Unk1F0(int pad) {
    if (CanSkip() && cFEManager::sFrameCount >= sSong.mHideFrame - 300) {
        cFEScreen* unplugged = cFEManager::Get()->FindScreen("UNPLUGGEDCTRL");
        if (!unplugged || !unplugged->IsVisible()) {
            if (FrontendAudio::Get()->GetGroupVolume(VOLUME_GROUP_MUSIC) > 0.0f)
                FrontendAudio::Get()->Play(157);
            SongPlayer::Get()->PlayNext(SONG_SOURCE_STREAM);
        }
    }
    return false;
}

// Never takes the pointer.
bool cFESportstrax::CheckPointer(cFEScreen* screen) {
    if (IsShowing()) {
        GetControllerBackendWord(GetId());
        return false;
    }
    return false;
}

// Leads nowhere.
void cFESportstrax::GetNextScreen(char* name) {
    strncpy(name, "", 16);
}

// The banner has been up long enough.
void cFESportstrax::Finish() {
    OnExited();
    sSong.mIsOver = 1;
}

// Whether the banner is up or about to be.
bool cFESportstrax::IsShowing() {
    return !sSong.mIsOver;
}

// Whether the player may skip a song.
int cFESportstrax::CanSkip() {
    return sSong.mCanSkip;
}

// Takes the song that starts.
void cFESportstrax::OnEvent(int event, cGameEvent* payload, int value) {
    if (event == AUDIOEVENT_NEW_FE_SONG_STARTING) {
        cNewSongEvent* song = GAME_EVENT(cNewSongEvent, payload, event);
        sSong.mIsNew = 1;
        SetSong(song->mSong);
    }
}

// Names another song from now on.
void cFESportstrax::SetSong(int song) {
    sSong.mSong = song;
    mSongChanged = 1;
}

// Does nothing in this build.
void cFESportstrax::Unk801431A4() {}
