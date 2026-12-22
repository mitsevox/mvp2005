// deleteandclear.h: DELETE_AND_CLEAR and DELETE_ARRAY_AND_CLEAR. The path and the names are ours.
#ifndef COMMON_DELETEANDCLEAR_H
#define COMMON_DELETEANDCLEAR_H

// Deletes an object that may not have been made, and forgets it.
#define DELETE_AND_CLEAR(object) \
    if (object) { \
        delete object; \
        object = 0; \
    }

// The same for an array.
#define DELETE_ARRAY_AND_CLEAR(array) \
    if (array) { \
        delete[] array; \
        array = 0; \
    }

#endif
