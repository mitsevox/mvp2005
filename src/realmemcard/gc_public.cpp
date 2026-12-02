// The UEFA and FIFA maps place the public card requests in this unit.
#include "gc_interface.h"
#include "locale.h"

#include <string.h>

extern unsigned short lbl_806AB558[];
extern Realmc::GCInterface* lbl_806EEA60;
extern Realmc::TaskTrcStartGame lbl_806AAEB0;
extern Realmc::TaskTrc lbl_806AAF2C;
extern Realmc::TaskTrcSaveFile lbl_806AAF90;
extern Realmc::TaskTrcLoadFile lbl_806AB010;
extern Realmc::TaskTrcDeleteFile lbl_806AB074;
extern Realmc::TaskTrcGetCardInfo lbl_806AAF58;
extern Realmc::TaskTrcListFiles lbl_806AB0DC;
extern Realmc::GcTask lbl_806AB17C;
extern Realmc::GcTask lbl_806AB19C;
extern Realmc::GcTask lbl_806AB1BC;
extern Realmc::TaskCardExists lbl_806AB158;
extern Realmc::TaskOpen lbl_806AB1DC;
extern Realmc::TaskFileHandle lbl_806AB204;
extern Realmc::TaskTransfer lbl_806AB228;
extern Realmc::TaskTransfer lbl_806AB258;
extern Realmc::TaskSeek lbl_806AB288;
extern Realmc::TaskFileHandle lbl_806AB2B4;
extern Realmc::TaskNamedFile lbl_806AB2D8;
extern Realmc::TaskSetAttribute lbl_806AB31C;
extern Realmc::TaskFind lbl_806AB364;

namespace Realmc {

// Queues card startup with the configured request options.
void GCInterface::TrcStartGame(const StartGameInfo& settings) {
    CheckVersion();
    mpMutex->Lock();
    TaskTrcStartGame& task = lbl_806AAEB0;
    task.Clear();
    task.InitCardTask(true);
    task.mCard = settings.mCard;
    task.mStartGameInfo = settings;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues the public card-presence request for the selected slot.
void GCInterface::TrcCardExists(const CardID& card) {
    mpMutex->Lock();
    TaskTrc& task = lbl_806AAF2C;
    task.Clear();
    task.InitCardTask(true);
    task.mCard = card;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a capacity query and attaches the selected slot to its result.
void GCInterface::TrcGetCardInfo(const CardID& card) {
    mpMutex->Lock();
    TaskTrcGetCardInfo& task = lbl_806AAF58;
    task.Clear();
    task.InitCardTask(true);
    task.mCard = card;
    memset(&task.mCardInfo, 0, sizeof(task.mCardInfo));
    task.mCardInfo.mCard = card;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues reading the selected save file.
void GCInterface::TrcLoadFile(const CardID& card, const FileInfo& file) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    TaskTrcLoadFile& task = lbl_806AB010;
    task.Clear();
    task.InitCardTask(true);
    task.mCard = selectedCard;
    task.mFileInfo = file;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a save-file write using the caller's options.
void GCInterface::TrcSaveFile(const CardID& card, const FileInfo& file) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    TaskTrcSaveFile& task = lbl_806AAF90;
    task.Clear();
    task.InitCardTask(true);
    task.mCard = selectedCard;
    task.mFileInfo = file;
    task.mSavedFileName = task.mFileInfo.mName;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a file listing for the selected slot and directory filter.
void GCInterface::TrcListFiles(const CardID& card, const FileInfo& file) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    TaskTrcListFiles& task = lbl_806AB0DC;
    task.Clear();
    task.InitCardTask(true);
    task.mCard = selectedCard;
    task.mFileInfo = file;
    task.mUnk78 = 4;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues deletion of the selected save file.
void GCInterface::TrcDeleteFile(const CardID& card, const FileInfo& file) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    TaskTrcDeleteFile& task = lbl_806AB074;
    task.Clear();
    task.InitCardTask(true);
    task.mCard = selectedCard;
    task.mFileInfo = file;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Returns the name of the selected slot in the shared card-name buffer.
unsigned short* GCInterface::GetCardName(const CardID& card) {
    return GetCardName(card, lbl_806AB558, 96);
}

// Formats the selected slot's localized name for the caller's buffer.
unsigned short* GCInterface::GetCardName(const CardID& card, unsigned short* buffer, int length) {
    lbl_806EEA60->mpMutex->Lock();
    memset(buffer, 0, length * sizeof(unsigned short));

    unsigned short slot[2] = {0};
    slot[0] = 'A';
    slot[0] += card.mChannel;
    const unsigned short* text = Locale::GetString(33, "s", slot);
    int bytes = Locale::GetWstrLength(text) * sizeof(unsigned short);
    if (bytes > length) {
        bytes = length;
    }
    memcpy(buffer, text, bytes);
    lbl_806EEA60->mpMutex->Unlock();
    return buffer;
}

// Queues a check for usable media in the selected slot.
void GCInterface::CardExists(const CardID& card) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    TaskCardExists& task = lbl_806AB158;
    task.ResetCardState(true);
    task.mCard = selectedCard;
    task.mUnk20 = 0;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a capacity query for the selected slot.
void GCInterface::GetCardInfo(const CardID& card) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    GcTask& task = lbl_806AB17C;
    task.ResetCardState(true);
    task.mCard = selectedCard;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a mount for the selected slot.
void GCInterface::Mount(const CardID& card) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    GcTask& task = lbl_806AB19C;
    task.ResetCardState(true);
    task.mCard = selectedCard;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues an unmount for the selected slot.
void GCInterface::Unmount(const CardID& card) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    GcTask& task = lbl_806AB1BC;
    task.ResetCardState(true);
    task.mCard = selectedCard;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues an open using the caller's file information and mode.
void GCInterface::OpenFile(const CardID& card, const FileInfo& file, FileOpenMode mode) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    TaskOpen& task = lbl_806AB1DC;
    task.ResetCardState(true);
    task.mCard = selectedCard;
    task.mFileInfo = &file;
    task.mMode = mode;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues closure of an open memory-card descriptor.
void GCInterface::CloseFile(OpenFileDescriptor* file) {
    mpMutex->Lock();
    TaskFileHandle& task = lbl_806AB204;
    task.ResetCardState(true);
    task.mFile = file;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a read into the caller's buffer.
void GCInterface::Read(OpenFileDescriptor* file, void* buffer, int count) {
    mpMutex->Lock();
    TaskTransfer& task = lbl_806AB228;
    task.ResetCardState(true);
    task.mFile = file;
    task.mBuffer = buffer;
    task.mByteCount = count;
    task.mUnk2C = 0;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a write from the caller's buffer.
void GCInterface::Write(OpenFileDescriptor* file, void* buffer, int count) {
    mpMutex->Lock();
    TaskTransfer& task = lbl_806AB258;
    task.ResetCardState(true);
    task.mFile = file;
    task.mBuffer = buffer;
    task.mByteCount = count;
    task.mUnk2C = 0;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a new cursor position for the open descriptor.
void GCInterface::Seek(OpenFileDescriptor* file, int offset, SeekFrom from) {
    mpMutex->Lock();
    TaskSeek& task = lbl_806AB288;
    task.ResetCardState(true);
    task.mFile = file;
    task.mOffset = offset;
    task.mFrom = from;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a flush of pending writes on the open descriptor.
void GCInterface::Flush(OpenFileDescriptor* file) {
    mpMutex->Lock();
    TaskFileHandle& task = lbl_806AB2B4;
    task.ResetCardState(true);
    task.mFile = file;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues deletion of the named file from the selected slot.
void GCInterface::DeleteFile(const CardID& card, const char*, const char* fileName) {
    mpMutex->Lock();
    TaskNamedFile& task = lbl_806AB2D8;
    const CardID selectedCard = card;
    task.ResetCardState(true);
    task.mCard = selectedCard;
    strncpy(task.mFileName, fileName, sizeof(task.mFileName));
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a change of attributes for the named file.
void GCInterface::SetFileAttribute(const CardID& card, const char*, const char* fileName, FileAttribute attributes) {
    mpMutex->Lock();
    TaskSetAttribute& task = lbl_806AB31C;
    const CardID selectedCard = card;
    task.ResetCardState(true);
    task.mCard = selectedCard;
    strncpy(task.mFileName, fileName, sizeof(task.mFileName));
    task.mAttribute = attributes;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a fresh directory search on the selected card.
void GCInterface::FindFile(const CardID& card, const char*, const char* fileName) {
    mpMutex->Lock();
    TaskFind& task = lbl_806AB364;
    const CardID selectedCard = card;
    task.ResetCardState(true);
    task.mCard = selectedCard;
    strncpy(task.mFileName, fileName, sizeof(task.mFileName));
    task.mFoundCount = 0;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

}
