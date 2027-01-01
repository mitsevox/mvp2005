// fecreditsfile.h: the text file behind the CREDITS screen, read into one record a line. EA's
// names for these classes are not known.
#ifndef FECREDITSFILE_H
#define FECREDITSFILE_H

#include "gc/exception/floatcolor.h"

// One entry of the credits: up to 13 texts, and how the screen draws them.
class cFECreditsRecord {
public:
    cFECreditsRecord();
    virtual ~cFECreditsRecord();

    virtual bool IsCategory() { return false; }
    virtual bool IsHeading() { return false; }
    virtual bool IsPerson() { return false; }
    virtual bool IsSong() { return false; }
    virtual bool UnusedTest() { return false; } // no kind of record answers yes
    // Adds every field of a line of the file as a text.
    virtual void ReadFields(const char* fields);
    virtual int GetTextCount() { return mTextCount; }
    virtual unsigned short* GetText(int index) { return mTexts[index]; }
    virtual int GetFont() { return mFont; }
    virtual void SetFont(int font) { mFont = font; }
    virtual int GetSecondFont() { return mSecondFont; }
    virtual void SetSecondFont(int font) { mSecondFont = font; }
    virtual cFloatColor GetColor() { return mColor; }
    virtual void SetColor(const cFloatColor& color) { mColor = color; }
    virtual void SetSecondColor(const cFloatColor& color) { mSecondColor = color; }
    virtual cFloatColor GetSecondColor() { return mSecondColor; }
    virtual int GetSpacing() { return mSpacing; }
    virtual void SetSpacing(int spacing) { mSpacing = spacing; }
    virtual void AddText(const char* text);

private:
    unsigned short* mTexts[13];
    int mTextCount;           // 0x34
    int mFont;                // 0x38 of the first text
    int mSecondFont;          // 0x3C
    cFloatColor mColor;       // 0x40 of the first text
    cFloatColor mSecondColor; // 0x50 of the second text
    int mSpacing;             // 0x60 between the record and the one below it
};

// CATEGORY: the title of a part of the credits.
class cFECreditsCategory : public cFECreditsRecord {
public:
    cFECreditsCategory()
    {
        SetFont(20);
        SetSpacing(10);
    }
    virtual bool IsCategory() { return true; }
};

// HEADING: the title of a group of people, in yellow.
class cFECreditsHeading : public cFECreditsRecord {
public:
    cFECreditsHeading() { SetColor(cFloatColor(0xF0, 0xD2, 0x18, 0xFF)); }
    virtual bool IsHeading() { return true; }
};

// PERSON: a name and a job.
class cFECreditsPerson : public cFECreditsRecord {
public:
    cFECreditsPerson() {}
    virtual bool IsPerson() { return true; }
};

// SONG: a piece of music, its title in yellow.
class cFECreditsSong : public cFECreditsRecord {
public:
    cFECreditsSong() { SetColor(cFloatColor(0xF0, 0xD2, 0x18, 0xFF)); }
    virtual bool IsSong() { return true; }
};

// The whole file, one record after the other.
class cFECreditsFile {
public:
    cFECreditsFile(const char* path);
    virtual ~cFECreditsFile();
    void Load(const char* text);
    int GetCount() const { return mCount; }
    cFECreditsRecord* GetRecord(int index) const { return mRecords[index]; }

private:
    cFECreditsRecord* ReadRecord(const char*& cursor, cFECreditsRecord* previous);

    cFECreditsRecord* mRecords[740]; // the one after the last is zero
    int mCount;                      // 0xB90
};

#endif
