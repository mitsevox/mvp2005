#include "common/frontend/screens/fesavesys.h"

#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fesmartoptions.h"
#include "common/frontend/screens/fetkeyboard.h"
#include "common/database/databaselocale.h"
#include "common/audio/audio.h"
#include "common/memorycard/recordcallbackdriver.h"
#include "common/audio/volumes.h"

// Takes over what is to be done and starts the driver.
cFESaveSys::cFESaveSys(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer)
    : cFESaveBase(name, visible, enabled, x, y, width, height, layer, false), mNextScreen(0),
      mFiles(0), mKeyboard(0), mIsTyping(0), mIsLeaving(0) {
    cFEScreenData* data = &cFESettings::Get()->mData;
    mAction = data->mUnk4C4;
    mSections = data->mUnk4C8;
    mUnk2C = data->mUnk4CC;
    const unsigned short* fileName = data->mUnk4D0;
    USTR_strcpy(mFileName, fileName);
    SetUpDriver();
    Prepare();
    if (mAction == ACTION_SAVE_NAMED)
        mAction = ACTION_SAVE;
    else if (mAction == ACTION_LOAD_NAMED)
        mAction = ACTION_LOAD;
    if (mAction == ACTION_SAVE)
        WriteData();
    mDriver->QueueTextRequest(mAction, mSections, fileName, "Save Game");
}

// The keyboard belongs to the layout.
cFESaveSys::~cFESaveSys() {
    mKeyboard = 0;
}

// Finds the parts of the layout and the keyboard, which asks for the name of a file.
void cFESaveSys::OnEnter() {
    cFESaveBase::OnEnter();
    ShowTitle();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mKeyboard = (cFETKeyboard*)cFEManager::Get()->FindScreen("TKEYBOARD");
    mKeyboard->SetMaxLength(10);
    mKeyboard->SetDoneCallback(OnNameTyped);
    mKeyboard->SetCancelCallback(OnTypingCancelled);
    mFiles = Get("FILETABLE", true)->AsGridGroup();
    mFiles->SetHighlightsRow(true);
    mNavBar->Attach(this);
    if (!cFESettings::Get()->mData.mUnk4E8)
        mNavBar->AddBack();
    else
        mNavBar->Add(1, 1594);
    mNavBar->Add(0, 6666);
    mNavBar->SetEnabled(true);
    Show(0);
    StopTyping();
}

// Shows what the driver has to say, and uses what was loaded once it is done.
void cFESaveSys::Update() {
    cFEMenuScreen::Update();
    cTextRecordSource* source = mDriver->RebuildTextSource();
    if (mDriver->NeedsRestart()) {
        mDriver->Restart();
        if (mKeyboard->IsVisible())
            mKeyboard->OnBack(0);
    }
    if (source) {
        if (source->HasText()) {
            CloseQuestion();
            StopTyping();
            if (source->GetMode() == cTextRecordSource::MODE_QUESTION) {
                Show(0);
                mFiles->SetHighlighted(false);
                Ask(source);
            } else if (source->GetMode() == cTextRecordSource::MODE_NAME) {
                Show(0);
                mFiles->SetHighlighted(false);
                AskForName(source);
            } else {
                Show(source);
            }
        }
        if (source->GetMode() == cTextRecordSource::MODE_DONE) {
            SetUnk130(1);
            cFESettings::Get()->mData.mUnk4F0 = 1;
            if (mAction == ACTION_LOAD) {
                ReadData();
                Proceed();
                if (mSections & SECTION_OPTIONS) {
                    cGameSettings* settings = lbl_8061930C->GetSavedGameOptions();
                    FrontendAudio* audio = FrontendAudio::Get();
                    audio->SetGroupVolume(
                        VOLUME_GROUP_COMMENTARY,
                        settings->mVolumes.GetVolume(VOLUME_GROUP_COMMENTARY) / 255.0f, true);
                    audio->SetGroupVolume(VOLUME_GROUP_MUSIC,
                                          settings->mVolumes.GetVolume(VOLUME_GROUP_MUSIC) / 255.0f,
                                          true);
                    audio->SetGroupVolume(
                        VOLUME_GROUP_SOUNDS,
                        settings->mVolumes.GetVolume(VOLUME_GROUP_SOUNDS) / 255.0f, true);
                    audio->SetGroupVolume(
                        VOLUME_GROUP_FRONTEND,
                        settings->mVolumes.GetVolume(VOLUME_GROUP_FRONTEND) / 255.0f, true);
                    audio->SetGroupVolume(VOLUME_GROUP_CROWD,
                                          settings->mVolumes.GetVolume(VOLUME_GROUP_CROWD) / 255.0f,
                                          true);
                    audio->SetSongs(settings->mSongs);
                    SetOptionsKept(1);
                }
            } else {
                if (mAction == ACTION_DELETE && mSections == SECTIONS_SETTINGS) {
                    cGameSettings* settings = lbl_8061930C->GetSavedGameOptions();
                    FrontendAudio* audio = FrontendAudio::Get();
                    settings->Reset(1);
                    audio->SetGroupVolume(
                        VOLUME_GROUP_COMMENTARY,
                        settings->mVolumes.GetVolume(VOLUME_GROUP_COMMENTARY) / 255.0f, true);
                    audio->SetGroupVolume(VOLUME_GROUP_MUSIC,
                                          settings->mVolumes.GetVolume(VOLUME_GROUP_MUSIC) / 255.0f,
                                          true);
                    audio->SetGroupVolume(
                        VOLUME_GROUP_SOUNDS,
                        settings->mVolumes.GetVolume(VOLUME_GROUP_SOUNDS) / 255.0f, true);
                    audio->SetGroupVolume(
                        VOLUME_GROUP_FRONTEND,
                        settings->mVolumes.GetVolume(VOLUME_GROUP_FRONTEND) / 255.0f, true);
                    audio->SetGroupVolume(VOLUME_GROUP_CROWD,
                                          settings->mVolumes.GetVolume(VOLUME_GROUP_CROWD) / 255.0f,
                                          true);
                    audio->SetSongs(settings->mSongs);
                }
                if ((mSections & SECTION_PROFILE) && mAction == ACTION_SAVE) {
                    cDatabaseTableManager* database = lbl_8061930C;
                    database->ClearStoredRowDirty(database->GetStoredReplacementRow());
                    lbl_8061930C->SetStoredReplacementRow(-1);
                }
                if (mAction == ACTION_DELETE && mSections == SECTION_PROFILE) {
                    cDatabaseTableManager* database = lbl_8061930C;
                    unsigned int count = database->GetStoredRowCount();
                    for (unsigned int i = 0; i < count; ++i) {
                        if (USTR_strcmp((const unsigned short*)database->GetRow(i), mPickedName) ==
                            0) {
                            database->MarkStoredRowDirty(i);
                            if (database->GetSelectedStoredRow() == (int)i)
                                database->SetSelectedStoredRow(-1);
                            break;
                        }
                    }
                }
                GoTo("CANCEL");
            }
        }
        if (source->GetMode() == cTextRecordSource::MODE_STOPPED) {
            if (!mIsLeaving)
                SetUnk130(1);
            int action = cFESettings::Get()->mData.mUnk4C4;
            cFESettings::Get()->mData.mUnk4F0 = 0;
            if (action == ACTION_LOAD_NAMED)
                GoTo("BACK");
            else
                GoTo("CANCEL");
        }
    }
}

// Picks the selected file.
bool cFESaveSys::OnAccept(int pad) {
    cFESettings::Get()->mData.mUnk4E8 = 0;
    return PickFile();
}

// Has the driver stop.
bool cFESaveSys::OnBack(int pad) {
    cFESettings::Get()->mData.mUnk4E8 = 0;
    mDriver->QueueEmptySourceIfDue();
    FrontendAudio::Get()->Play(160);
    mIsLeaving = 1;
    return true;
}

// Moves the selection.
bool cFESaveSys::OnUp(int pad) {
    mFiles->OnUp();
    return true;
}

// The selection stops.
bool cFESaveSys::OnUpReleased(int pad) {
    mFiles->OnUpReleased();
    return true;
}

// Moves the selection.
bool cFESaveSys::OnDown(int pad) {
    mFiles->OnDown();
    return true;
}

// The selection stops.
bool cFESaveSys::OnDownReleased(int pad) {
    mFiles->OnDownReleased();
    return true;
}

// Picks the file under the pointer.
bool cFESaveSys::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mFiles)
        PickFile();
    return false;
}

// The way out that GoTo has chosen.
void cFESaveSys::GetNextScreen(char* name) {
    name[0] = 0;
    strcpy(name, mNextScreen);
}

// Hands the name of a new file to the driver.
void cFESaveSys::OnNameTyped(const unsigned short* text) {
    cFESaveSys* screen = (cFESaveSys*)cFEManager::Get()->FindScreen("SAVESYS");
    screen->StopTyping();
    screen->mDriver->SubmitInputText(text);
}

// Tells the driver that there will be no name.
void cFESaveSys::OnTypingCancelled() {
    cFESaveSys* screen = (cFESaveSys*)cFEManager::Get()->FindScreen("SAVESYS");
    screen->StopTyping();
    screen->mDriver->SubmitInputText(0);
}

// The title says what is done, and with which data.
void cFESaveSys::ShowTitle() {
    const unsigned short* action = 0;
    switch (mAction) {
    case ACTION_LOAD:
        action = lbl_8061977C->GetText(1561);
        break;
    case ACTION_SAVE:
        action = lbl_8061977C->GetText(1560);
        break;
    case ACTION_DELETE:
        action = lbl_8061977C->GetText(1562);
        break;
    case ACTION_UNK3:
        action = lbl_8061977C->GetText(1544);
        break;
    }
    unsigned short text[32];
    unsigned short format[32];
    USTR_frombytes(format, (const unsigned char*)"%s %s");
    USTR_sprintf(text, format, action, mFileName);
    Get("TITLE", true)->AsText()->SetText(text);
    PlaceTitle(Get("TITLE", true)->AsText(), Get("UNDERSCORE", true)->AsShape());
}

// Shows a message of the driver with its list of files, or neither.
void cFESaveSys::Show(cTextRecordSource* source) {
    ShowMessage(source, Get("MESSAGE", true)->AsText());
    ShowFiles(source, mFiles, true);
}

// Shows the message.
void cFESaveSys::ShowMessage(cTextRecordSource* source, cFEText* text) {
    if (source)
        text->SetText(source->GetText());
    else
        text->SetText(" ");
}

// Fills the list. A file that cannot be picked is switched off. The highlight is set anew when the
// files have changed, and the selection when a file was switched on or off or the row is gone.
void cFESaveSys::ShowFiles(cTextRecordSource* source, cFEGridGroup* grid, bool isHighlighted) {
    int count = source ? source->CountRecords() : 0;
    bool isChanged = false;
    bool isMoved = false;
    if (source) {
        int cellRowCount = grid->GetCellRowCount();
        int row = grid->GetRow();
        int oldCount = grid->GetRowCount();
        for (int i = 0; i < count; ++i)
            mTags[i] = source->GetRecord(i)->GetTag();
        if (count != oldCount) {
            if (count < oldCount && count > 0) {
                grid->SetRowCount(0, false);
                grid->Init();
            }
            grid->SetRowCount(count, false);
            grid->Init();
            isChanged = true;
        }
        if (count > 0) {
            for (int i = 0; i < count; ++i) {
                const unsigned short* text = source->GetRecord(i)->GetText();
                if (!isChanged &&
                    USTR_strcmp(grid->GetCellText(i, 0, FEELEMENT_TEXT_BUTTON), text) != 0)
                    isChanged = true;
                grid->SetVisible(true);
                grid->SetCellText(i, 0, text, FEELEMENT_TEXT_BUTTON);
                if (source->GetRecord(i)->GetTag() == -1 && grid->IsCellEnabled(i, 0)) {
                    grid->SetCellEnabled(i, 0, false);
                    isMoved = true;
                } else if (source->GetRecord(i)->GetTag() != -1 && !grid->IsCellEnabled(i, 0)) {
                    grid->SetCellEnabled(i, 0, true);
                    isMoved = true;
                }
            }
        }
        if (row >= count || row < 0) {
            row = 0;
            isMoved = true;
        }
        if (isMoved && count > 0)
            grid->SetRow(row);
    } else {
        grid->SetRowCount(count, false);
        grid->Init();
        isChanged = true;
    }
    if (isChanged)
        grid->SetHighlighted(isHighlighted);
}

// Tells the driver which file was picked and keeps the first word of its name.
bool cFESaveSys::PickFile() {
    int row = mFiles->GetRow();
    int count = mFiles->GetRowCount();
    if (count > 0 && row >= 0 && row < count) {
        FrontendAudio::Get()->Play(157);
        mDriver->Answer(mTags[row]);
        const unsigned short* text =
            mFiles->GetSelectedCell()->Get("TB1", true)->AsText()->GetText();
        int length = USTR_findchar(text, ' ');
        USTR_strncpy(mPickedName, text, length > 8 ? 8 : length);
        mPickedName[length > 8 ? 8 : length] = 0;
        return true;
    }
    return false;
}

// Goes on after loading: into the season that was loaded, or back.
void cFESaveSys::Proceed() {
    mNextScreen = "PROCEED";
    if (mSections & SECTIONS_SEASON) {
        if (!mUnk2C)
            cFESettings::Get()->mData.SetUnk600(0);
        GoTo("PROCEED");
    } else {
        GoTo("CANCEL");
    }
}

// Opens the keyboard with the name that the driver proposes.
void cFESaveSys::AskForName(cTextRecordSource* source) {
    SetEnabled(false);
    mKeyboard->Start(cFETKeyboard::ALLOW_LETTERS | cFETKeyboard::ALLOW_DIGITS, false, 0);
    if (source && source->CountRecords())
        mKeyboard->SetText(source->GetRecord(0)->GetText());
    mIsTyping = 1;
}

// Closes the keyboard.
void cFESaveSys::StopTyping() {
    if (mIsTyping) {
        SetEnabled(true);
        mKeyboard->SetEnabled(false);
        mKeyboard->SetVisible(false);
        mIsTyping = 0;
    }
}

// The driver is told the name of the user's profile when that is what gets saved or when the settings
// have the name already, and what kind of data to expect.
void cFESaveSys::SetUpDriver() {
    if ((mAction == ACTION_SAVE && mSections == SECTION_PROFILE) || mAction == ACTION_SAVE_NAMED ||
        mAction == ACTION_LOAD_NAMED) {
        const unsigned short* profile = (const unsigned short*)cFESettings::Get()->mData.mUnk4E0;
        mDriver->SetInputText(profile);
    } else {
        cFESettings::Get()->mData.mUnk4E0 = 0;
        mDriver->SetInputText(0);
    }
    if (mSections == SECTIONS_SETTINGS)
        mDriver->SetIsOptions(1);
    if ((mSections & SECTIONS_SEASON) && mAction == ACTION_LOAD)
        mDriver->SetIsSeasonLoad(1);
}

// Leaves by one of the ways out of the screen.
void cFESaveSys::GoTo(const char* name) {
    mNextScreen = name;
    cFEManager::Get()->GoToNextScreen(this);
}
