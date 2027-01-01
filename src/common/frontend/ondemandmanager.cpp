// ondemandmanager.cpp: loads pictures for the menus from the disc. See ondemandmanager.h.
#include "common/frontend/ondemandmanager.h"

#include "common/ai/player/player.h"
#include "common/assetmanager/assetmanager.h"
#include "common/assetmanager/texturesetsource.h"
#include "common/database/databasetablemanager.h"
#include "common/frontend/femanager.h"
#include "common/frontend/feplayerdata.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "gc/exception/gameloop.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/filesys.h"
#include "realcore/realfile/hlafile.h"
#include "realcore/realfile/hlsfile.h"
#include "realcore/realfile/locatbig.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "realcore/realsystem/realsystem.h"
#include "realcore/realsystem/synctask.h"
#include "common/render/native_render_api.h"

#include <dolphin/os.h>
#include <stdio.h>
#include <string.h>

// The names of the pictures of the ballparks, by the numbers of the ballparks' files.
const char* gStadiumPictureNames[NUM_STADIUM_ASSETS] = {
    "tex", "ari", "stl", "det", "cws", "col", "cros", "la", "ana", "bos",
    "forb", "cin", "giff", "cle", "kc", "mil", "hou", "oak", "bal", "sf",
    "sd", "cit", "pit", "polo", "fla", "sea", "nym", "shib", "tor", "sprt",
    "atl", "chc", "nyy", "1a01", "ven", "1a02", "1a03", "mi14", "mi24", "fenw",
    "rfk", "texn", "arin", "stln", "detn", "cwsn", "coln", "lan", "anan", "bosn",
    "cinn", "clen", "kcn", "miln", "houn", "oakn", "baln", "sfn", "sdn", "citn",
    "pitn", "flan", "sean", "nymn", "torn", "tigr", "atln", "chcn", "nyyn", "astr",
    "min", "olym", "tb", "vete", "qual", "clev", "metr", "hira", "aaa1", "aaa2",
    "aaa3", "aa01", "aa02", "aa03", "rfkn", "venn", "cine",
};

// The picture of each ballpark's field.
static const char* sFieldNames[] = {
    "arlF", "banF", "stlF", "comF", "uscF", "corF", "croF", "dodF", "anaF", "fenF",
    "forF", "greF", "griF", "jacF", "kauF", "milF", "minF", "netF", "cmdF", "pacF",
    "petF", "citF", "pncF", "polF", "proF", "safF", "sheF", "shiF", "skyF", "spoF",
    "turF", "wriF", "yanF", "1a1F", "venF", "1a2F", "1a3F", "mi1F", "mi2F", "fecF",
    "rfkF", "arlF", "banF", "stlF", "comF", "uscF", "corF", "dodF", "anaF", "fenF",
    "greF", "jacF", "kauF", "milF", "minF", "netF", "cmdF", "pacF", "petF", "citF",
    "pncF", "proF", "safF", "sheF", "skyF", "tigF", "turF", "wriF", "yanF", "astF",
    "hubF", "olyF", "troF", "vetF", "quaF", "cleF", "metF", "hirF", "3a1F", "3a2F",
    "3a3F", "2a1F", "2a2F", "2a3F", "rfkF", "venF", "cinF",
};

// The pictures of the rewards that the player can buy, by the number of the reward: uniforms,
// players, ballparks and teams.
static const char* sRewardUniformNames[] = {
    "c096", "c009", "c077", "c002", "c089", "c007", "c067", "c005", "c076", "c003",
    "c103", "c001", "c105", "c004", "c072", "c006", "c061", "c008", "c117", "c010",
    "c118", "c015", "c109", "c014", "c085", "c011", "c097", "c018", "c091", "c013",
    "c099", "c019", "c075", "c017", "c093", "c016", "c090", "c020", "c068", "c012",
    "c087", "c026", "c070", "c023", "c104", "c027", "c115", "c032", "c078", "c021",
    "c086", "c025", "c062", "c024", "c066", "c038", "c083", "c031", "c080", "c033",
    "c035", "c084", "c058", "c092", "c030", "c107", "c022", "c064", "c037", "c102",
    "c028", "c069", "c059", "c071", "c029", "c063", "c034", "c106", "c047", "c074",
    "c036", "c111", "c049", "c094", "c040", "c098", "c041", "c073", "c046", "c048",
    "c082", "c050", "c116", "c039", "c088", "c060", "c113", "c042", "c108", "c045",
    "c079", "c051", "c065", "c055", "c110", "c057", "c114", "c056", "c081", "c053",
    "c112", "c054", "c120", "c100", "c052", "c095", "c121", "c119", "c101",
};
static const char* sRewardPlayerNames[] = {
    "cp28", "cp27", "cp59", "cp29", "cp01", "cp56", "cp30", "cp04", "cp03", "cp53",
    "cp02", "cp05", "cp60", "cp62", "cp07", "cp57", "cp08", "cp31", "cp33", "cp55",
    "cp35", "cp06", "cp11", "cp37", "cp61", "cp32", "cp13", "cp14", "cp40", "cp58",
    "cp34", "cp43", "cp39", "cp10", "cp54", "cp36", "cp38", "cp42", "cp16", "cp45",
    "cp46", "cp09", "cp17", "cp41", "cp15", "cp44", "cp51", "cp64", "cp21", "cp19",
    "cp18", "cp50", "cp48", "cp22", "cp23", "cp20", "cp47", "cp49", "cp24", "cp25",
    "cp63", "cp26", "cp52",
};
static const char* sRewardStadiumNames[] = {
    "cs02", "cs15", "cs06", "cs04", "cs09", "cs12", "cs07", "cs13", "cs16", "cs08",
    "cs03", "cs11", "cs10", "cs05", "cs01",
};
static const char* sRewardTeamNames[] = {
    "ct01", "ct02",
};

// The archive of each type of picture.
static const char* sArchivePaths[] = {
    "",
    "frontend\\portrait.big",
    "frontend\\stadiums.big",
    "frontend\\wstad.big",
    "frontend\\fields.big",
    "frontend\\awards.big",
    "frontend\\uniforms.big",
    "frontend\\logos.big",
    "frontend\\bkgnds.big",
    "frontend\\wbkgnds.big",
    "frontend\\coopplyr.big",
    "frontend\\coopteam.big",
    "frontend\\coopstad.big",
    "frontend\\coopunis.big",
    "frontend\\bpupgrad.big",
    "frontend\\bpsetup.big",
    "frontend\\bpitems.big",
    "frontend\\bpattrac.big",
    "frontend\\bpvendor.big",
    "frontend\\bppromos.big",
    "frontend\\bpticket.big",
};

// Nothing reads this one.
static int sUnusedOnDemandWord = 0;

// Set in the build for the disc of a magazine.
bool gOdmTest = false;

// The one manager and the one fader.
cOnDemandManager* cOnDemandManager::sManager = 0;
cFEPictureFader* cFEPictureFader::sFader = 0;

int LoadResourceIntoBuffer(const char* path, void* out, int limit, int archive);
int LoadResourceAsyncIntoBuffer(const char* path, void* buffer, int length);

// Starts without a picture.
cOnDemandManager::cOnDemandFile::cOnDemandFile()
{
    Reset();
}

// Leaves the memory alone; ReleaseBuffer gives it back.
cOnDemandManager::cOnDemandFile::~cOnDemandFile()
{
}

// Looks for the picture in the archive of its type before it takes any memory.
bool cOnDemandManager::cOnDemandFile::Load(int type, const char* name, cFEShape* shape,
                                           float fadeSpeed, bool async)
{
    char fileName[1024];
    char path[1024];
    int size;
    sprintf(fileName, "%s.%s", name, "gsh");
    if (type == TYPE_STADIUM && gRenderManager->GetWideAspectMode())
        sprintf(path, "%s|%s", sArchivePaths[TYPE_WIDE_STADIUM], fileName);
    else
        sprintf(path, "%s|%s", sArchivePaths[type], fileName);
    int result = FILESYS_bypassqueuefileinfo(path, 1, &size);
    bool found = false;
    if (result)
        found = true;
    if (found) {
        mType = type;
        mBufferSize = CreateBuffer(type, &mBuffer);
        Start(name, shape, fadeSpeed, async);
        return true;
    }
    if (shape && type != TYPE_FACE) {
        shape->SetTexture("", false);
        shape->SetVisible(true);
        shape->SetAlpha(1.0f);
    }
    return false;
}

// The last shape to go takes the picture with it.
void cOnDemandManager::cOnDemandFile::RemoveAllShapes()
{
    while (IsUsed() && GetShapeCount())
        RemoveShape(0);
}

// Takes the memory for the backgrounds to come.
void cOnDemandManager::cOnDemandFile::CreateBackgroundBuffer()
{
    mType = TYPE_BACKGROUND;
    mState = STATE_UNUSED_BUFFER;
    int size = cOnDemandManager::Get()->GetBufferSize(TYPE_BACKGROUND);
    mBuffer = new ((cMemHeap*)0x400) char[size];
    mBufferSize = size;
    ReportDebugMessage("cOnDemandManager::cOnDemandFile - created background buffer\n");
}

// Takes the memory for the stadiums to come.
void cOnDemandManager::cOnDemandFile::CreateStadiumBuffer()
{
    mType = TYPE_STADIUM;
    mState = STATE_UNUSED_BUFFER;
    int size = cOnDemandManager::Get()->GetBufferSize(TYPE_STADIUM);
    mBuffer = new ((cMemHeap*)0x400) char[size];
    mBufferSize = size;
    ReportDebugMessage("cOnDemandManager::cOnDemandFile - created stadium buffer\n");
}

// Loads another background into the memory that the file keeps.
void cOnDemandManager::cOnDemandFile::LoadBackground(const char* name, cFEShape* shape,
                                                     float fadeSpeed, bool async)
{
    char fileName[1024];
    char path[1024];
    int size;
    sprintf(fileName, "%s.%s", name, "gsh");
    if (gRenderManager->GetWideAspectMode())
        sprintf(path, "%s|%s", sArchivePaths[TYPE_WIDE_BACKGROUND], fileName);
    else
        sprintf(path, "%s|%s", sArchivePaths[TYPE_BACKGROUND], fileName);
    if (FILESYS_bypassqueuefileinfo(path, 1, &size)) {
        Start(name, shape, fadeSpeed, async);
    } else if (shape) {
        shape->SetTexture("", false);
        shape->SetVisible(true);
        shape->SetAlpha(1.0f);
    }
}

// Loads another stadium into the memory that the file keeps.
void cOnDemandManager::cOnDemandFile::LoadStadium(const char* name, cFEShape* shape,
                                                  float fadeSpeed, bool async)
{
    char fileName[1024];
    char path[1024];
    int size;
    if (mState == STATE_DISPLAYING && fadeSpeed < 1.0f)
        fadeSpeed = 1.0f;
    sprintf(fileName, "%s.%s", name, "gsh");
    if (gRenderManager->GetWideAspectMode())
        sprintf(path, "%s|%s", sArchivePaths[TYPE_WIDE_STADIUM], fileName);
    else
        sprintf(path, "%s|%s", sArchivePaths[TYPE_STADIUM], fileName);
    if (FILESYS_bypassqueuefileinfo(path, 1, &size)) {
        Start(name, shape, fadeSpeed, async);
    } else if (shape) {
        shape->SetTexture("", false);
        shape->SetVisible(true);
        shape->SetAlpha(1.0f);
    }
}

// Drops the background and keeps the memory.
void cOnDemandManager::cOnDemandFile::ClearBackground()
{
    while (HasBackground() && GetShapeCount())
        RemoveShape(0);
    Stop();
    strcpy(mName, "");
    mState = STATE_UNUSED_BUFFER;
    mAsync = false;
    mFileRequest = 0;
}

// Drops the stadium and keeps the memory.
void cOnDemandManager::cOnDemandFile::ClearStadium()
{
    while (HasStadium() && GetShapeCount())
        RemoveShape(0);
    Stop();
    strcpy(mName, "");
    mState = STATE_UNUSED_BUFFER;
    mAsync = false;
    mFileRequest = 0;
}

// Gives up the memory that the file kept for backgrounds or stadiums.
void cOnDemandManager::cOnDemandFile::DeleteBuffer()
{
    ScheduleDeletion();
    ReportDebugMessage("cOnDemandManager::cOnDemandFile - released buffer\n");
}

// The picture can no longer be found by its name.
void cOnDemandManager::cOnDemandFile::ScheduleDeletion()
{
    strcpy(mName, "");
    mState = STATE_SCHEDULED_FOR_DELETION;
    mDeletionDelay = 12;
}

// The place of a shape in the list, or -1.
int cOnDemandManager::cOnDemandFile::FindShape(const cFEShape* shape) const
{
    for (int index = 0; index < GetShapeCount(); index++) {
        if (HasShape(index)) {
            if (shape == GetShape(index))
                return index;
        } else if (!shape) {
            return index;
        }
    }
    return -1;
}

// A shape that is already in the list only gets the picture once more.
void cOnDemandManager::cOnDemandFile::AddShape(cFEShape* shape, float fadeSpeed)
{
    for (int index = 0; index < GetShapeCount(); index++) {
        if (HasShape(index) && shape == GetShape(index)) {
            if (GetState() != STATE_ASYNC_BUSY) {
                mState = STATE_DISPLAYING;
                shape->SetTexture(GetName(), false);
                shape->SetVisible(true);
            }
            return;
        }
    }
    mShapes[mShapeCount] = shape;
    mFadeSpeeds[mShapeCount] = fadeSpeed;
    mShapeCount++;
    int state = GetState();
    if (shape && state != STATE_ASYNC_BUSY) {
        mState = STATE_DISPLAYING;
        shape->SetTexture(GetName(), false);
        shape->SetVisible(true);
    }
}

// The shapes behind it move up. A picture that no shape shows is not needed any more.
void cOnDemandManager::cOnDemandFile::RemoveShape(int index)
{
    for (; index < GetShapeCount(); index++) {
        if (index + 1 < 9) {
            mShapes[index] = mShapes[index + 1];
            mFadeSpeeds[index] = mFadeSpeeds[index + 1];
        }
    }
    mShapeCount--;
    mShapes[mShapeCount] = 0;
    mFadeSpeeds[mShapeCount] = 1.0f;
    if (!GetShapeCount() && !IsBackground() && !IsStadium()) {
        Stop();
        ScheduleDeletion();
    }
}

// Hands a picture that has arrived to its shapes and fades them in.
void cOnDemandManager::cOnDemandFile::Update()
{
    switch (mState) {
    case STATE_NOT_USED:
    case STATE_UNUSED_BUFFER:
        break;
    case STATE_ASYNC_BUSY:
        if (ASYNCFILE_getstatus(mFileRequest) == 1) {
            ASYNCFILE_release(mFileRequest, 0, 0);
            char* picture = new ((cMemHeap*)0x400) char[mBufferSize];
            unpack(GetBuffer(), picture);
            memcpy(GetBuffer(), picture, mBufferSize);
            delete[] picture;
            gAssetManager->RegisterResourceImage(GetName(), (SHAPEFILE*)GetBuffer());
            mState = STATE_DISPLAYING;
            ShowShapes();
        }
        break;
    case STATE_DISPLAYING: {
        bool done = true;
        for (int index = 0; index < GetShapeCount(); index++) {
            if (HasShape(index)) {
                float fadeSpeed = GetFadeSpeed(index);
                cFEShape* shape = GetShape(index);
                if (shape->mType == FEELEMENT_SHAPE_LIST)
                    shape->AsShapeList()->SetFind(true);
                if (shape->GetAlpha() < 1.0f) {
                    float alpha = shape->GetAlpha() + fadeSpeed;
                    if (alpha > 1.0f)
                        alpha = 1.0f;
                    if (fadeSpeed > 0.0f)
                        shape->SetAlpha(alpha);
                    if (alpha < 1.0f && done)
                        done = false;
                }
            }
        }
        if (done)
            mState = STATE_DONE;
        break;
    }
    case STATE_DONE:
        break;
    case STATE_SCHEDULED_FOR_DELETION:
        if (mDeletionDelay > 0)
            mDeletionDelay--;
        else if (!mBuffer)
            Reset();
        else
            ReleaseBuffer();
        break;
    }
}

// A file that is not used can load any picture.
bool cOnDemandManager::cOnDemandFile::IsUsed() const
{
    return mState != STATE_NOT_USED;
}

// Such a file keeps its memory.
bool cOnDemandManager::cOnDemandFile::IsBackground() const
{
    return mType == TYPE_BACKGROUND;
}

// Such a file keeps its memory.
bool cOnDemandManager::cOnDemandFile::IsStadium() const
{
    return mType == TYPE_STADIUM;
}

// The memory still has to be given back.
bool cOnDemandManager::cOnDemandFile::IsScheduledForDeletion() const
{
    return mState == STATE_SCHEDULED_FOR_DELETION;
}

// Whether a file for backgrounds has one, or at least loads one.
bool cOnDemandManager::cOnDemandFile::HasBackground() const
{
    return mState != STATE_UNUSED_BUFFER;
}

// Whether a file for stadiums has one, or at least loads one.
bool cOnDemandManager::cOnDemandFile::HasStadium() const
{
    return mState != STATE_UNUSED_BUFFER;
}

// One of eState.
int cOnDemandManager::cOnDemandFile::GetState() const
{
    return mState;
}

// One of eType.
int cOnDemandManager::cOnDemandFile::GetType() const
{
    return mType;
}

// The name of the picture is also that of its texture.
const char* cOnDemandManager::cOnDemandFile::GetName() const
{
    return mName;
}

// How many shapes show the picture.
int cOnDemandManager::cOnDemandFile::GetShapeCount() const
{
    return mShapeCount;
}

// A picture can also be loaded without a shape.
bool cOnDemandManager::cOnDemandFile::HasShape(int index) const
{
    return mShapes[index] != 0;
}

// One of the shapes that show the picture.
cFEShape* cOnDemandManager::cOnDemandFile::GetShape(int index)
{
    return mShapes[index];
}

// The same for a file that may not be changed.
const cFEShape* cOnDemandManager::cOnDemandFile::GetShape(int index) const
{
    return mShapes[index];
}

// How much of the picture comes up each frame, for one of the shapes.
float cOnDemandManager::cOnDemandFile::GetFadeSpeed(int index) const
{
    return mFadeSpeeds[index];
}

// The memory with the picture.
void* cOnDemandManager::cOnDemandFile::GetBuffer() const
{
    return mBuffer;
}

// The number of the request with which the picture comes from the disc.
int cOnDemandManager::cOnDemandFile::GetFileRequest() const
{
    return mFileRequest;
}

// Makes the file free for another picture.
void cOnDemandManager::cOnDemandFile::Reset()
{
    strcpy(mName, "");
    mType = TYPE_NONE;
    mState = STATE_NOT_USED;
    mShapeCount = 0;
    for (int index = 0; index < 9; ++index) {
        mShapes[index] = 0;
        mFadeSpeeds[index] = 1.0f;
    }
    mAsync = false;
    mFileRequest = 0;
    mBuffer = 0;
    mBufferSize = 0;
    mDeletionDelay = 0;
}

// Reads the picture into the memory, now or while the game goes on.
void cOnDemandManager::cOnDemandFile::Start(const char* name, cFEShape* shape, float fadeSpeed,
                                            bool async)
{
    char fileName[1024];
    strcpy(mName, name);
    sprintf(fileName, "%s.%s", name, "gsh");
    if (async) {
        mAsync = true;
        mFileRequest = LoadResourceAsyncIntoBuffer(fileName, mBuffer, mBufferSize);
        mState = STATE_ASYNC_BUSY;
        AddShape(shape, fadeSpeed);
    } else {
        LoadResourceIntoBuffer(fileName, mBuffer, mBufferSize, 14);
        gAssetManager->RegisterResourceImage(mName, (SHAPEFILE*)mBuffer);
        mState = STATE_DISPLAYING;
        AddShape(shape, fadeSpeed);
        ShowShapes();
    }
}

// The graphics chip reads the picture straight from the memory.
void cOnDemandManager::cOnDemandFile::ShowShapes()
{
    DCStoreRange(mBuffer, mBufferSize);
    for (int index = 0; index < GetShapeCount(); index++) {
        if (HasShape(index)) {
            cFEShape* shape = GetShape(index);
            shape->SetTexture(GetName(), false);
            shape->SetVisible(true);
        }
    }
}

// Ends the loading, or takes the picture out of the textures.
void cOnDemandManager::cOnDemandFile::Stop()
{
    switch (GetState()) {
    case STATE_NOT_USED:
    case STATE_UNUSED_BUFFER:
        break;
    case STATE_DISPLAYING:
    case STATE_DONE:
        gAssetManager->ReleaseShapeFile(GetName(), 0);
        break;
    case STATE_ASYNC_BUSY:
        if (cOnDemandManager::Get()->IsCancelling()) {
            ASYNCFILE_release(GetFileRequest(), 0, 0);
            SYNCTASK_run(0);
        } else {
            ASYNCFILE_cancel(GetFileRequest());
            while (!ASYNCFILE_getstatus(GetFileRequest())) {
                THREAD_yield(50);
                SYNCTASK_run(0);
            }
        }
        break;
    }
}

// The memory is as big as the largest picture of the type.
int cOnDemandManager::cOnDemandFile::CreateBuffer(int type, char** buffer)
{
    int size = cOnDemandManager::Get()->GetBufferSize(type);
    switch (type) {
    case TYPE_NONE:
        break;
    case TYPE_FACE:
    case TYPE_STADIUM:
    case TYPE_FIELD:
    case TYPE_AWARD:
    case TYPE_UNIFORM:
    case TYPE_LOGO:
    case TYPE_BACKGROUND:
    case TYPE_REWARD_PLAYER:
    case TYPE_REWARD_TEAM:
    case TYPE_REWARD_STADIUM:
    case TYPE_REWARD_UNIFORM:
    case TYPE_BALLPARK_UPGRADE:
    case TYPE_BALLPARK_SETUP:
    case TYPE_BALLPARK_ITEM:
    case TYPE_BALLPARK_ATTRACTION:
    case TYPE_BALLPARK_VENDOR:
    case TYPE_BALLPARK_PROMOTION:
    case TYPE_BALLPARK_TICKET:
        *buffer = new ((cMemHeap*)0x500) char[size];
        break;
    }
    return size;
}

// Gives the memory back. The file stays in use for a moment.
void cOnDemandManager::cOnDemandFile::ReleaseBuffer()
{
    if (mBuffer) {
        switch (mType) {
        case TYPE_FACE:
        case TYPE_STADIUM:
        case TYPE_FIELD:
        case TYPE_AWARD:
        case TYPE_UNIFORM:
        case TYPE_LOGO:
        case TYPE_BACKGROUND:
        case TYPE_REWARD_PLAYER:
        case TYPE_REWARD_TEAM:
        case TYPE_REWARD_STADIUM:
        case TYPE_REWARD_UNIFORM:
        case TYPE_BALLPARK_UPGRADE:
        case TYPE_BALLPARK_SETUP:
        case TYPE_BALLPARK_ITEM:
        case TYPE_BALLPARK_ATTRACTION:
        case TYPE_BALLPARK_VENDOR:
        case TYPE_BALLPARK_PROMOTION:
        case TYPE_BALLPARK_TICKET:
            delete[] mBuffer;
            mBuffer = 0;
            mDeletionDelay = 60;
            break;
        }
    }
}

// The one manager; the first call makes it.
cOnDemandManager* cOnDemandManager::Get()
{
    if (!sManager)
        sManager = new (0) cOnDemandManager;
    return sManager;
}

// Starts with all archives closed and all files free.
cOnDemandManager::cOnDemandManager()
    : mCancelling(false), mMode(MODE_CLOSED), mFaces(0), mStadiums(0), mFields(0), mUniforms(0),
      mAwards(0), mLogos(0), mBackgrounds(0), mRewardPlayers(0), mRewardTeams(0),
      mRewardStadiums(0), mRewardUniforms(0), mUpgrades(0), mSetupParts(0), mItems(0),
      mAttractions(0), mVendors(0), mPromotions(0), mTickets(0), mFaceSize(0), mStadiumSize(0),
      mFieldSize(0), mUniformSize(0), mAwardSize(0), mLogoSize(0), mBackgroundSize(0),
      mRewardPlayerSize(0), mRewardTeamSize(0), mRewardStadiumSize(0), mRewardUniformSize(0),
      mUpgradeSize(0), mSetupPartSize(0), mItemSize(0), mAttractionSize(0), mVendorSize(0),
      mPromotionSize(0), mTicketSize(0), mUnk098(0), mQueueCount(0),
      mHasBackgroundBuffers(false), mHasStadiumBuffers(false), mStadiumBuffersDeleted(true),
      mFileLimit(10)
{
    ClearLoadQueue();
}

// The menus use all archives but the one with the logos, which LoadLogos opens by itself. A game
// uses only the one with the faces.
void cOnDemandManager::SetMode(int mode)
{
    if (mode == mMode)
        return;
    if (mMode == MODE_CLOSED) {
        ASYNCFILE_init(24, 0);
        OpenArchive(sArchivePaths[TYPE_FACE], &mFaces, &mFaceSize);
    }
    if (mode == MODE_MENUS) {
        OpenArchive(sArchivePaths[TYPE_FIELD], &mFields, &mFieldSize);
        OpenArchive(sArchivePaths[TYPE_UNIFORM], &mUniforms, &mUniformSize);
        OpenArchive(sArchivePaths[TYPE_AWARD], &mAwards, &mAwardSize);
        if (gRenderManager->GetWideAspectMode()) {
            OpenArchive(sArchivePaths[TYPE_WIDE_BACKGROUND], &mBackgrounds, &mBackgroundSize);
            OpenArchive(sArchivePaths[TYPE_WIDE_STADIUM], &mStadiums, &mStadiumSize);
        } else {
            OpenArchive(sArchivePaths[TYPE_BACKGROUND], &mBackgrounds, &mBackgroundSize);
            OpenArchive(sArchivePaths[TYPE_STADIUM], &mStadiums, &mStadiumSize);
        }
        OpenArchive(sArchivePaths[TYPE_REWARD_PLAYER], &mRewardPlayers, &mRewardPlayerSize);
        OpenArchive(sArchivePaths[TYPE_REWARD_TEAM], &mRewardTeams, &mRewardTeamSize);
        OpenArchive(sArchivePaths[TYPE_REWARD_STADIUM], &mRewardStadiums, &mRewardStadiumSize);
        OpenArchive(sArchivePaths[TYPE_REWARD_UNIFORM], &mRewardUniforms, &mRewardUniformSize);
        OpenArchive(sArchivePaths[TYPE_BALLPARK_UPGRADE], &mUpgrades, &mUpgradeSize);
        OpenArchive(sArchivePaths[TYPE_BALLPARK_SETUP], &mSetupParts, &mSetupPartSize);
        OpenArchive(sArchivePaths[TYPE_BALLPARK_ITEM], &mItems, &mItemSize);
        OpenArchive(sArchivePaths[TYPE_BALLPARK_ATTRACTION], &mAttractions, &mAttractionSize);
        OpenArchive(sArchivePaths[TYPE_BALLPARK_VENDOR], &mVendors, &mVendorSize);
        OpenArchive(sArchivePaths[TYPE_BALLPARK_PROMOTION], &mPromotions, &mPromotionSize);
        OpenArchive(sArchivePaths[TYPE_BALLPARK_TICKET], &mTickets, &mTicketSize);
    } else if (mMode == MODE_MENUS) {
        CloseMenuArchives();
    }
    mMode = mode;
}

// Drops all pictures and closes the archives.
void cOnDemandManager::Close()
{
    RemoveAllFiles();
    ClearBackgrounds();
    DeleteBackgroundBuffers();
    ClearStadiums();
    DeleteStadiumBuffers();
    ReleaseFinished();
    ClearLoadQueue();
    if (mFaces) {
        FILESYS_delbigsync(mFaces, 100);
        mFaces = 0;
    }
    if (mLogos) {
        FILESYS_delbigsync(mLogos, 100);
        mLogos = 0;
    }
    if (mMode == MODE_MENUS)
        CloseMenuArchives();
    ASYNCFILE_shutdown();
    mMode = MODE_CLOSED;
}

// Closes the archives that a game does not use.
void cOnDemandManager::CloseMenuArchives()
{
    if (mStadiums) {
        FILESYS_delbigsync(mStadiums, 100);
        mStadiums = 0;
    }
    if (mFields) {
        FILESYS_delbigsync(mFields, 100);
        mFields = 0;
    }
    if (mUniforms) {
        FILESYS_delbigsync(mUniforms, 100);
        mUniforms = 0;
    }
    if (mAwards) {
        FILESYS_delbigsync(mAwards, 100);
        mAwards = 0;
    }
    if (mBackgrounds) {
        FILESYS_delbigsync(mBackgrounds, 100);
        mBackgrounds = 0;
    }
    if (mRewardPlayers) {
        FILESYS_delbigsync(mRewardPlayers, 100);
        mRewardPlayers = 0;
    }
    if (mRewardTeams) {
        FILESYS_delbigsync(mRewardTeams, 100);
        mRewardTeams = 0;
    }
    if (mRewardStadiums) {
        FILESYS_delbigsync(mRewardStadiums, 100);
        mRewardStadiums = 0;
    }
    if (mRewardUniforms) {
        FILESYS_delbigsync(mRewardUniforms, 100);
        mRewardUniforms = 0;
    }
    if (mUpgrades) {
        FILESYS_delbigsync(mUpgrades, 100);
        mUpgrades = 0;
    }
    if (mSetupParts) {
        FILESYS_delbigsync(mSetupParts, 100);
        mSetupParts = 0;
    }
    if (mItems) {
        FILESYS_delbigsync(mItems, 100);
        mItems = 0;
    }
    if (mAttractions) {
        FILESYS_delbigsync(mAttractions, 100);
        mAttractions = 0;
    }
    if (mVendors) {
        FILESYS_delbigsync(mVendors, 100);
        mVendors = 0;
    }
    if (mPromotions) {
        FILESYS_delbigsync(mPromotions, 100);
        mPromotions = 0;
    }
    if (mTickets) {
        FILESYS_delbigsync(mTickets, 100);
        mTickets = 0;
    }
}

// Forgets the pictures that wait for a free file.
void cOnDemandManager::ClearLoadQueue()
{
    for (int index = 0; index < 12; index++)
        mQueue[index].Clear();
    mQueueCount = 0;
}

// Gives back at once what was going to be deleted a few frames later.
void cOnDemandManager::ReleaseFinished()
{
    for (int index = 0; index < 10; ++index) {
        if (mFiles[index].IsUsed() && mFiles[index].GetState() == STATE_SCHEDULED_FOR_DELETION) {
            mFiles[index].ReleaseBuffer();
            mFiles[index].Reset();
        }
    }
}

// Lets a screen load fewer pictures at a time.
void cOnDemandManager::SetFileLimit(int count)
{
    if (count > 10)
        count = 10;
    mFileLimit = count;
}

// Brings all pictures a step further, which can make room for those that wait.
void cOnDemandManager::Update()
{
    for (int index = 0; index < 10; ++index)
        mFiles[index].Update();
    LoadQueue();
}

// Starts with the pictures that wait, first come, first served, as long as there are free files.
void cOnDemandManager::LoadQueue()
{
    int count = mQueueCount;
    for (int index = 0; index < count; index++) {
        if (FindFileFor(mQueue[0].mType) == -1)
            return;
        switch (mQueue[0].mType) {
        case TYPE_STADIUM:
            LoadStadium(mQueue[0].mShape, mQueue[0].mName, mQueue[0].mFadeSpeed, mQueue[0].mAsync);
            break;
        case TYPE_BACKGROUND:
            LoadBackground(mQueue[0].mShape, mQueue[0].mName, mQueue[0].mFadeSpeed,
                           mQueue[0].mAsync);
            break;
        default:
            Load(mQueue[0].mType, mQueue[0].mName, mQueue[0].mShape, mQueue[0].mFadeSpeed,
                 mQueue[0].mAsync);
            break;
        }
        RemoveFromLoadQueue(0);
    }
}

// Backgrounds and stadiums stay for the next screen.
void cOnDemandManager::CancelLoads()
{
    mCancelling = true;
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsUsed() && !mFiles[index].IsBackground() && !mFiles[index].IsStadium()
            && !mFiles[index].IsScheduledForDeletion())
            mFiles[index].RemoveAllShapes();
    }
    mCancelling = false;
    ClearLoadQueue();
    mFileLimit = 10;
}

// Takes a shape off all pictures but the backgrounds, also of those that wait.
void cOnDemandManager::RemoveShape(cFEShape* shape)
{
    int index;
    for (index = 0; index < 10; index++) {
        if (mFiles[index].IsUsed() && !mFiles[index].IsBackground()
            && !mFiles[index].IsScheduledForDeletion()) {
            int place = mFiles[index].FindShape(shape);
            if (place != -1)
                mFiles[index].RemoveShape(place);
        }
    }
    int count = mQueueCount;
    for (index = 0; index < count; index++) {
        if (mQueue[index].mShape == shape)
            RemoveFromLoadQueue(index);
    }
}

// Drops all pictures but the backgrounds and stadiums.
void cOnDemandManager::RemoveAllFiles()
{
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsUsed() && !mFiles[index].IsBackground() && !mFiles[index].IsStadium())
            mFiles[index].RemoveAllShapes();
    }
    ClearLoadQueue();
}

// Shows the photo of a player, or for a made-up player the face that goes with their looks.
void cOnDemandManager::LoadFace(cFEShape* shape, cPlayer* player)
{
    if (cFEManager::Get()->GetInGame() == 1) {
        switch (player->Get(PLAYERATTRIB_PHOTO)) {
        case 2: {
            AssetTextureKey key;
            player->FillTextureKey(&key, -1);
            LoadGeneratedFace(shape, key.mSeries - 901, key.mFirstVariant, key.mSecondVariant,
                              key.mThirdVariant);
            break;
        }
        case 0:
        case 1:
            LoadPhoto(shape, player->Get(PLAYERATTRIB_AUDIOID));
            break;
        }
    } else {
        LoadFaceByKey(shape, player->mInt704);
    }
}

// The same for a player of the database.
void cOnDemandManager::LoadFaceByKey(cFEShape* shape, unsigned int key)
{
    cInGameTeam* teams = 0;
    int team = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &team, key);
    switch (GetPlayerAttribute(teams, PLAYERATTRIB_PHOTO, team, key)) {
    case 2: {
        int face = GetPlayerAttribute(teams, PLAYERATTRIB_FACE, team, key);
        int hairColour = GetPlayerAttribute(teams, PLAYERATTRIB_HAIRCOLOUR, team, key);
        int hairStyle = GetPlayerAttribute(teams, PLAYERATTRIB_HAIRSTYLE, team, key);
        int facialHair = GetPlayerAttribute(teams, PLAYERATTRIB_FACIALHAIR, team, key);
        LoadGeneratedFace(shape, face - 901, hairColour, hairStyle, facialHair);
        break;
    }
    case 0:
    case 1:
        LoadPhoto(shape, GetPlayerAttribute(teams, PLAYERATTRIB_AUDIOID, team, key));
        break;
    }
}

// The same for anyone with a row in one of the tables of people.
void cOnDemandManager::LoadPersonFace(cFEShape* shape, int table, cPlayer* player)
{
    if (cFEManager::Get()->GetInGame() == 1) {
        AssetTextureKey key;
        player->FillTextureKey(&key, -1);
        LoadGeneratedFace(shape, key.mSeries - 901, key.mFirstVariant, key.mSecondVariant,
                          key.mThirdVariant);
    } else {
        LoadPersonFaceByKey(shape, table, player->mInt704);
    }
}

// Only the first table has people with photos of their own; the last two have drawings.
void cOnDemandManager::LoadPersonFaceByKey(cFEShape* shape, int table, unsigned int key)
{
    cInGameTeam* teams = 0;
    int team = NO_TEAM_SIDE;
    FindPlayerTeam(&teams, &team, key);
    if (table >= FEPERSON_MANAGER && table <= FEPERSON_TABLE_2) {
        int photo = 2;
        if (table == FEPERSON_MANAGER && gDatabase->ReadTable0IntByKey(14, key))
            photo = 1;
        switch (photo) {
        case 2: {
            int face = GetPersonAttribute(teams, FEPERSON_FACE, team, table, key);
            int hairColour = GetPersonAttribute(teams, FEPERSON_HAIR_COLOUR, team, table, key);
            int hairStyle = GetPersonAttribute(teams, FEPERSON_HAIR_STYLE, team, table, key);
            int facialHair = GetPersonAttribute(teams, FEPERSON_FACIAL_HAIR, team, table, key);
            LoadGeneratedFace(shape, face - 901, hairColour, hairStyle, facialHair);
            break;
        }
        case 1:
            LoadPhoto(shape, GetPersonAttribute(teams, FEPERSON_PHOTO, team, table, key));
            break;
        }
    } else {
        LoadStaffPhoto(shape, GetPersonAttribute(teams, FEPERSON_FACE, team, table, key));
    }
}

// The letters of the name stand for the parts of the face. Always the same letter stands for the
// style of the hair.
void cOnDemandManager::LoadGeneratedFace(cFEShape* shape, int face, int hairColour, int hairStyle,
                                         int facialHair)
{
    char name[1024];
    sprintf(name, "%c%c%c%c", face + 'a', hairColour + 'a', 'd', facialHair + 'a');
    Load(TYPE_FACE, name, shape, 1.0f, true);
}

// Shows a photo by its number.
void cOnDemandManager::LoadPhoto(cFEShape* shape, int photo)
{
    char name[1024];
    sprintf(name, "%04d", photo);
    Load(TYPE_FACE, name, shape, 1.0f, true);
}

// Shows a drawing of someone on the staff.
void cOnDemandManager::LoadStaffPhoto(cFEShape* shape, int photo)
{
    char name[1024];
    sprintf(name, "st%02d", photo);
    Load(TYPE_FACE, name, shape, 1.0f, true);
}

// All shapes that showed the stadium before go; the new one takes their place.
void cOnDemandManager::LoadStadium(cFEShape* shape, const char* name, float fadeSpeed, bool async)
{
    if (!mHasStadiumBuffers) {
        CreateStadiumBuffers();
        mStadiumBuffersDeleted = false;
    }
    int file = FindFileByName(name);
    if (file != -1) {
        while (mFiles[file].GetShapeCount()) {
            if (mFiles[file].HasShape(0)) {
                mFiles[file].GetShape(0)->SetTexture("", false);
                mFiles[file].GetShape(0)->SetVisible(false);
            }
            mFiles[file].RemoveShape(0);
        }
        if (shape)
            ClearShape(shape);
        mFiles[file].AddShape(shape, fadeSpeed);
    } else {
        if (shape)
            ClearShape(shape);
        file = FindStadiumBuffer();
        if (file == -1)
            AddToLoadQueue(TYPE_STADIUM, name, shape, fadeSpeed, async);
        else
            mFiles[file].LoadStadium(name, shape, fadeSpeed, async);
    }
}

// Fades in the drawing of a ballpark's field.
void cOnDemandManager::LoadField(cFEShape* shape, int stadium)
{
    const char* name = sFieldNames[stadium];
    if (shape)
        shape->SetAlpha(0.0f);
    Load(TYPE_FIELD, name, shape, 0.05f, true);
}

// Shows a trophy.
void cOnDemandManager::LoadAward(cFEShape* shape, int award)
{
    char name[1024];
    sprintf(name, "aw%02d", award);
    Load(TYPE_AWARD, name, shape, 1.0f, true);
}

// Fills the list with the uniforms of a team and returns how many it has. All pictures are in one
// file.
int cOnDemandManager::LoadUniforms(cFEShapeList* list, int team)
{
    char name[1024];
    char fileName[1024];
    char texture[32];
    char path[1024];
    TextureSetSource first(team, 0);
    int count = 0;
    first.GetTeamName(name);
    list->SetAlpha(0.0f);
    Load(TYPE_UNIFORM, name, list->AsShape(), 1.0f, true);
    list->Clear();
    for (int uniform = 0; uniform < 16; uniform++) {
        TextureSetSource source(team, uniform);
        int size;
        source.GetFileName(fileName);
        sprintf(path, "%s|%s", sArchivePaths[TYPE_UNIFORM], fileName);
        if (FILESYS_bypassqueuefileinfo(path, 1, &size)) {
            count++;
            source.GetName(texture);
            list->Add(texture, 0, true);
        }
    }
    return count;
}

// Clears the list of uniforms. It also looks for a file to let go of, by the name of the first
// texture and ".gsh". Files are kept under their names without that, so it finds none.
void cOnDemandManager::ClearUniforms(cFEShapeList* list)
{
    char name[1024];
    sprintf(name, "%3s.%s", list->GetTextureAt(0), "gsh");
    int file = FindFileByName(name);
    if (file != -1)
        mFiles[file].RemoveShape(mFiles[file].FindShape(0));
    list->Clear();
}

// Shows the uniform that is the reward.
void cOnDemandManager::LoadRewardUniform(cFEShape* shape, int reward)
{
    Load(TYPE_REWARD_UNIFORM, sRewardUniformNames[reward], shape, 1.0f, true);
}

// Shows the player who is the reward.
void cOnDemandManager::LoadRewardPlayer(cFEShape* shape, int reward)
{
    Load(TYPE_REWARD_PLAYER, sRewardPlayerNames[reward], shape, 1.0f, true);
}

// Shows the team that is the reward.
void cOnDemandManager::LoadRewardTeam(cFEShape* shape, int reward)
{
    Load(TYPE_REWARD_TEAM, sRewardTeamNames[reward], shape, 1.0f, true);
}

// Shows the ballpark that is the reward.
void cOnDemandManager::LoadRewardStadium(cFEShape* shape, int reward)
{
    Load(TYPE_REWARD_STADIUM, sRewardStadiumNames[reward], shape, 1.0f, true);
}

// Shows one of the two other pictures in the archive with the ballparks.
void cOnDemandManager::LoadRewardLock(cFEShape* shape, bool master)
{
    Load(TYPE_REWARD_STADIUM, master ? "mst4" : "loc4", shape, 1.0f, true);
}

// Shows a part of the ballpark at a level of its upgrade.
void cOnDemandManager::LoadUpgrade(cFEShape* shape, int part, int level)
{
    char letters[] = { 'a', 'b', 'c', 'd', 'e', 'f' };
    char name[20];
    sprintf(name, "bu%c%d", letters[part], level);
    Load(TYPE_BALLPARK_UPGRADE, name, shape, 1.0f, true);
}

// Shows a part of the ballpark in one of its designs. The first part has only one.
void cOnDemandManager::LoadSetupPart(cFEShape* shape, int part, int level)
{
    char letters[] = { 'z', 'a', 'c', 'd', 'j', 'f', 'g', 'l', 'b', 'e', 'i', 'h', 'k' };
    char name[20];
    if (part == 0)
        level = 0;
    sprintf(name, "bs%c%d", letters[part], level);
    Load(TYPE_BALLPARK_SETUP, name, shape, 1.0f, true);
}

// Shows something that the ballpark sells.
void cOnDemandManager::LoadItem(cFEShape* shape, int item)
{
    char name[20];
    sprintf(name, "bi%d", item);
    Load(TYPE_BALLPARK_ITEM, name, shape, 1.0f, true);
}

// Shows an attraction of the ballpark.
void cOnDemandManager::LoadAttraction(cFEShape* shape, int attraction)
{
    char name[20];
    sprintf(name, "ba%d", attraction);
    Load(TYPE_BALLPARK_ATTRACTION, name, shape, 1.0f, true);
}

// Shows one of the stands of the ballpark.
void cOnDemandManager::LoadVendor(cFEShape* shape, int vendor)
{
    char name[20];
    sprintf(name, "bv%d", vendor);
    Load(TYPE_BALLPARK_VENDOR, name, shape, 1.0f, true);
}

// The same picture for another shape of the screen.
void cOnDemandManager::LoadVendorItem(cFEShape* shape, int vendor)
{
    char name[20];
    sprintf(name, "bv%d", vendor);
    Load(TYPE_BALLPARK_VENDOR, name, shape, 1.0f, true);
}

// The same picture as LoadItem, for another shape of the screen.
void cOnDemandManager::LoadItemPicture(cFEShape* shape, int item)
{
    char name[20];
    sprintf(name, "bi%d", item);
    Load(TYPE_BALLPARK_ITEM, name, shape, 1.0f, true);
}

// Shows a promotion of the day. The table maps each one to itself.
void cOnDemandManager::LoadPromotion(cFEShape* shape, int promotion)
{
    int numbers[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
    char name[20];
    sprintf(name, "bp%d", numbers[promotion]);
    Load(TYPE_BALLPARK_PROMOTION, name, shape, 1.0f, true);
}

// Shows a design of the tickets.
void cOnDemandManager::LoadTicket(cFEShape* shape, int ticket, int level)
{
    char name[20];
    sprintf(name, "tk%d%c", ticket, (char)(level + 'a'));
    Load(TYPE_BALLPARK_TICKET, name, shape, 1.0f, true);
}

// The same as for a stadium, except that there is always room for a background.
void cOnDemandManager::LoadBackground(cFEShape* shape, const char* name, float fadeSpeed,
                                      bool async)
{
    if (!mHasBackgroundBuffers)
        CreateBackgroundBuffers();
    int file = FindFileByName(name);
    if (file != -1) {
        while (mFiles[file].GetShapeCount()) {
            if (mFiles[file].HasShape(0)) {
                mFiles[file].GetShape(0)->SetTexture("", false);
                mFiles[file].GetShape(0)->SetVisible(false);
            }
            mFiles[file].RemoveShape(0);
        }
        if (shape)
            ClearShape(shape);
        mFiles[file].AddShape(shape, fadeSpeed);
    } else {
        if (shape)
            ClearShape(shape);
        mFiles[FindBackgroundBuffer()].LoadBackground(name, shape, fadeSpeed, async);
    }
}

// Takes all shapes off a picture.
void cOnDemandManager::RemoveShapes(const char* name)
{
    int file = FindFileByName(name);
    if (file != -1) {
        while (mFiles[file].GetShapeCount()) {
            if (mFiles[file].HasShape(0))
                mFiles[file].RemoveShape(0);
        }
    }
}

// Makes room for another background.
void cOnDemandManager::ClearBackground(const char* name)
{
    int file = FindFileByName(name);
    if (file != -1)
        mFiles[file].ClearBackground();
}

// Makes room for another stadium.
void cOnDemandManager::ClearStadium(const char* name)
{
    if (strcmp(name, "")) {
        int file = FindFileByName(name);
        if (file != -1)
            mFiles[file].ClearStadium();
    }
}

// Drops all backgrounds and keeps their memory.
void cOnDemandManager::ClearBackgrounds()
{
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsBackground() && mFiles[index].HasBackground()
            && !mFiles[index].IsScheduledForDeletion())
            mFiles[index].ClearBackground();
    }
}

// Drops all stadiums and keeps their memory.
void cOnDemandManager::ClearStadiums()
{
    if (!mStadiumBuffersDeleted) {
        for (int index = 0; index < 10; index++) {
            if (mFiles[index].IsStadium() && mFiles[index].HasStadium())
                mFiles[index].ClearStadium();
        }
    }
}

// The file that a shape shows, or -1.
int cOnDemandManager::FindShapeFile(cFEShape* shape)
{
    return FindFileByShape(shape);
}

// The file with a picture, or -1.
int cOnDemandManager::FindFile(const char* name)
{
    return FindFileByName(name);
}

// How far the picture of a file has come.
int cOnDemandManager::GetFileState(int file)
{
    return mFiles[file].GetState();
}

// The same by the name of the picture.
int cOnDemandManager::GetFileState(const char* name)
{
    int file = FindFile(name);
    if (file == -1)
        return STATE_NOT_USED;
    return GetFileState(file);
}

// The memory for a picture of a type.
int cOnDemandManager::GetBufferSize(int type)
{
    switch (type) {
    case TYPE_NONE:
        return 0;
    case TYPE_FACE:
        return mFaceSize;
    case TYPE_STADIUM:
        return mStadiumSize;
    case TYPE_FIELD:
        return mFieldSize;
    case TYPE_AWARD:
        return mAwardSize;
    case TYPE_UNIFORM:
        return mUniformSize;
    case TYPE_LOGO:
        return mLogoSize;
    case TYPE_BACKGROUND:
        return mBackgroundSize;
    case TYPE_REWARD_PLAYER:
        return mRewardPlayerSize;
    case TYPE_REWARD_TEAM:
        return mRewardTeamSize;
    case TYPE_REWARD_STADIUM:
        return mRewardStadiumSize;
    case TYPE_REWARD_UNIFORM:
        return mRewardUniformSize;
    case TYPE_BALLPARK_UPGRADE:
        return mUpgradeSize;
    case TYPE_BALLPARK_SETUP:
        return mSetupPartSize;
    case TYPE_BALLPARK_ITEM:
        return mItemSize;
    case TYPE_BALLPARK_ATTRACTION:
        return mAttractionSize;
    case TYPE_BALLPARK_VENDOR:
        return mVendorSize;
    case TYPE_BALLPARK_PROMOTION:
        return mPromotionSize;
    case TYPE_BALLPARK_TICKET:
        return mTicketSize;
    }
    return 0;
}

// Whether the disc has a picture.
bool cOnDemandManager::FileExists(int type, const char* name)
{
    char fileName[1024];
    char path[1024];
    int size;
    sprintf(fileName, "%s.%s", name, "gsh");
    sprintf(path, "%s|%s", sArchivePaths[type], fileName);
    return FILESYS_bypassqueuefileinfo(path, 1, &size) != 0;
}

// Shows a picture in a shape: one that is already there, one from the disc, or later when a file
// becomes free. A face that the disc does not have is replaced by the one named "0000".
void cOnDemandManager::Load(int type, const char* name, cFEShape* shape, float fadeSpeed,
                            bool async)
{
    int file = FindFileByName(name);
    if (file != -1) {
        if (shape && mFiles[file].FindShape(shape) == -1)
            ClearShape(shape);
        mFiles[file].AddShape(shape, fadeSpeed);
    } else {
        if (shape) {
            if (type == TYPE_FACE && !FileExists(TYPE_FACE, name)) {
                int shown = FindShapeFile(shape);
                if (shown != -1 && !strcmp(mFiles[shown].GetName(), "0000")) {
                    shape->SetVisible(true);
                    shape->SetAlpha(1.0f);
                    return;
                }
            }
            ClearShape(shape);
        }
        file = FindFileFor(type);
        if (file != -1) {
            bool found = mFiles[file].Load(type, name, shape, fadeSpeed, async);
            if (type == TYPE_FACE && !found) {
                name = "0000";
                int blank = FindFileByName(name);
                if (blank == -1)
                    mFiles[file].Load(TYPE_FACE, name, shape, fadeSpeed, async);
                else
                    mFiles[blank].AddShape(shape, fadeSpeed);
            }
        } else {
            AddToLoadQueue(type, name, shape, fadeSpeed, async);
        }
    }
}

// Each shape waits for one picture only: the last one it asked for.
void cOnDemandManager::AddToLoadQueue(int type, const char* name, cFEShape* shape, float fadeSpeed,
                                      bool async)
{
    for (int index = 0; index < mQueueCount; index++) {
        if (mQueue[index].mShape == shape) {
            mQueue[index].mType = type;
            strcpy(mQueue[index].mName, name);
            mQueue[index].mShape = shape;
            mQueue[index].mFadeSpeed = fadeSpeed;
            mQueue[index].mAsync = async;
            return;
        }
    }
    if (mQueueCount < 12) {
        mQueue[mQueueCount].mType = type;
        strcpy(mQueue[mQueueCount].mName, name);
        mQueue[mQueueCount].mShape = shape;
        mQueue[mQueueCount].mFadeSpeed = fadeSpeed;
        mQueue[mQueueCount].mAsync = async;
        mQueueCount++;
    } else {
        ReportDebugMessage("=====>cOnDemandManager::AddToLoadQueue can't find slot for %s - IGNORING "
                    "REQUEST\n",
                    name);
    }
}

// The requests behind it move up.
void cOnDemandManager::RemoveFromLoadQueue(int index)
{
    mQueueCount--;
    int slot;
    for (slot = index; slot < mQueueCount; slot++)
        mQueue[slot] = mQueue[slot + 1];
    mQueue[slot].Clear();
}

// Makes a shape show nothing and takes it off its pictures.
void cOnDemandManager::ClearShape(cFEShape* shape)
{
    shape->SetTexture("", false);
    shape->SetVisible(false);
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsUsed()
            && (!mFiles[index].IsBackground() || mFiles[index].HasBackground())) {
            int place = mFiles[index].FindShape(shape);
            while (place != -1) {
                mFiles[index].RemoveShape(place);
                place = mFiles[index].IsUsed() ? mFiles[index].FindShape(shape) : -1;
            }
        }
    }
}

// The first free file, or -1.
int cOnDemandManager::FindUnusedFile()
{
    for (int index = 0; index < mFileLimit; index++) {
        if (!mFiles[index].IsUsed())
            return index;
    }
    return -1;
}

// The file that a new picture of a type can use, or -1.
int cOnDemandManager::FindFileFor(int type)
{
    switch (type) {
    case TYPE_STADIUM:
        return FindStadiumBuffer();
    case TYPE_BACKGROUND:
        return FindBackgroundBuffer();
    default:
        for (int index = 0; index < mFileLimit; index++) {
            if (!mFiles[index].IsUsed())
                return index;
        }
        return -1;
    }
}

// The memory for backgrounds that has none in it, or -1.
int cOnDemandManager::FindBackgroundBuffer()
{
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsBackground() && !mFiles[index].HasBackground())
            return index;
    }
    return -1;
}

// The memory for stadiums that has none in it, or -1.
int cOnDemandManager::FindStadiumBuffer()
{
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsStadium() && !mFiles[index].HasStadium())
            return index;
    }
    return -1;
}

// Two, to fade from one to the other.
void cOnDemandManager::CreateBackgroundBuffers()
{
    for (int count = 0; count < 2; count++)
        mFiles[FindUnusedFile()].CreateBackgroundBuffer();
    mHasBackgroundBuffers = true;
}

// Two, to fade from one to the other.
void cOnDemandManager::CreateStadiumBuffers()
{
    for (int count = 0; count < 2; count++)
        mFiles[FindUnusedFile()].CreateStadiumBuffer();
    mHasStadiumBuffers = true;
}

// Gives up the memory for backgrounds.
void cOnDemandManager::DeleteBackgroundBuffers()
{
    if (mHasBackgroundBuffers) {
        for (int count = 0; count < 2; count++)
            mFiles[FindFileByType(TYPE_BACKGROUND)].DeleteBuffer();
        mHasBackgroundBuffers = false;
    }
}

// Gives up the memory for stadiums.
void cOnDemandManager::DeleteStadiumBuffers()
{
    if (mHasStadiumBuffers) {
        for (int count = 0; count < 2; count++)
            mFiles[FindFileByType(TYPE_STADIUM)].DeleteBuffer();
        mHasStadiumBuffers = false;
        mStadiumBuffersDeleted = true;
    }
}

// Opens an archive and finds out how much memory its pictures need.
void cOnDemandManager::OpenArchive(const char* path, HANDLE_def** archive, int* bufferSize)
{
    FILESYS_addbigsync(path, 0, 100, archive);
    *bufferSize = GetArchiveBufferSize(path);
}

// The first picture of each archive is the largest one. The name in the archive has a character in
// front that does not belong to it.
int cOnDemandManager::GetArchiveBufferSize(const char* path)
{
    void* header = LoadResourceArchiveHeader(path, 0);
    int size = FILE_sizepackz(BIG_locate(header, 0, 0, 0, 0) + 1);
    MEM_free(header);
    return size + 1000;
}

// The first file that a shape shows, or -1.
int cOnDemandManager::FindFileByShape(cFEShape* shape)
{
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsUsed()
            && (!mFiles[index].IsBackground() || mFiles[index].HasBackground())) {
            if (mFiles[index].FindShape(shape) != -1)
                return index;
        }
    }
    return -1;
}

// Memory without a picture does not count.
int cOnDemandManager::FindFileByName(const char* name)
{
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsUsed()
            && (!mFiles[index].IsBackground() || mFiles[index].HasBackground())
            && (!mFiles[index].IsStadium() || mFiles[index].HasStadium())) {
            if (!strcmp(mFiles[index].GetName(), name))
                return index;
        }
    }
    return -1;
}

// The first file of a type, or -1.
int cOnDemandManager::FindFileByType(int type)
{
    for (int index = 0; index < 10; index++) {
        if (mFiles[index].IsUsed() && !mFiles[index].IsScheduledForDeletion()
            && mFiles[index].GetType() == type)
            return index;
    }
    return -1;
}

// The one fader; the first call makes it.
cFEPictureFader* cFEPictureFader::Get()
{
    if (!sFader)
        sFader = new (0) cFEPictureFader;
    return sFader;
}

// Starts without pictures.
cFEPictureFader::cFEPictureFader()
{
    Reset();
}

// Forgets the pictures without stopping them.
void cFEPictureFader::Reset()
{
    mShape = 0;
    mFile = -1;
    mOtherShape = 0;
    mHasOther = false;
    mIsBackground = true;
    strcpy(mName, "");
    strcpy(mOtherName, "");
    mFading = false;
    mIsStadium = false;
    mFaded = true;
}

// The memory for the pictures goes too.
cFEPictureFader::~cFEPictureFader()
{
    Destroy();
}

// The picture before this one is not needed any more.
inline void cFEPictureFader::ClearOther()
{
    mOtherShape->SetVisible(false);
    mOtherShape->SetTexture("", false);
    if (mIsBackground)
        cOnDemandManager::Get()->ClearBackground(mOtherName);
    else
        cOnDemandManager::Get()->ClearStadium(mOtherName);
    strcpy(mOtherName, "");
    mHasOther = false;
}

// Drops the old background when the new one is up, and fades between two pictures of a stadium.
void cFEPictureFader::Update()
{
    if (mIsBackground && mHasOther && GetState() == cOnDemandManager::STATE_DONE)
        ClearOther();
    if (mIsStadium) {
        mFile = cOnDemandManager::Get()->FindFile(mName);
        mOtherFile = cOnDemandManager::Get()->FindFile(mOtherName);
        if (mFile != -1 && mOtherFile != -1) {
            int state = cOnDemandManager::Get()->GetFileState(mFile);
            int otherState = cOnDemandManager::Get()->GetFileState(mOtherFile);
            if (state == cOnDemandManager::STATE_DONE && otherState == cOnDemandManager::STATE_DONE
                && mFading) {
                float alpha = mShape->GetAlpha();
                alpha += mFadeSpeed;
                if (alpha > 1.0f || alpha < 0.0f) {
                    mFading = false;
                    mFaded = true;
                }
                if (alpha > 1.0f)
                    alpha = 1.0f;
                if (alpha < 0.0f)
                    alpha = 0.0f;
                mShape->SetAlpha(alpha);
                mOtherShape->SetAlpha(1.0f - alpha);
            }
        }
    }
}

// Shows the new picture at once.
void cFEPictureFader::Stop()
{
    GetState();
    if (mHasOther) {
        mShape->SetVisible(true);
        mShape->SetAlpha(1.0f);
        ClearOther();
    }
    if (mFile != -1)
        cOnDemandManager::Get()->RemoveShapes(mName);
}

// Without a speed the new background replaces the old one when it arrives.
void cFEPictureFader::ShowBackground(cFEShape* shape, cFEShape* oldShape, const char* name,
                                     float fadeSpeed, bool async)
{
    mIsBackground = true;
    shape->SetVisible(false);
    oldShape->SetVisible(false);
    if (!strcmp(mName, "")) {
        shape->SetAlpha(0.0f);
        oldShape->SetAlpha(1.0f);
        cOnDemandManager::Get()->LoadBackground(shape, name, 1.0f, async);
        strcpy(mName, name);
        strcpy(mOtherName, "");
        mHasOther = false;
    } else if (!strcmp(mName, name)) {
        shape->SetAlpha(1.0f);
        oldShape->SetAlpha(1.0f);
        cOnDemandManager::Get()->LoadBackground(shape, mName, 1.0f, async);
        strcpy(mOtherName, "");
        mHasOther = false;
    } else {
        if (fadeSpeed > 0.0f) {
            shape->SetAlpha(0.0f);
            oldShape->SetAlpha(1.0f);
        }
        cOnDemandManager::Get()->LoadBackground(oldShape, mName, 1.0f, async);
        cOnDemandManager::Get()->LoadBackground(shape, name, fadeSpeed, async);
        strcpy(mOtherName, mName);
        strcpy(mName, name);
        mHasOther = true;
    }
    if (!strcmp(mName, ""))
        mFile = -1;
    else
        mFile = cOnDemandManager::Get()->FindFile(mName);
    mShape = shape;
    mOtherShape = oldShape;
}

// The second picture waits behind the first one until the fading starts.
void cFEPictureFader::ShowStadium(cFEShape* shape, const char* name, cFEShape* otherShape,
                                  const char* otherName, float fadeSpeed, bool async)
{
    if (mIsBackground)
        cOnDemandManager::Get()->ClearBackgrounds();
    mIsBackground = false;
    shape->SetVisible(true);
    otherShape->SetVisible(false);
    cOnDemandManager::Get()->LoadStadium(shape, name, 1.0f, async);
    cOnDemandManager::Get()->LoadStadium(otherShape, otherName, 1.0f, async);
    mShape = shape;
    mFadeSpeed = fadeSpeed;
    strcpy(mName, name);
    strcpy(mOtherName, otherName);
    mOtherShape = otherShape;
    mIsStadium = true;
}

// The speed is negative half of the time.
void cFEPictureFader::Reverse()
{
    mFadeSpeed = -mFadeSpeed;
    mFading = true;
    mFaded = false;
}

// Gives the memory for backgrounds and stadiums back.
void cFEPictureFader::Destroy()
{
    cOnDemandManager::Get()->ClearBackgrounds();
    cOnDemandManager::Get()->DeleteBackgroundBuffers();
    cOnDemandManager::Get()->ClearStadiums();
    cOnDemandManager::Get()->DeleteStadiumBuffers();
    strcpy(mName, "");
    strcpy(mOtherName, "");
    mFile = -1;
    mShape = 0;
    mOtherShape = 0;
    mHasOther = false;
}

// Drops both pictures and keeps their memory.
void cFEPictureFader::Clear()
{
    if (mIsBackground) {
        if (strcmp(mName, ""))
            cOnDemandManager::Get()->ClearBackground(mName);
        if (strcmp(mOtherName, ""))
            cOnDemandManager::Get()->ClearBackground(mOtherName);
    } else {
        if (strcmp(mName, ""))
            cOnDemandManager::Get()->ClearStadium(mName);
        if (strcmp(mOtherName, ""))
            cOnDemandManager::Get()->ClearStadium(mOtherName);
        mIsStadium = false;
    }
    strcpy(mName, "");
    strcpy(mOtherName, "");
    mFile = -1;
    mShape = 0;
    mOtherShape = 0;
}
