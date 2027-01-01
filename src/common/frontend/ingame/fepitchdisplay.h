// fepitchdisplay.h: where the pitching meter shows what is thrown. The names are ours
// (evidence.tsv).
#ifndef FEPITCHDISPLAY_H
#define FEPITCHDISPLAY_H

class cFloatColor;

class cFEPitchDisplay {
public:
    cFEPitchDisplay() {}
    virtual ~cFEPitchDisplay() {}

    // Does nothing in either class that has it.
    virtual void OnReset() = 0;
    // The pitches to pick from.
    virtual void SetPitchTypesShown(bool shown) {}
    // The meter of a throw to the plate.
    virtual void SetPitcherMeterShown(int shown) {}
    // Whether the pitcher let go of the ball too early, too late or just right.
    virtual void ShowPitchTiming(int early, int late) {}
    // Colors the two parts of the picture that belongs to a pitch.
    virtual void SetPitchColors(int unused, int unused2, const cFloatColor* outer,
                                const cFloatColor* inner) {}
};

#endif
