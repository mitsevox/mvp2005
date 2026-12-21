// Provisional directory-lookup unit. Both entries search the same directory and
// sit between the mapped creation routine and the independent clone sequence.
#include "shape.h"

#include "libc/string.h"

// The full record name takes precedence over its four-character directory name.
SHAPE* SHAPE_find(SHAPEFILE* directory, const char* name) {
    int count = directory->num;
    for (int index = 0; index < count; ++index) {
        const SHAPETABLEENTRY* entry = &directory->tbl[index];
        char shortName[8];
        const char* entryName = SHAPE_longname((SHAPE*)((char*)directory + entry->offset));
        if (!entryName) {
            shortName[4] = 0;
            SHAPE_name(directory, index, shortName);
            entryName = shortName;
        }
        if (strcmp(entryName, name) == 0) {
            return INLINESHAPE_pointer(directory, index);
        }
    }
    return 0;
}

// Look up a shape in a loaded file image.
SHAPE* SHAPE_find(void* file, const char* name) {
    return SHAPE_find((SHAPEFILE*)file, name);
}
