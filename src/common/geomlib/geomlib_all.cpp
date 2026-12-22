// geomlib_all.cpp: the geometry library as EA built it, one translation unit that includes each
// of the library's source files in turn. The name is ours: EA's name for it is not in the binary.
// EA's files are known from their asserts' __FILE__ paths; they follow here in the map's order,
// which is alphabetical (docs/filemap.md). collisionmesh.cpp, collisionspheregroup.cpp and
// constraint.cpp are known only by their paths: the game uses none of their code, so none of it is
// in the binary. Their strings and constants still are, and the build copies those from the original
// (leftover_data.tsv).
// Extent: .text from 0x802DE370, after the static initializer that ends the file before
// (0x802DE344), to 0x802F3ABC, the end of geomlib's own static initializer (0x802F3A90, its only
// .ctors entry). .rodata from 0x805E51C8, the "X" every allocation passes, to 0x805E5940, where
// the next file's strings start. .data from 0x8061F680 to 0x8061F694, the library's five globals.
#define GEOMRAY_PATH "/mvp2004/source/common/geomlib/geomray.h"
#define CONSTRAINTGROUP_PATH "/mvp2004/source/common/geomlib/constraintgroup.h"
#define GEOMLIB_PATH "/mvp2004/source/common/geomlib/geomlib.h"

#include "common/geomlib/conetocone.cpp"
#include "common/geomlib/constraintgroup.cpp"
#include "common/geomlib/findintersection.cpp"

// Gives a clone the source shape's name, tag and material. This body follows
// findintersection.cpp's table setter at 0x802E21E0. Its original source file is unknown.
void Geom::CopyProperties(const Geom* src) {
    mName = src->mName;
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
#include "common/geomlib/obbtoobb.cpp"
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

// Copies material index into *material, setting up the materials the first time.
void GeomGetMaterial(GeomMaterial* material, int index) {
    if (!gMaterialsReady) {
        gMaterialsReady = 1;
        gMaterials[0] = GeomMaterial("Default", 0.5f, 0.5f, 0.001f, 0.5f, 0.0f);
        gMaterials[1] = GeomMaterial("Glass", 0.1f, 0.1f, 0.001f, 0.9f, 0.0f);
        gMaterials[2] = GeomMaterial("Rubber", 1.8f, 0.5f, 0.016f, 0.25f, 0.0f);
    }
    *material = gMaterials[index];
}

int gMaterialsReady = 0;
GeomVec4 gUnitScale(1.0f, 1.0f, 1.0f, 0.0f);
GeomMaterial gMaterials[3];
