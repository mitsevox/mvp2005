// The clock the speech library runs on.
#include "spch.h"

// Returns the time from the game's clock, or 0 when the game has not given one.
int SPCHEXT_gettick(void) {
    if (gSpchHost.getTick) {
        return gSpchHost.getTick(0);
    }
    return 0;
}
