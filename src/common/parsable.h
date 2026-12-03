// parsable.h: the base of the members a tuning record reads from text (cTunables::AddParsable).
// Its pooled constructor (0x80356798) and its vtable (0x8065D430) are in game code, and EA's file
// for it is not known, so this header's path and every name in it are ours (evidence.tsv).
#ifndef PARSABLE_H
#define PARSABLE_H

// A value that reads itself from text: a curve (cSpline), an animation's weight list. The base
// has no members of its own and no destructor: its vtable (0x18 bytes) holds only Parse. The
// classes built on it declare their own virtual destructors.
class cParsable {
public:
    cParsable();

    // Reads the value from text, size bytes long, replacing what it held.
    virtual void Parse(const char* text, int size) = 0;
};

#endif
