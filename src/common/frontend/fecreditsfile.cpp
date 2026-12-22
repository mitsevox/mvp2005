#include "common/frontend/fecreditsfile.h"

#include "common/assetmanager/assetmanager.h"
#include "common/database/databaselocale.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

extern "C" void fn_80378C5C(const char* text, unsigned int count, char* output,
                            unsigned int capacity, const char* separators,
                            unsigned int finalSeparator, int* copied);
extern const char lbl_805C2E58[];

// The first word of a line says what the line is.
enum eCreditsTag {
    CREDITS_TAG_CATEGORY,
    CREDITS_TAG_HEADING,
    CREDITS_TAG_PERSON,
    CREDITS_TAG_SONG,
    CREDITS_TAG_LINE, // one more text for the record before it
    CREDITS_TAG_END,
    CREDITS_TAG_COUNT
};

static const char* sCreditsTags[CREDITS_TAG_COUNT] = {
    "CATEGORY", "HEADING", "PERSON", "SONG", "LINE", "END",
};

static const char* sFieldSeparators = "\t\r";

// Copies the next line that is not a comment. False when there is none.
extern "C" int ReadCreditsLine(const char*& cursor, char* output, unsigned int)
{
    unsigned int copied = 0;
    do {
        fn_80378B68(cursor, 256, output, 256, lbl_805C2E58, 1, &copied);
        if (!copied)
            return 0;
        cursor += copied + 1;
    } while (output[0] == '#');
    return 1;
}

// Copies the next field of a line and steps over the separator behind it. False at the line's
// end.
extern "C" int ReadCreditsField(const char*& cursor, char* output, unsigned int capacity)
{
    int copied = 0;
    fn_80378C5C(cursor, capacity, output, capacity, sFieldSeparators, 2, &copied);
    if (!copied)
        return 0;
    cursor += copied + 1;
    return 1;
}

// Reads the whole file, then lets go of its text.
cFECreditsFile::cFECreditsFile(const char* path)
{
    for (int record = 0; record < 740; ++record)
        mRecords[record] = 0;
    mCount = 0;
    char* data = (char*)fn_802B9300(path, 256, 14, 0);
    Load(data);
    ReleaseResourceArchiveBuffer(data, 14);
}

// Lets go of every record.
cFECreditsFile::~cFECreditsFile()
{
    for (int record = 0; record < mCount; ++record) {
        delete mRecords[record];
        mRecords[record] = 0;
    }
}

// Reads records until the file's END, and counts them.
void cFECreditsFile::Load(const char* text)
{
    cFECreditsRecord* previous = 0;
    int index = -1;
    do {
        ++index;
        mRecords[index] = ReadRecord(text, previous);
    } while ((previous = mRecords[index]) != 0);
    mCount = index;
}

// Reads the next record. A LINE adds its text to the previous record and reading goes on. Zero at
// the file's END, or at a word that is not known.
cFECreditsRecord* cFECreditsFile::ReadRecord(const char*& cursor, cFECreditsRecord* previous)
{
    char tag[16];
    char line[400];
    const char* fields = line;
    bool done = false;
    cFECreditsRecord* record = 0;

    do {
        if (!ReadCreditsLine(cursor, line, sizeof(line) - 1))
            return 0;

        fields = line;
        ReadCreditsField(fields, tag, 10);

        int kind;
        for (kind = 0; kind < CREDITS_TAG_COUNT; kind++) {
            if (!strcmp(tag, sCreditsTags[kind]))
                break;
        }

        if (kind >= CREDITS_TAG_COUNT) {
            char message[100];
            sprintf(message, "Unhandled tag: %s", tag);
            return 0;
        }

        if (kind == CREDITS_TAG_CATEGORY)
            record = new ((cMemHeap*)0x100) cFECreditsCategory();
        else if (kind == CREDITS_TAG_PERSON)
            record = new ((cMemHeap*)0x100) cFECreditsPerson();
        else if (kind == CREDITS_TAG_HEADING)
            record = new ((cMemHeap*)0x100) cFECreditsHeading();
        else if (kind == CREDITS_TAG_SONG)
            record = new ((cMemHeap*)0x100) cFECreditsSong();
        else if (kind == CREDITS_TAG_LINE)
            previous->AddText(fields);
        else if (kind == CREDITS_TAG_END)
            return 0;

        if (record) {
            done = true;
            record->ReadFields(fields);
        }
    } while (!done);
    return record;
}

// No texts yet, all of it in light gray.
cFECreditsRecord::cFECreditsRecord()
{
    for (int text = 0; text < 13; text++)
        mTexts[text] = 0;
    cFloatColor gray(0xC0, 0xC0, 0xC0, 0xFF);
    mTextCount = 0;
    mFont = 23;
    mSecondFont = 23;
    mColor = gray;
    mSecondColor = gray;
    mSpacing = 5;
}

// Lets go of the texts.
cFECreditsRecord::~cFECreditsRecord()
{
    for (int text = 0; text < mTextCount; text++) {
        delete[] mTexts[text];
        mTexts[text] = 0;
    }
}

// Keeps a copy of a text. Line ends become spaces, and the PC's trademark sign the one of the
// game's own fonts.
void cFECreditsRecord::AddText(const char* text)
{
    mTexts[mTextCount] = new ((cMemHeap*)0x100) unsigned short[strlen(text) + 1];
    USTR_frombytes(mTexts[mTextCount], (const unsigned char*)text);
    for (unsigned short* letter = mTexts[mTextCount]; *letter; letter++) {
        if (*letter == '\n' || *letter == '\r')
            *letter = ' ';
        if (*letter == 0x99)
            *letter = lbl_8061977C->GetText(0x337E)[0];
    }
    mTextCount++;
}

// Adds each field of a line as a text.
void cFECreditsRecord::ReadFields(const char* fields)
{
    char field[400];
    while (ReadCreditsField(fields, field, sizeof(field) - 1))
        AddText(field);
}
