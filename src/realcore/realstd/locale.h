#ifndef REALCORE_REALSTD_LOCALE_H
#define REALCORE_REALSTD_LOCALE_H

// Queries and update selectors for locale data, from the retail libmatd.a DWARF.
enum LOCALESTATE {
    LOCALE_LANGUAGEID,
    LOCALE_LANGUAGECOUNT,
    LOCALE_STRINGCOUNT,
    LOCALE_HASINDEX,
};

// A locale index record maps a stable string ID to an entry in a language's string table.
struct LOCALE_INDEX_ENTRY {
    unsigned char id[2];
    unsigned char stringIndex[2];
};

// In progress. Index layout follows the count and table read by getstringidbyindex.
struct LOCALE_INDEX {
    unsigned char mPad00[8]; // Leading index metadata is unresolved.
    unsigned char entryCount[4];
    unsigned char mPad0C[4]; // The metadata word after the count is unresolved.
    LOCALE_INDEX_ENTRY entries[1];
};

// In progress. Offset fields in the on-disc locale are stored in little-endian order.
struct LocaleHeader {
    unsigned char mPad00[4]; // The leading locale word is unresolved.
    unsigned char indexOffset[4];
    unsigned char flags;
    unsigned char mPad09[3]; // Fields between flags and the language count are unresolved.
    unsigned char languageCount[2];
    unsigned short language;
    unsigned char languageOffsets[1][4];
};

// In progress. Each language has its own string offsets, relative to the language block.
struct LocaleLanguage {
    unsigned char mPad00[0xC]; // Leading language metadata is unresolved.
    unsigned char stringCount[4];
    unsigned char stringOffsets[1][4];
};

extern "C" {
void LOCALE_setstate(void* locale, LOCALESTATE state, unsigned short value);
const unsigned short* LOCALE_getstr(const void* locale, int stringId);
void* LOCALE_create(void* locale, int swapStrings);
}

#endif
