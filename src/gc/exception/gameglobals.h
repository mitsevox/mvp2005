// gameglobals.h: the variables of the game loop's file and of the start-up's that the rest of the game
// reads or sets: what is drawn, what the debug pages change, and a few numbers. The file name is ours.
#ifndef GAMEGLOBALS_H
#define GAMEGLOBALS_H

// Whether debug text is shown.
extern bool gDrawDebugText;

// How many ticks of the clock the frame that is being drawn makes up for.
extern int gFrameTicks;

// What is drawn. The debug pages change these.
extern bool gDrawFPSCounter;
extern bool gDrawStadium;
extern bool gDrawPlayers;
extern bool gPBCursorsVisible; // the cursors of the pitcher's and the batter's pictures over the play
extern bool gPBMetersVisible;  // their meters. Nothing reads it

// The settings of the tuning record cBeastGlobals that start off.
extern bool gHideIndicators; // nothing reads it
extern bool gHideBall;
extern bool gDisplayNames;

// How many demonstrations the menus have started.
extern int gDemoCount;

// What the random numbers of the program were started with.
extern int gRandomSeed;

// The line "Log Audio" of the front end's debug menu. Nothing else reads it.
extern bool gLogAudio;

// The strikes that make an out.
extern const int* gStrikesForOut;

#endif
