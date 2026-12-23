// pitches.h: the kinds of pitches. The path is ours.
#ifndef COMMON_DATABASE_PITCHES_H
#define COMMON_DATABASE_PITCHES_H

// The pitches by their code, after EA's names for them. Code 0 is EA's "none"; the player generator uses it
// for the fastball that every pitcher has.
enum ePitch {
    PITCHTYPE_NONE,
    PITCH_CHANGEUP,
    PITCH_CURVE,
    PITCH_KNUCKLE,
    PITCH_SCREWBALL,
    PITCH_SINKER,
    PITCH_SLIDER,
    PITCH_SPLITFINGER,
    PITCH_TWOSEAM,
    PITCH_CUTTER,
    PITCH_CIRCLECHANGE,
    PITCH_FORKBALL,
    PITCH_KNUCKLECURVE,
    PITCH_PALMBALL,
    PITCH_SLURVE,
    PITCH_FASTBALL,
    NUM_PITCHES
};

#endif
