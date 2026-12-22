// fepictureloader.h: loads the pictures that the menus show, such as faces, trophies and parts of a
// stadium, while the screen is already up. The names are ours (evidence.tsv).
#ifndef FEPICTURELOADER_H
#define FEPICTURELOADER_H

#include "common/frontend/archiveload.h"

// Has room for ten pictures that are on their way from the disc. A screen says how many it needs when
// it comes up and stops the loading when it goes away. In progress.
class cFEPictureLoader {
public:
    static cFEPictureLoader* Get(); // 0x800C33D0

    void SetSlotCount(int count); // 0x800C3AB4: ten at the most.
    void ReleaseFinished();
    void Poll();
    void DispatchReady();
    void CancelLoads();           // 0x800C3BE0

private:
    char mPad0[0x9C]; // State preceding the embedded requests.
    ArchiveLoadRequest mArchives[10];
};

#endif
