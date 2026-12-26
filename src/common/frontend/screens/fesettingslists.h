// fesettingslists.h: how the pages of the two settings screens (feingamesettings.h and
// feigminisettings.h) find the list on a line. The name of the file is ours.
#ifndef FESETTINGSLISTS_H
#define FESETTINGSLISTS_H

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

// The list of choices on a line of the page.
inline cFETextList* GetChoices(cFEGridGroup* grid, int row) {
    return grid->GetCell(row, 0)->Get("SG1", true)->AsSpinGroup()->Get("TL1", true)->AsTextList();
}

#endif
