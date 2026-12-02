// Both SN maps place the locale routines in locale.cpp. The preceding
// realmath tail and the following file boundary remain provisional.
#include "locale.h"

#include <stdlib.h>

// Reads a 16-bit field from the little-endian locale stream.
static inline unsigned int ReadLocale16(const unsigned char* bytes) {
    return (bytes[1] << 8) | bytes[0];
}

// Reads a 32-bit field from the little-endian locale stream.
static inline unsigned int ReadLocale32(const unsigned char* bytes) {
    return ((unsigned int)bytes[3] << 24) | (bytes[2] << 16) | (bytes[1] << 8) | bytes[0];
}

// Changes the language used by subsequent lookups in the loaded locale.
extern "C" void LOCALE_setstate(void* locale, LOCALESTATE state, unsigned short value) {
    if (state == LOCALE_LANGUAGEID) {
        LocaleHeader* header = (LocaleHeader*)locale;
        unsigned char* bytes = (unsigned char*)&header->language;
        bytes[0] = value;
        bytes[1] = value >> 8;
    }
}

// Orders a native string ID against an encoded locale index record.
static int comparesid(const void* id, const void* element) {
    return *(const unsigned short*)id - ReadLocale16(((const LOCALE_INDEX_ENTRY*)element)->id);
}

// Resolves a stable string ID through the optional index. A missing ID returns -1.
static int getstringidbyindex(unsigned short id, const LOCALE_INDEX* index) {
    const LOCALE_INDEX_ENTRY* entry = (const LOCALE_INDEX_ENTRY*)bsearch(
        &id, index->entries, ReadLocale32(index->entryCount), sizeof(LOCALE_INDEX_ENTRY), comparesid);
    if (entry) {
        return ReadLocale16(entry->stringIndex);
    }
    return -1;
}

// Returns the requested string in the active language, or null when the ID is absent.
extern "C" const unsigned short* LOCALE_getstr(const void* locale, int stringId) {
    const unsigned char* bytes = (const unsigned char*)locale;
    const LocaleHeader* header = (const LocaleHeader*)locale;
    if (header->flags & 1) {
        stringId = getstringidbyindex(stringId, (const LOCALE_INDEX*)(bytes + ReadLocale32(header->indexOffset)));
    }
    int languageId = ReadLocale16((const unsigned char*)&header->language);
    const unsigned char* languageBytes = bytes + ReadLocale32(header->languageOffsets[languageId]);
    const LocaleLanguage* language = (const LocaleLanguage*)languageBytes;
    if (stringId >= 0 && (unsigned int)stringId < ReadLocale32(language->stringCount)) {
        return (const unsigned short*)(languageBytes + ReadLocale32(language->stringOffsets[stringId]));
    }
    return 0;
}

// Converts the code units of every string to native byte order when the loader requests it.
extern "C" void LOCALE_create(void* locale, int swapStrings) {
    if (swapStrings) {
        unsigned char* bytes = (unsigned char*)locale;
        LocaleHeader* header = (LocaleHeader*)locale;
        int languageCount = ReadLocale16(header->languageCount);
        for (int i = 0; i < languageCount; ++i) {
            unsigned char* languageBytes = bytes + ReadLocale32(header->languageOffsets[i]);
            LocaleLanguage* language = (LocaleLanguage*)languageBytes;
            int stringCount = ReadLocale32(language->stringCount);
            for (int j = 0; j < stringCount; ++j) {
                unsigned short* text = (unsigned short*)(languageBytes + ReadLocale32(language->stringOffsets[j]));
                while (*text) {
                    *text = ReadLocale16((unsigned char*)text);
                    ++text;
                }
            }
        }
    }
}
