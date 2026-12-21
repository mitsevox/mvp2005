// fescreenfile.h: cFEScreenFile, which builds a screen from its text file: one line per element,
// "type:value,value,...". In progress: the code runs from 0x800B975C to 0x800C1C8C. The path and
// the names are ours (evidence.tsv).
#ifndef FESCREENFILE_H
#define FESCREENFILE_H

class cFEScreenFile {
public:
    // How far an element is turned, in radians. Files up to version 77 give a number of quarter
    // turns, later ones degrees.
    float ReadAngle(int value, int version);
};

// The whole number at the start of a text.
int ReadInt(const char* text);

#endif
