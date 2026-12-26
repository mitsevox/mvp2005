// The calls the speech library makes into the game.
#include "spch.h"

// Returns the table for the game to fill in before speech starts.
SPCHHostCallbacks* SPCH_GetHostCallbacks(void) {
    return &gSpchHost;
}
