// widescreen.h: keeps what is flat on the screen in its true shape while the picture is wide
// (renderclientpool.cpp). Names are ours (evidence.tsv).
#ifndef WIDESCREEN_H
#define WIDESCREEN_H

// For qsort, on the pictures and on the lines of text of the pool (renderclientpool.h).
int CompareQuads(const void* a, const void* b);
int CompareTexts(const void* a, const void* b);

// While it is on, a wide picture keeps what is drawn as far from the middle as the given one of the
// menus' 640 columns would be if the picture were stretched.
void SetWideScreenShift(bool on, int x);

// These change a position and a width, in parts of the screen, so that the shapes of a normal picture are
// kept in a wide one. What is absolute is only moved by SetWideScreenShift. With keepX the width is fitted
// and the position is not. Neither changes the second value.
void FitToWideScreenX(float* x, float* y, int absolute, int keepX);
void FitToWideScreenWidth(float* width, float* height, int absolute, int keepX);

// The opposite for a column.
void StretchToWideScreen(int* x, int* y, int stretch);

#endif
