// findintersection.cpp: the table of intersection tests, and the tests for groups, skeletons and
// a ray against a sphere.
// Name: EA's path string "/mvp2004/source/common/geomlib/findintersection.cpp" (the asserts'
// __FILE__). Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges
// are open): from the first function that asserts with this path (0x802E0658), after
// constraintgroup.cpp, to the table setter's end (0x802E21FC), before Geom::CopyProperties.
// In progress: only the table, its defaults and SphereToRay are written; the
// group, skeleton and ray-sphere tests (0x802E0658..0x802E212C) are not.
#include "common/geomlib/geomlib.h"

// A sphere against a ray is the ray against the sphere.
GeomIntersection* SphereToRay(Geom* a, Geom* b, GeomIntersectionList* results) {
    return RayToSphere(b, a, results);
}

// The default test: the pair is never tested, so there is no result.
GeomIntersection* NoTest(Geom* a, Geom* b, GeomIntersectionList* results) {
    return 0;
}

// gUnusedTests' default, the same as NoTest.
GeomIntersection* UnusedTest(Geom* a, Geom* b, GeomIntersectionList* results) {
    return 0;
}

// Fills both tables with their defaults, then reports that the library is up.
void InitIntersectionTests() {
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 12; j++) {
            gIntersectionTests[i][j] = NoTest;
            gUnusedTests[i][j] = UnusedTest;
        }
    }
    gIntersectionTestsReady = 1;
    gGeomLibHost->Print("GeomLib Initialised\n");
}

// Makes test the test for a shape of typeA against a shape of typeB.
void RegisterTest(int typeA, int typeB, GeomTest test) {
    gIntersectionTests[typeA][typeB] = test;
}
