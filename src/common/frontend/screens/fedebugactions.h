// fedebugactions.h: what the lines of the front end's debug menu do. The file name is ours.
#ifndef FEDEBUGACTIONS_H
#define FEDEBUGACTIONS_H

class cMenuAction;

void DumpMemory();
void DumpFrontendMemory();
void DumpBeastMemory();
void DumpAptMemory();
void AddMvpPoints();
void RunPlayerProgression();
void DumpRosters();
void VerifyDatabase();
void SimYears();
void DumpUncompressedRosters();
void DumpDatabase();
void ReloadLayouts();
void PlayNextSong();
void SimulateBack();
void ReleaseAllPlayers();

// Where the date is shown while years are simulated: a line in each of the two menus with
// "Sim Year".
extern cMenuAction* gSimDateLabel;
extern cMenuAction* gOwnerSimDateLabel;
// How many years "Sim Year" plays.
extern int gSimYearCount;

#endif
