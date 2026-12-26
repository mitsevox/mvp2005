#include "font.h"

// Stands in for a font driver's draw call until a real driver is installed.
static void FONT_nulldraw(FONT*, const FONTCHAR*, float, float) {
}

// Optional driver calls. All are empty until FONT_installdriverextensions fills them in.
FONTDRIVEREXT FONTcurrentdriverext = {0};

// The driver in place at startup: text can be drawn but nothing appears.
static FONTDRIVER FONTnulldriver = {FONT_nulldraw};

// The driver every font operation goes through.
FONTDRIVER* FONTcurrentdriver = &FONTnulldriver;

// The built-in font, created by FONT_init.
FONT* FONTstand = 0;
