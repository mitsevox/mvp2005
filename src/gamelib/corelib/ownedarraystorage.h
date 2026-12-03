#ifndef CORELIB_OWNEDARRAYSTORAGE_H
#define CORELIB_OWNEDARRAYSTORAGE_H

// In progress. The teardown loads the array pointer from the first word. The element
// type and remaining owner layout are unresolved.
class cOwnedArrayStorage {
public:
    ~cOwnedArrayStorage();

private:
    char* mArray;
};

#endif
