// The subtitles of the movie player. The game shows none, so the linker dropped the functions and kept these
// tables.

// Five words for the place of a subtitle, and the numbers 0 to 4.
extern const char* const kJustifyNames[] = {"RIGHT", "TOP", "CENTER", "LEFT", "BOTTOM"};
extern const int kJustifyValues[] = {0, 1, 2, 3, 4};

// Thirteen names of settings.
extern const char* const kSubtitleFields[] = {
    "FRAME", "STRINGID", "X", "Y", "WIDTH", "HEIGHT", "JUSTIFY_X", "JUSTIFY_Y", "SHAPE", "A", "R", "G", "B",
};
