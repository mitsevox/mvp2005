#include "common/frontend/fetransitionactions.cpp"
#include "common/frontend/fetransitionconditions.cpp"
#include "common/frontend/festatemachine.cpp"
#include "common/frontend/festate.cpp"
#include "common/frontend/fesettings.cpp"
#include "common/frontend/femanager.cpp"
#include "common/frontend/femovieplayer.cpp"
#include "common/frontend/fescreenfactory.cpp"
#include "common/frontend/fescreendata.cpp"
#include "common/frontend/archiveload.h"
#include "common/frontend/archivetext.h"
#include "common/frontend/fepictureloader.h"

#include "common/assetmanager/assetmanager.h"

extern "C" void fn_80378C5C(const char* text, unsigned int count, char* output, unsigned int capacity,
                            const char* separators, unsigned int finalSeparator, int* copied);
extern const char lbl_805C2E58[];
extern const char* lbl_8061A324;
extern const char lbl_805B6F58[];
extern const float lbl_805BBE14;

// Copies the next non-comment line and reports whether it found one.
extern "C" int ReadArchiveRecordLine(const char*& cursor, char* output, unsigned int)
{
    unsigned int copied = 0;
    do {
        fn_80378B68(cursor, 256, output, 256, lbl_805C2E58, 1, &copied);
        if (!copied)
            return 0;
        cursor += copied + 1;
    } while (output[0] == '#');
    return 1;
}

// Copies a bounded field and skips one byte after the copied text.
extern "C" int ReadArchiveRecordField(const char*& cursor, char* output, unsigned int capacity)
{
    int copied = 0;
    fn_80378C5C(cursor, capacity, output, capacity, lbl_8061A324, 2, &copied);
    if (!copied)
        return 0;
    cursor += copied + 1;
    return 1;
}

// Opens the archive long enough to populate the resident records.
ArchiveTextReader::ArchiveTextReader(const char* path)
{
    for (int record = 0; record < 740; ++record)
        mRecords[record] = 0;
    mCount = 0;
    char* data = (char*)fn_802B9300(path, 256, 14, 0);
    Load(data);
    ReleaseResourceArchiveBuffer(data, 14);
}

// Each populated slot owns the record it points to.
ArchiveTextReader::~ArchiveTextReader()
{
    for (int record = 0; record < mCount; ++record) {
        delete mRecords[record];
        mRecords[record] = 0;
    }
}

// Passes the preceding record to the decoder and leaves a null sentinel.
void ArchiveTextReader::Load(const char* text)
{
    ArchiveTextRecord* previous = 0;
    int index = -1;
    do {
        ++index;
        mRecords[index] = ReadRecord(text, previous);
    } while ((previous = mRecords[index]) != 0);
    mCount = index;
}

// Starts with no path, file request, buffer, or listeners.
ArchiveLoadRequest::ArchiveLoadRequest()
{
    Reset();
}

// The zero stage leaves the slot available for a new request.
bool ArchiveLoadRequest::IsActive() const
{
    return mStage != 0;
}

// A finished request can release its archive buffer.
bool ArchiveLoadRequest::IsFinished() const
{
    return mStage == 6;
}

// Stage one is the initial pending stage.
bool ArchiveLoadRequest::HasLeftPendingStage() const
{
    return mStage != 1;
}

// Returns the current stage of the request.
int ArchiveLoadRequest::GetStage() const
{
    return mStage;
}

// Returns the request's stored kind.
int ArchiveLoadRequest::GetKind() const
{
    return mKind;
}

// Borrows the path from the request's own storage.
const char* ArchiveLoadRequest::GetPath() const
{
    return mPath;
}

// Returns the registered listener count.
int ArchiveLoadRequest::CountListeners() const
{
    return mListenerCount;
}

// A null pointer means the indexed listener slot is vacant.
bool ArchiveLoadRequest::HasListener(int index) const
{
    return mListeners[index] != 0;
}

// Returns the listener in the indexed slot.
ArchiveLoadListener* ArchiveLoadRequest::GetListener(int index) const
{
    return mListeners[index];
}

// Returns the scalar passed along with the indexed listener.
float ArchiveLoadRequest::GetListenerValue(int index) const
{
    return mListenerValues[index];
}

// Borrows the buffer associated with the current request.
char* ArchiveLoadRequest::GetBuffer() const
{
    return mBuffer;
}

// Returns the handle used by the asynchronous file interface.
int ArchiveLoadRequest::GetFileRequest() const
{
    return mFileRequest;
}

// Clears the slot and resets every listener to its initial value.
void ArchiveLoadRequest::Reset()
{
    mPath[0] = lbl_805B6F58[0];
    mKind = 0;
    mStage = 0;
    mListenerCount = 0;
    for (int index = 0; index < 9; ++index) {
        mListeners[index] = 0;
        mListenerValues[index] = lbl_805BBE14;
    }
    mUnk454 = 0;
    mFileRequest = 0;
    mBuffer = 0;
    mBufferSize = 0;
    mUnk464 = 0;
}

// Releases buffers for finished requests and makes their slots reusable.
void cFEPictureLoader::ReleaseFinished()
{
    for (int index = 0; index < 10; ++index) {
        ArchiveLoadRequest& archive = mArchives[index];
        if (archive.IsActive() && archive.GetStage() == 6) {
            archive.ReleaseBuffer();
            archive.Reset();
        }
    }
}

// Polls each request before dispatching the ready queue entries.
void cFEPictureLoader::Poll()
{
    for (int index = 0; index < 10; ++index)
        mArchives[index].Poll();
    DispatchReady();
}

#include "common/frontend/felayout.cpp"
#include "common/frontend/febutton.cpp"
#include "common/frontend/feelement.cpp"
#include "common/frontend/feframe.cpp"
#include "common/frontend/fegridgroup.cpp"
#include "common/frontend/fegroup.cpp"
#include "common/frontend/fehscroll.cpp"
#include "common/frontend/fescreenanim.cpp"
#include "common/frontend/feitemlist.cpp"
#include "common/frontend/ferect.cpp"
#include "common/frontend/ferepeat.cpp"
#include "common/frontend/fescroll.cpp"
#include "common/frontend/feshape.cpp"
#include "common/frontend/feshapelist.cpp"
#include "common/frontend/feskushapelist.cpp"
#include "common/frontend/fespingroup.cpp"
#include "common/frontend/fetext.cpp"
#include "common/frontend/fetextbutton.cpp"
#include "common/frontend/fetextlist.cpp"
#include "common/frontend/fevscroll.cpp"
#include "common/frontend/fedemo.cpp"
#include "common/frontend/fescreen.cpp"
#include "common/frontend/screens/fehrdoptions.cpp"
#include "common/frontend/screens/fepsdoptions.cpp"
#include "common/frontend/screens/fedueloptions.cpp"
#include "common/frontend/screens/feingameboxscore.cpp"
#include "common/frontend/screens/fecontrollermenu.cpp"
#include "common/frontend/screens/feingamectrlrmenu.cpp"
#include "common/frontend/screens/feingameendofgame.cpp"
#include "common/frontend/screens/femanageroptions.cpp"
#include "common/frontend/screens/fescenariooptions.cpp"
#include "common/frontend/screens/feminigames.cpp"
#include "common/frontend/screens/femgresults.cpp"
#include "common/frontend/screens/femgbattingoptions.cpp"
#include "common/frontend/screens/femgpitchingoptions.cpp"
#include "common/frontend/screens/fehudpanel.cpp"
#include "common/frontend/screens/feigminioptions.cpp"
#include "common/frontend/screens/feingametuningsel.cpp"
#include "common/frontend/screens/febullpen.cpp"
#include "common/frontend/screens/feingamehrd.cpp"
#include "common/frontend/screens/femgpausemenu.cpp"
#include "common/frontend/screens/femgroundsum.cpp"
#include "common/frontend/screens/femggamesum.cpp"
#include "common/frontend/screens/fepausemenu.cpp"
#include "common/frontend/screens/fereplayenter.cpp"
#include "common/frontend/screens/fereplayexit.cpp"
#include "common/frontend/feingame.cpp"
#include "common/frontend/screens/feminigamehud.cpp"
#include "common/frontend/screens/femghiscores.cpp"
#include "common/frontend/screens/feigtutorial.cpp"
#include "common/frontend/fenavbar.cpp"
#include "common/frontend/fepopup.cpp"
#include "common/frontend/fehelplayout.cpp"
