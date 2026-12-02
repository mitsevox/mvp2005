// Allocation, string and quaternion helpers from the core library text span.
#include "common/animation/sceneobject.h"
#include "gamelib/gamelib.h"
#include "stdio.h"
#include "string.h"

void* MemoryXAlloc(void* context, const char* name, unsigned int size, cMemHeap* heap);
void FreeHeapBlock(void* block);

// New objects without an explicit heap use the library's default heap.
void* operator new(unsigned int size)
{
    return MemoryXAlloc(0, 0, size, 0);
}

// Object storage can return either to a heap pool or to the backing allocator.
void operator delete(void* block)
{
    FreeHeapBlock(block);
}

// Allocates an object using the caller's heap selection.
void* operator new(unsigned int size, cMemHeap* heap)
{
    return MemoryXAlloc(0, 0, size, heap);
}

// Arrays without an explicit heap also use the library's default heap.
void* operator new[](unsigned int size)
{
    return MemoryXAlloc(0, 0, size, 0);
}

// Returns array storage to the heap allocator after its elements are destroyed.
void operator delete[](void* block)
{
    FreeHeapBlock(block);
}

// Allocates contiguous array storage using the caller's heap selection.
void* operator new[](unsigned int size, cMemHeap* heap)
{
    return MemoryXAlloc(0, 0, size, heap);
}

// Names with an explicit length also stop at a NUL. With no length, an empty name has ID 0.
unsigned int HashString(const char* str, int len)
{
    unsigned int hash = 5381;
    int ch = *str;
    if (len) {
        while (ch != 0 && len != 0) {
            hash = hash * 33 + ch;
            --len;
            ch = *++str;
        }
        return hash;
    }
    if (ch) {
        do {
            hash = hash * 33 + ch;
            ch = *++str;
        } while (ch);
        return hash;
    }
    return 0;
}

// Measures a token up to the requested separator or the string terminator.
void MeasureToken(const char* str, char sep, int* len)
{
    const char* end = str;
    while (*end != sep && *end) {
        ++end;
    }
    *len = end - str;
}

// Returns a view into the next token. A skipped separator does not count against the token budget.
void SplitToken(const char** str, int* len, char sep, const char** token, int* tokenLen)
{
    *tokenLen = 0;
    *token = *str;
    if (*len) {
        while (*len && **str && **str != sep) {
            ++*str;
            ++*tokenLen;
            --*len;
        }
    } else {
        *token = 0;
    }
    if (**str == sep && sep != '\0') {
        ++*str;
    }
}

// Copies the leading graphic ASCII bytes, leaving room for the output's terminator.
void CopyGraphicToken(const char* str, int len, char* token, int capacity, int* tokenLen)
{
    if (len && capacity) {
        int full = 0;
        *tokenLen = 0;
        while (!full && (unsigned int)((unsigned char)str[*tokenLen] - '!') <= '}' - '!') {
            if (++*tokenLen == capacity) {
                full = 1;
            }
        }
        if (full) {
            --*tokenLen;
        }
        if (*tokenLen) {
            memcpy(token, str, *tokenLen);
        }
        token[*tokenLen] = '\0';
    }
}

// Moves the input cursor to a separator only when it appears within the supplied span.
void FindTokenSeparator(const char** str, unsigned int len, char sep)
{
    unsigned int i = 0;
    int found = 0;
    for (; i < len; ++i) {
        if ((*str)[i] == sep) {
            found = 1;
            break;
        }
    }
    if (found) {
        *str += i;
    }
}

// Advances the cursor past the first occurrence of a delimiter string within the scan limit.
void SkipPastToken(const char** str, unsigned int len, const char* token, unsigned int tokenLen)
{
    int found = 0;
    unsigned int i = 0;
    while (!found && i + tokenLen < len) {
        if (strncmp(*str + i, token, tokenLen) == 0) {
            found = 1;
            break;
        }
        ++i;
    }
    if (found) {
        *str += i + tokenLen;
    }
}

// Drops the non-graphic prefix at the requested offset and returns the bytes skipped.
unsigned int ShiftToGraphicText(char* str, unsigned int len, unsigned int start)
{
    while (start < len && ((unsigned char)str[start] < '!' || (unsigned char)str[start] > '~')) {
        ++start;
    }
    if (start == 0) {
        return 0;
    }

    unsigned int dst = 0;
    for (unsigned int src = start; src < len; ++src, ++dst) {
        if ((str[dst] = str[src]) == '\0') {
            break;
        }
    }
    str[dst] = '\0';
    return start;
}

// Counts the characters before either the separator or the end of the string.
int GetTokenLength(const char* str, char sep)
{
    int len = 0;
    while (*str != sep && *str != '\0') {
        ++str;
        ++len;
    }
    return len;
}

// Counts the leading ASCII letters, digits and underscores in an identifier.
int GetIdentifierLength(const char* str)
{
    const char* end = str;
    for (int ch = *end; (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                         (ch >= '0' && ch <= '9') || ch == '_'; ch = *++end) {
    }
    return end - str;
}

// Skips leading non-hex bytes and accumulates hexadecimal digits up to the supplied limit.
unsigned int ReadHexNumber(const char* str, int len)
{
    int ch = *str;
    unsigned int value = 0;
    const char* end = str + 30;
    if (len) {
        end = str + len;
    }
    while (!(ch >= '0' && ch <= '9') && !(ch >= 'A' && ch <= 'F') &&
           !(ch >= 'a' && ch <= 'f') && ch && str < end) {
        ch = *++str;
    }

    int hasPrefix = 0;
    for (; str < end; ch = *++str) {
        if (ch >= '0' && ch <= '9') {
            value = value * 16 + (ch - '0');
        } else if (ch >= 'a' && ch <= 'f') {
            value = value * 16 + (ch - 'a' + 10);
        } else if (ch >= 'A' && ch <= 'F') {
            value = value * 16 + (ch - 'A' + 10);
        } else if (ch == 'x' && value == 0 && !hasPrefix) {
            hasPrefix = 1;
        } else {
            break;
        }
    }
    return value;
}

// Consumes a carriage-return line and clamps the remaining byte count at zero.
void SkipTextLine(const char** str, unsigned int* len)
{
    const char* start = *str;
    const char* end = start;
    unsigned int count = 0;
    while (*end != '\r' && end < start + *len) {
        ++end;
        ++count;
    }
    *str = ++end;
    if (*len >= count + 1) {
        *len -= count + 1;
    } else {
        *len = 0;
    }
}

// The default quaternion is the all-zero value used for an unset rotation.
cQuat::cQuat()
{
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    w = 0.0f;
}

// Copies the full stored rotation.
cQuat::cQuat(const cQuat& q)
{
    *this = q;
}

// Supplies a rotation directly as its vector and scalar components.
cQuat::cQuat(float xValue, float yValue, float zValue, float wValue)
{
    x = xValue;
    y = yValue;
    z = zValue;
    w = wValue;
}

// Computes a factorial and prints the base factor to standard output.
int Factorial(int n)
{
    int result;
    if (n <= 1) {
        printf("1");
        result = 1;
    } else {
        result = n * Factorial(n - 1);
    }
    return result;
}
