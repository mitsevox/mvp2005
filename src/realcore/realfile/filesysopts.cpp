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

// Builds the initial options record from the platform's thread stack settings.
static inline FILESYSOPTS defaultOptions() {
    FILESYSOPTS opts = {};
    opts.FileSysThreadStack = lbl_806EEAAC;
    opts.FileSysThreadStackSize = lbl_806EEAA8;
    opts.size = sizeof(opts);
    return opts;
}

// Supplies the versioned options before the game installs its file-system callbacks.
FILESYSOPTS gFileSysOpts = defaultOptions();
