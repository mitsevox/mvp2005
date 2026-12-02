#include "shape.h"

// Copies a directory entry's four-character name, or clears it past the last entry.
// port: The supplied name buffer must be aligned for the word store.
extern "C" char* SHAPE_name(const SHAPEFILE* directory, int index, char* name) {
    int value = 0;
    if (index < directory->num) {
        value = *(const int*)directory->tbl[index].id;
    }
    *(int*)name = value;
    return name;
}
