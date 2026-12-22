#include "filesys.h"

#include "realcore/realmem.h"

extern "C" {

// Copies current file-system settings into the caller's versioned options record.
int FILESYS_getopts(FILESYSOPTS* opts) {
    int size = opts->size;
    if (size > (int)sizeof(FILESYSOPTS)) {
        MEM_clear(opts, size);
    }
    gFileSysOpts.FileSysThreadStack = lbl_806EEAAC;
    gFileSysOpts.FileSysThreadStackSize = lbl_806EEAA8;
    MEM_copy(opts, &gFileSysOpts, size);
    return 1;
}

// Updates the file-system settings and supplies the stack details used at startup.
int FILESYS_setopts(const FILESYSOPTS* opts) {
    if (opts->size < (int)sizeof(FILESYSOPTS)) {
        MEM_clear(&gFileSysOpts, sizeof(FILESYSOPTS));
    }
    MEM_copy(&gFileSysOpts, opts, opts->size);
    lbl_806EEAA8 = gFileSysOpts.FileSysThreadStackSize;
    lbl_806EEAAC = gFileSysOpts.FileSysThreadStack;
    return 1;
}

}

// The options in force before the game installs its own callbacks.
FILESYSOPTS gFileSysOpts = {sizeof(FILESYSOPTS), 0, 0, lbl_806EEAAC, lbl_806EEAA8};
