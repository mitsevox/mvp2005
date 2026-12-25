// The UEFA and FIFA maps place the public card requests in this unit.
#include "gc_messages.h"
#include "locale.h"

#include <string.h>

// The name of the memory card that was asked for last.
unsigned short lbl_806AB558[48];

namespace Realmc {

// Queues card startup with the configured request options.
void GCInterface::TrcStartGame(const StartGameInfo& settings) {
    CheckVersion();
    mpMutex->Lock();
    TaskTrcStartGame& task = gTaskTrcStartGame;
    task.Clear();
    task.TaskTrc::Init(true);
    task.mCard = settings.mCard;
    task.mStartGameInfo = settings;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues the public card-presence request for the selected slot.
void GCInterface::TrcCardExists(const CardID& card) {
    mpMutex->Lock();
    TaskTrc& task = gTaskTrcCardExists;
    task.Clear();
    task.TaskTrc::Init(true);
    task.mCard = card;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a capacity query and attaches the selected slot to its result.
void GCInterface::TrcGetCardInfo(const CardID& card) {
    mpMutex->Lock();
    TaskTrcGetCardInfo& task = gTaskTrcGetCardInfo;
    task.Clear();
    task.TaskTrc::Init(true);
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
    TaskTrcLoadFile& task = gTaskTrcLoadFile;
    task.Clear();
    task.TaskTrc::Init(true);
    task.mCard = selectedCard;
    task.mFileInfo = file;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a save-file write using the caller's options.
void GCInterface::TrcSaveFile(const CardID& card, const FileInfo& file) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    TaskTrcSaveFile& task = gTaskTrcSaveFile;
    task.Clear();
    task.TaskTrc::Init(true);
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
    TaskTrcListFiles& task = gTaskTrcListFiles;
    task.Clear();
    task.TaskTrc::Init(true);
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
    TaskTrcDeleteFile& task = gTaskTrcDeleteFile;
    task.Clear();
    task.TaskTrc::Init(true);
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
    TaskCardExists& task = gTaskCardExists;
    task.GcTask::Init(true);
    task.mCard = selectedCard;
    task.mUnk20 = 0;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a capacity query for the selected slot.
void GCInterface::GetCardInfo(const CardID& card) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    GcTask& task = gTaskGetCardInfo;
    task.GcTask::Init(true);
    task.mCard = selectedCard;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a mount for the selected slot.
void GCInterface::Mount(const CardID& card) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    GcTask& task = gTaskMount;
    task.GcTask::Init(true);
    task.mCard = selectedCard;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues an unmount for the selected slot.
void GCInterface::Unmount(const CardID& card) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    GcTask& task = gTaskUnmount;
    task.GcTask::Init(true);
    task.mCard = selectedCard;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues an open using the caller's file information and mode.
void GCInterface::OpenFile(const CardID& card, const FileInfo& file, FileOpenMode mode) {
    mpMutex->Lock();
    const CardID selectedCard = card;
    TaskOpen& task = gTaskOpen;
    task.GcTask::Init(true);
    task.mCard = selectedCard;
    task.mFileInfo = &file;
    task.mMode = mode;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues closure of an open memory-card descriptor.
void GCInterface::CloseFile(OpenFileDescriptor* file) {
    mpMutex->Lock();
    TaskFileHandle& task = gTaskCloseFile;
    task.GcTask::Init(true);
    task.mFile = file;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a read into the caller's buffer.
void GCInterface::Read(OpenFileDescriptor* file, void* buffer, int count) {
    mpMutex->Lock();
    TaskTransfer& task = gTaskRead;
    task.GcTask::Init(true);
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
    TaskTransfer& task = gTaskWrite;
    task.GcTask::Init(true);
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
    TaskSeek& task = gTaskSeek;
    task.GcTask::Init(true);
    task.mFile = file;
    task.mOffset = offset;
    task.mFrom = from;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a flush of pending writes on the open descriptor.
void GCInterface::Flush(OpenFileDescriptor* file) {
    mpMutex->Lock();
    TaskFileHandle& task = gTaskFlush;
    task.GcTask::Init(true);
    task.mFile = file;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues deletion of the named file from the selected slot.
void GCInterface::DeleteFile(const CardID& card, const char*, const char* fileName) {
    mpMutex->Lock();
    TaskDeleteFile& task = gTaskDeleteFile;
    const CardID selectedCard = card;
    task.GcTask::Init(true);
    task.mCard = selectedCard;
    strncpy(task.mFileName, fileName, sizeof(task.mFileName));
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a change of attributes for the named file.
void GCInterface::SetFileAttribute(const CardID& card, const char*, const char* fileName, FileAttribute attributes) {
    mpMutex->Lock();
    TaskSetAttribute& task = gTaskSetAttribute;
    const CardID selectedCard = card;
    task.GcTask::Init(true);
    task.mCard = selectedCard;
    strncpy(task.mFileName, fileName, sizeof(task.mFileName));
    task.mAttribute = attributes;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

// Queues a fresh directory search on the selected card.
void GCInterface::FindFile(const CardID& card, const char*, const char* fileName) {
    mpMutex->Lock();
    TaskFind& task = gTaskFind;
    const CardID selectedCard = card;
    task.GcTask::Init(true);
    task.mCard = selectedCard;
    strncpy(task.mFileName, fileName, sizeof(task.mFileName));
    task.mFoundCount = 0;
    task.mTaskManager->StartTask(&task);
    mpMutex->Unlock();
}

}
