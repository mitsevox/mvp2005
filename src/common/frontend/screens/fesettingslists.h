// fesettingslists.h: how the pages of the two settings screens (feingamesettings.h and
// feigminisettings.h) find the list on a line. The name of the file is ours.
#ifndef FESETTINGSLISTS_H
#define FESETTINGSLISTS_H

#include "common/frontend/fegridgroup.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetextlist.h"

// A line of the page. The grid has one column.
inline cFEGroup* GetLine(cFEGridGroup* grid, int row) {
    return grid->GetCell(row, 0);
}

// The list of choices on a line.
inline cFETextList* GetChoices(cFEGridGroup* grid, int row) {
    return GetLine(grid, row)->Get("SG1", true)->AsSpinGroup()->Get("TL1", true)->AsTextList();
}

#endif
