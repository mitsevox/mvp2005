// conetocone.cpp: the tests between cones, boxes and spheres.
// Name: EA's path string "/mvp2004/source/common/geomlib/conetocone.cpp" (the asserts' __FILE__).
// Built inside geomlib_all.cpp (geomlib is one unit). Its place there (the map's edges are open):
// from the first function at 0x802DE370, after the static initializer that ends the file before
// (0x802DE344), to SphereToObb's end (0x802E0400), before constraintgroup.cpp.
// The asserts' __LINE__ values are EA's, set with #line.
#include "common/geomlib/geomcone.h"
#include "common/geomlib/geomobb.h"
#include "common/geomlib/geomspheremesh.h"
#include "common/geomlib/geomskeleton.h"
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomlib.h"
#include <cmath>

// Finds where two lines, each through a point along a unit direction, come closest to each other:
// *out0 is the point on the first and *out1 the point on the second. Parallel lines give false and
// the two points the lines were given by.
bool ClosestPointsOnLines(const COORD4* point0, const COORD4* dir0, const COORD4* point1,
                          const COORD4* dir1, COORD4* out0, COORD4* out1) {
    GeomVec4 between = v4sub(*point1, *point0);
    float cosAngle = v4dot(*dir0, *dir1);
    float along0 = v4dot(*dir0, between);
    float along1 = -v4dot(*dir1, between);
    float det = 1.0f - cosAngle * cosAngle;
    if (det <= 0.00001f) {
        v4copy(out0, *point0);
        v4copy(out1, *point1);
        return false;
    }
    det = 1.0f / det;
    float s = (cosAngle * along1 + along0) * det;
    float t = (cosAngle * along0 + along1) * det;
    v4copy(out0, v4add(*point0, v4scale(*dir0, s)));
    v4copy(out1, v4add(*point1, v4scale(*dir1, t)));
    return true;
}

// The squared distance between two segments. out0 and out1 get the closest points, s and t how
// far along each segment they are (0 at the start, 1 at the end). The directions are not used.
// The squared distance is a quadratic in s and t; its lowest point is found on the whole plane
// first, and when that is outside the unit square the nearest edge or corner is taken instead.
float SegmentDistanceSq(const COORD4* start0, const COORD4* end0, const COORD4* dir0, float length0,
                        const COORD4* start1, const COORD4* end1, const COORD4* dir1, float length1,
                        COORD4* out0, COORD4* out1, float* s, float* t) {
    GeomVec4 along0 = v4sub(*end0, *start0);
    GeomVec4 along1 = v4sub(*end1, *start1);
    GeomVec4 diff = v4sub(*start0, *start1);
    float a00 = length0 * length0;
    float a01 = -v4dot(along0, along1);
    float a11 = length1 * length1;
    float b0 = v4dot(diff, along0);
    float c = v4dot(diff, diff);
    float det = abs(a00 * a11 - a01 * a01);
    float b1, sqrDist, tmp;

    if (det >= 0.00001f) {
        b1 = -v4dot(diff, along1);
        *s = a01 * b1 - a11 * b0;
        *t = a01 * b0 - a00 * b1;
        if (*s >= 0.0f) {
            if (*s <= det) {
                if (*t >= 0.0f) {
                    if (*t <= det) {
                        float invDet = 1.0f / det;
                        *s *= invDet;
                        *t *= invDet;
                        sqrDist = *s * (a00 * *s + a01 * *t + 2.0f * b0) +
                                  *t * (a01 * *s + a11 * *t + 2.0f * b1) + c;
                    } else {
                        *t = 1.0f;
                        tmp = a01 + b0;
                        if (tmp >= 0.0f) {
                            *s = 0.0f;
                            sqrDist = a11 + 2.0f * b1 + c;
                        } else if (-tmp >= a00) {
                            *s = 1.0f;
                            sqrDist = a00 + a11 + c + 2.0f * (b1 + tmp);
                        } else {
                            *s = -tmp / a00;
                            sqrDist = tmp * *s + a11 + 2.0f * b1 + c;
                        }
                    }
                } else {
                    *t = 0.0f;
                    if (b0 >= 0.0f) {
                        *s = 0.0f;
                        sqrDist = c;
                    } else if (-b0 >= a00) {
                        *s = 1.0f;
                        sqrDist = a00 + 2.0f * b0 + c;
                    } else {
                        *s = -b0 / a00;
                        sqrDist = b0 * *s + c;
                    }
                }
            } else {
                if (*t >= 0.0f) {
                    if (*t <= det) {
                        *s = 1.0f;
                        tmp = a01 + b1;
                        if (tmp >= 0.0f) {
                            *t = 0.0f;
                            sqrDist = a00 + 2.0f * b0 + c;
                        } else if (-tmp >= a11) {
                            *t = 1.0f;
                            sqrDist = a00 + a11 + c + 2.0f * (b0 + tmp);
                        } else {
                            *t = -tmp / a11;
                            sqrDist = tmp * *t + a00 + 2.0f * b0 + c;
                        }
                    } else {
                        tmp = a01 + b0;
                        if (-tmp <= a00) {
                            *t = 1.0f;
                            if (tmp >= 0.0f) {
                                *s = 0.0f;
                                sqrDist = a11 + 2.0f * b1 + c;
                            } else {
                                *s = -tmp / a00;
                                sqrDist = tmp * *s + a11 + 2.0f * b1 + c;
                            }
                        } else {
                            *s = 1.0f;
                            tmp = a01 + b1;
                            if (tmp >= 0.0f) {
                                *t = 0.0f;
                                sqrDist = a00 + 2.0f * b0 + c;
                            } else if (-tmp >= a11) {
                                *t = 1.0f;
                                sqrDist = a00 + a11 + c + 2.0f * (b0 + tmp);
                            } else {
                                *t = -tmp / a11;
                                sqrDist = tmp * *t + a00 + 2.0f * b0 + c;
                            }
                        }
                    }
                } else {
                    if (-b0 < a00) {
                        *t = 0.0f;
                        if (b0 >= 0.0f) {
                            *s = 0.0f;
                            sqrDist = c;
                        } else {
                            *s = -b0 / a00;
                            sqrDist = b0 * *s + c;
                        }
                    } else {
                        *s = 1.0f;
                        tmp = a01 + b1;
                        if (tmp >= 0.0f) {
                            *t = 0.0f;
                            sqrDist = a00 + 2.0f * b0 + c;
                        } else if (-tmp >= a11) {
                            *t = 1.0f;
                            sqrDist = a00 + a11 + c + 2.0f * (b0 + tmp);
                        } else {
                            *t = -tmp / a11;
                            sqrDist = tmp * *t + a00 + 2.0f * b0 + c;
                        }
                    }
                }
            }
        } else {
            if (*t >= 0.0f) {
                if (*t <= det) {
                    *s = 0.0f;
                    if (b1 >= 0.0f) {
                        *t = 0.0f;
                        sqrDist = c;
                    } else if (-b1 >= a11) {
                        *t = 1.0f;
                        sqrDist = a11 + 2.0f * b1 + c;
                    } else {
                        *t = -b1 / a11;
                        sqrDist = b1 * *t + c;
                    }
                } else {
                    tmp = a01 + b0;
                    if (tmp < 0.0f) {
                        *t = 1.0f;
                        if (-tmp >= a00) {
                            *s = 1.0f;
                            sqrDist = a00 + a11 + c + 2.0f * (b1 + tmp);
                        } else {
                            *s = -tmp / a00;
                            sqrDist = tmp * *s + a11 + 2.0f * b1 + c;
                        }
                    } else {
                        *s = 0.0f;
                        if (b1 >= 0.0f) {
                            *t = 0.0f;
                            sqrDist = c;
                        } else if (-b1 >= a11) {
                            *t = 1.0f;
                            sqrDist = a11 + 2.0f * b1 + c;
                        } else {
                            *t = -b1 / a11;
                            sqrDist = b1 * *t + c;
                        }
                    }
                }
            } else {
                if (b0 < 0.0f) {
                    *t = 0.0f;
                    if (-b0 >= a00) {
                        *s = 1.0f;
                        sqrDist = a00 + 2.0f * b0 + c;
                    } else {
                        *s = -b0 / a00;
                        sqrDist = b0 * *s + c;
                    }
                } else {
                    *s = 0.0f;
                    if (b1 >= 0.0f) {
                        *t = 0.0f;
                        sqrDist = c;
                    } else if (-b1 >= a11) {
                        *t = 1.0f;
                        sqrDist = a11 + 2.0f * b1 + c;
                    } else {
                        *t = -b1 / a11;
                        sqrDist = b1 * *t + c;
                    }
                }
            }
        }
    } else {
        if (a01 > 0.0f) {
            if (b0 >= 0.0f) {
                *s = 0.0f;
                *t = 0.0f;
                sqrDist = c;
            } else if (-b0 <= a00) {
                *s = -b0 / a00;
                *t = 0.0f;
                sqrDist = b0 * *s + c;
            } else {
                b1 = -v4dot(diff, along1);
                *s = 1.0f;
                tmp = a00 + b0;
                if (-tmp >= a01) {
                    *t = 1.0f;
                    sqrDist = a00 + a11 + c + 2.0f * (a01 + b0 + b1);
                } else {
                    *t = -tmp / a01;
                    sqrDist = a00 + 2.0f * b0 + c + *t * (a11 * *t + 2.0f * (a01 + b1));
                }
            }
        } else {
            if (-b0 >= a00) {
                *s = 1.0f;
                *t = 0.0f;
                sqrDist = a00 + 2.0f * b0 + c;
            } else if (b0 <= 0.0f) {
                *s = -b0 / a00;
                *t = 0.0f;
                sqrDist = b0 * *s + c;
            } else {
                b1 = -v4dot(diff, along1);
                *s = 0.0f;
                if (b0 >= -a01) {
                    *t = 1.0f;
                    sqrDist = a11 + 2.0f * b1 + c;
                } else {
                    *t = -b0 / a01;
                    sqrDist = c + *t * (2.0f * b1 + a11 * *t);
                }
            }
        }
    }
    v4copy(out0, v4add(*start0, v4scale(along0, *s)));
    v4copy(out1, v4add(*start1, v4scale(along1, *t)));
    return abs(sqrDist);
}

// Two cones touch when their axes come closer than the two radii there. The result's points are
// the closest points of the axes, and its distance is minus how deep the cones overlap.
GeomIntersection* ConeToCone(Geom* a, Geom* b, GeomIntersectionList* results) {
    GeomRay ray;
#line 262 "/mvp2004/source/common/geomlib/conetocone.cpp"
    GEOM_ASSERT(a->mType == GEOM_CONE);
    GEOM_ASSERT(b->mType == GEOM_CONE);
    GeomCone* coneA = (GeomCone*)a;
    GeomCone* coneB = (GeomCone*)b;
    COORD4 between;
    COORD4 pointA, pointB;
    float s, t, distance, distSq, radiusA, radiusB, radius;
    distSq = SegmentDistanceSq(&coneA->mBase, &coneA->mTop, &coneA->mAxis, coneA->mLength,
                               &coneB->mBase, &coneB->mTop, &coneB->mAxis, coneB->mLength,
                               &pointA, &pointB, &s, &t);
    radiusA = coneA->mRadius[0] + (coneA->mRadius[1] - coneA->mRadius[0]) * s;
    radiusB = coneB->mRadius[0] + (coneB->mRadius[1] - coneB->mRadius[0]) * t;
    radius = radiusA + radiusB;
    radius *= radius;
    if (distSq > radius)
        return 0;
    v4copy(&between, v4sub(pointA, pointB));
    s = v4length(between);
    distance = distSq - radius;
    GeomIntersectionRecord* result = gGeomLib->AllocResult();
    v4copy(&result->mPoints[0], pointA);
    v4copy(&result->mPoints[1], pointB);
    v4copy(&result->mPoint, v4scale(v4add(pointA, pointB), 0.5f));
    result->ShapeA() = a;
    result->ShapeB() = b;
    result->MaterialA() = a->Material();
    result->MaterialB() = b->Material();
    result->Distance() = -distance;
    results->Add(result);
    return result;
}

// Tests a box against a cone as a thick ray down the middle of the box's x axis, as thick as the
// average of its other two half sizes.
GeomIntersection* ObbToCone(Geom* a, Geom* b, GeomIntersectionList* results) {
    GeomRay ray;
#line 490
    GEOM_ASSERT(a->mType == GEOM_OBB);
    GEOM_ASSERT(b->mType == GEOM_CONE);
    GeomObb* obb = (GeomObb*)a;
    GeomCone* cone = (GeomCone*)b;
    COORD4 start;
    v4copy(&start,
           v4sub(obb->Row(3), v4scale(obb->Row(0), obb->HalfSize().x)));
    ray.Set(start, obb->Row(0), (obb->HalfSize().y + obb->HalfSize().z) * 0.5f,
            obb->HalfSize().x * 2.0f);
    ray.Transform(&gIdentityMatrix.matrix, true);
    ray.Material() = obb->Material();
    GeomIntersection* result = TestIntersection(&ray, cone, results);
    if (result != 0)
        result->ShapeA() = a;
    return result;
}

// A box touches a sphere when the point of the box nearest to the sphere's center is within its
// radius. The result's points are all the sphere's center.
GeomIntersection* ObbToSphere(Geom* a, Geom* b, GeomIntersectionList* results) {
#line 530
    GEOM_ASSERT(a->mType == GEOM_OBB);
    GEOM_ASSERT(b->mType == GEOM_SPHERE);
    GeomObb* obb = (GeomObb*)a;
    GeomSphere* sphere = (GeomSphere*)b;
    const MATRIX4& matrix = obb->mMatrix;
    COORD4 local;
    float distSq = 0.0f, d;
    v4copy(&local, v4sub(sphere->Center(), m4row(matrix, 3)));
    v4copy(&local, v4mult(local, matrix));
    if (local.x > obb->HalfSize().x) {
        d = local.x - obb->HalfSize().x;
        distSq += d * d;
    } else if (local.x < -obb->HalfSize().x) {
        d = local.x + obb->HalfSize().x;
        distSq += d * d;
    }
    if (local.y > obb->HalfSize().y) {
        d = local.y - obb->HalfSize().y;
        distSq += d * d;
    } else if (local.y < -obb->HalfSize().y) {
        d = local.y + obb->HalfSize().y;
        distSq += d * d;
    }
    if (local.z > obb->HalfSize().z) {
        d = local.z - obb->HalfSize().z;
        distSq += d * d;
    } else if (local.z < -obb->HalfSize().z) {
        d = local.z + obb->HalfSize().z;
        distSq += d * d;
    }
    if (distSq < sphere->RadiusSq()) {
        GeomIntersectionRecord* result = gGeomLib->AllocResult();
        v4copy(&result->mPoints[0], sphere->Center());
        v4copy(&result->mPoints[1], sphere->Center());
        v4copy(&result->mPoint, v4scale(v4add(result->mPoints[0], result->mPoints[1]), 0.5f));
        result->ShapeA() = a;
        result->ShapeB() = b;
        result->MaterialA() = a->Material();
        result->MaterialB() = b->Material();
        result->Distance() = 0.0f;
        results->Add(result);
        return result;
    }
    return 0;
}

// A cone against a box is the box against the cone.
GeomIntersection* ConeToObb(Geom* a, Geom* b, GeomIntersectionList* results) {
    return ObbToCone(b, a, results);
}

// A sphere against a box is the box against the sphere.
GeomIntersection* SphereToObb(Geom* a, Geom* b, GeomIntersectionList* results) {
    return ObbToSphere(b, a, results);
}
