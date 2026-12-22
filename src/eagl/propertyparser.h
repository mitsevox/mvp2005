// propertyparser.h: the text a loaded object describes its draw states and textures with. The file
// name is ours. The text is a list of "name=argument,argument;" entries.
#ifndef EAGL_PROPERTYPARSER_H
#define EAGL_PROPERTYPARSER_H

#include "eagl/base.h"
#include "libc/string.h"

namespace EAGLInternal {

// One argument of a property.
struct PropertyArgument {
    const char* mText;

    PropertyArgument() : mText(0) {}

    // EAGL's allocator macro.
    static void* operator new[](unsigned int size) { return EAGLMalloc(size, 0); }
    static void operator delete[](void* ptr, unsigned int size) { EAGLFree(ptr, size); }
};

// One named property and its text arguments.
struct Property {
    const char* mName;
    int mNumArguments;
    PropertyArgument* mArguments;

    Property() : mName(0), mNumArguments(0), mArguments(0) {}
    ~Property() { delete[] mArguments; }

    // EAGL's allocator macro.
    static void* operator new[](unsigned int size) { return EAGLMalloc(size, 0); }
    static void operator delete[](void* ptr, unsigned int size) { EAGLFree(ptr, size); }

    // Property names can be reused with different argument counts.
    bool Matches(const char* name, int numArguments) const {
        if (numArguments == mNumArguments) {
            return strcmp(name, mName) == 0;
        }
        return false;
    }

    bool Is(const char* name) const { return strcmp(name, mName) == 0; }

    // Whether the name starts with the prefix of a group of properties.
    bool HasPrefix(const char* prefix) const {
        return strncmp(prefix, mName, strlen(prefix)) == 0;
    }
};

// Splits a list of properties into names and arguments, in a copy of the text it owns.
class PropertyParser {
public:
    int mNumProperties;
    Property* mProperties;
    int mLength;
    char* mText;

    PropertyParser(const char* text) : mNumProperties(0), mProperties(0) {
        mLength = strlen(text);
        mText = (char*)EAGLMalloc(mLength + 1, 0);
        strcpy(mText, text);

        // Make room for every property, each with as many arguments as the longest one has.
        int numProperties = 0;
        int maxArguments = 0;
        int numArguments = 0;
        const char* source = mText;
        int i;
        for (i = 0; i < mLength; i++) {
            if (source[i] == ',')
                numArguments++;
            maxArguments = Max(numArguments, maxArguments);
            if (source[i] == ';') {
                numProperties++;
                numArguments = 0;
            }
        }
        numProperties++;
        maxArguments++;
        mProperties = new Property[numProperties];
        for (i = 0; i < numProperties; i++)
            mProperties[i].mArguments = new PropertyArgument[maxArguments];

        // Cut the text into names and arguments; the properties point into it.
        int property = 0;
        int argument = 0;
        bool haveName = false;
        char* token = SkipDelims(mText);
        char* end;
        char delimiter;
        do {
            delimiter = FindTokenEnd(token, end);
            switch (delimiter) {
            case '=':
                if (!haveName) {
                    mProperties[property].mName = token;
                    argument = 0;
                    haveName = true;
                }
                break;
            case ',':
                if (haveName)
                    mProperties[property].mArguments[argument++].mText = token;
                break;
            case ';':
                if (haveName) {
                    mProperties[property].mArguments[argument++].mText = token;
                    mProperties[property].mNumArguments = argument;
                    property++;
                }
                haveName = false;
                break;
            case '\0':
                if (haveName) {
                    mProperties[property].mArguments[argument++].mText = token;
                    mProperties[property].mNumArguments = argument;
                    property++;
                }
                break;
            }
            token = end + 1;
        } while (delimiter != '\0');
        mNumProperties = property;
    }

    ~PropertyParser() {
        delete[] mProperties;
        EAGLFree(mText, mLength + 1);
    }

    const Property& GetProperty(int index) const { return mProperties[index]; }

    int Max(int a, int b) { return a < b ? b : a; }

    // The first character of the next token.
    char* SkipDelims(char* text) {
        while (text && *text != '\0' && (*text == ';' || *text == ',' || *text == '='))
            text++;
        return text;
    }

    // Ends the token at its delimiter and returns the delimiter.
    char FindTokenEnd(char* text, char*& end) {
        while (text && *text != '\0' && *text != ';' && *text != ',' && *text != '=')
            text++;
        end = text;
        if (text) {
            char delimiter = *text;
            *text = '\0';
            return delimiter;
        }
        return '\0';
    }
};

} // namespace EAGLInternal

#endif
