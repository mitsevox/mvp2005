// The calls the speech library makes into the game.
#include "spch.h"

#include <csis/csis.h>
#include <string.h>

// Returns the table for the game to fill in before speech starts.
SPCHHostCallbacks* SPCH_GetHostCallbacks(void) {
    return &gSpchHost;
}
