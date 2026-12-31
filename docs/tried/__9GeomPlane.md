# GeomPlane::GeomPlane and GeomMatrix::GeomMatrix

GV4E69-rev0, 0x8035F4E4 and 0x8035F4E8, one `blr` each, pooled functions of geomlib's object. GeomLib makes a plane
or a matrix with them and sets it afterwards. GCC 2.95 takes an empty function of a class in line, but the target
calls both, 7 functions of geomlib in all. The two are exact with a static constant that nothing reads, which is a
fake match: a function with a static of its own is never taken in line, and a constant leaves no variable.

"In line" means that the function is not there and its callers have no call.

| Form of the empty constructor | Finding |
| --- | --- |
| `{}` | In line. 7 of the unit's 122 functions no longer match (GeomObb::Transform 660 instructions for 672, 73.7%). |
| No constructor, or one the compiler writes | None is made: the class has nothing to construct. |
| Declared without a body | Called, and all 122 match, but the two functions are in no object. |
| `: GeomCoord4()` where GeomCoord4 has no constructor | The compiler's own `__10GeomCoord4` is pooled before the plane's, and the plane's calls it. |
| `{ ; }`, `{ {} }`, `{ return; }`, `{ (void)0; }`, `{ (this); }`, `{ *this; }`, `throw() {}` | In line. |
| Empty loops: `do {} while (0)`, `while (0)`, `for` with no turn or an empty body | In line. |
| `if (0)`, `if (!this) return;`, an empty `switch`, a label, a `goto` to the end | In line. |
| Locals that nothing reads: a float, an array, a GeomCoord4, a copy of `*this` | In line. |
| A string, `__FUNCTION__`, an `extern` declaration, a `typedef`, an `enum`, a class inside | In line. |
| `static const float` that nothing reads | A call, as with the constant used now. |
| `inline GeomPlane::GeomPlane() {}` and `inline GeomMatrix::GeomMatrix() {}` at the end of geomlib_all.cpp, behind all callers | Both functions and all 122 are identical, but the two stand behind the pooled functions of every header. In the original they stand between GeomPlane's `Set` and GeomBox's `operator=`, and the pool has an object's functions in the order of their definitions. |
| The same two right behind their classes in geom.h | In line. |
| **`static const int` that nothing reads** | A call; both functions and all 122 are identical. |

What EA had there is not known. A debug check that the game's build leaves empty is a guess, but none of the empty
forms above keeps the call.
