// geomlib_all.cpp: the geometry library as EA built it, one translation unit that includes each
// of the library's source files in turn. The name is ours: EA's name for it is not in the binary.
// EA's files are known from their asserts' __FILE__ paths; they follow here in the map's order,
// which is alphabetical (docs/filemap.md). Files not yet written in C are left out, so the unit
// stays unlinked until every file is here.
// Extent: .text from 0x802DE370, after the static initializer that ends the file before
// (0x802DE344), to 0x802F3ABC, the end of geomlib's own static initializer (0x802F3A90, its only
// .ctors entry). .rodata from 0x805E51C8, the "X" every allocation passes, to 0x805E5940, where
// the next file's strings start.
#include "common/geomlib/conetocone.cpp"
#include "common/geomlib/constraintgroup.cpp"
#include "common/geomlib/findintersection.cpp"

// Gives a clone the source shape's user information and material. This body follows
// findintersection.cpp's table setter at 0x802E21E0. Its original source file is unknown.
void Geom::CopyProperties(const Geom* src) {
    mUserValue = src->mUserValue;
    mMaterial = src->mMaterial;
    mUserTag = src->mUserTag;
}

#include "common/geomlib/geomcone.cpp"
#include "common/geomlib/geomgroup.cpp"
#include "common/geomlib/geomlib.cpp"
#include "common/geomlib/geommesh.cpp"
#include "common/geomlib/geomobb.cpp"
#include "common/geomlib/geomray.cpp"
#include "common/geomlib/geomskeleton.cpp"
#include "common/geomlib/geomsphere.cpp"
#include "common/geomlib/geomspheregroup.cpp"
#include "common/geomlib/geomspheremesh.cpp"
#include "common/geomlib/raytocone.cpp"
#include "common/geomlib/raytomesh.cpp"
#include "common/geomlib/raytoobb.cpp"
#include "common/geomlib/spheretocone.cpp"

// Copies a material name with a limit of 16 characters and a trailing zero. Its original
// source file is unknown. It follows SphereToCone and is called by the material setup.
void GeomCopyMaterialName(char* dest, const char* name) {
    int i;
    for (i = 0; i < 16 && i < name[i]; ++i)
        dest[i] = name[i];
    dest[i] = 0;
}
