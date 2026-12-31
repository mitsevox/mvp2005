// The subtitles of the movie player, read from a text file. The game shows none, so the linker dropped the
// functions and kept these tables.

// How a subtitle is set: the words that the file uses, and the value of each.
extern const char* const kJustifyNames[] = {"RIGHT", "TOP", "CENTER", "LEFT", "BOTTOM"};
extern const int kJustifyValues[] = {0, 1, 2, 3, 4};

// The names of a subtitle's settings.
extern const char* const kSubtitleFields[] = {
    "FRAME", "STRINGID", "X", "Y", "WIDTH", "HEIGHT", "JUSTIFY_X", "JUSTIFY_Y", "SHAPE", "A", "R", "G", "B",
};
