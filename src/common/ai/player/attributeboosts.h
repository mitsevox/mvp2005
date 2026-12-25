// attributeboosts.h: what each rating gains in a game of the majors and of the minor leagues. The
// tables stand in front of the debug menu's statics in the player object's .data, so a header read
// before debugpages.h holds them. The file name is ours.
#ifndef ATTRIBUTEBOOSTS_H
#define ATTRIBUTEBOOSTS_H

// One value for each slot of eAttr.
static int sMajorLeagueBoosts[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static int sMinorLeagueBoosts[] = { 0, 20, 20, 10, 0, 20, 30, 0, 0, 0, 15, 15, 0, 20, 25 };

#endif
