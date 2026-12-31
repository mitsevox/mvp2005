/* PSVECNormalize is from PrimeDecomp/prime @ ca286f45 (vec.c, the Dolphin SDK of 2002). The C versions are written here. The game uses none of these functions: only their constants are left. */
#include <dolphin.h>
#include <dolphin/mtx.h>
#include "fake_tgmath.h"

void C_VECAdd(const Vec* a, const Vec* b, Vec* ab) {
    ab->x = a->x + b->x;
    ab->y = a->y + b->y;
    ab->z = a->z + b->z;
}

void C_VECSubtract(const Vec* a, const Vec* b, Vec* a_b) {
    a_b->x = a->x - b->x;
    a_b->y = a->y - b->y;
    a_b->z = a->z - b->z;
}

void C_VECScale(const Vec* src, Vec* dst, f32 scale) {
    dst->x = src->x * scale;
    dst->y = src->y * scale;
    dst->z = src->z * scale;
}

void C_VECNormalize(const Vec* src, Vec* unit) {
    f32 mag;

    mag = (src->x * src->x) + (src->y * src->y) + (src->z * src->z);
    mag = 1.0f / sqrtf(mag);
    unit->x = src->x * mag;
    unit->y = src->y * mag;
    unit->z = src->z * mag;
}

void PSVECNormalize(const register Vec *vec1, register Vec *ret) {
  register f32 half = 0.5f;
  register f32 three = 3.0f;
  register f32 xx_zz, xx_yy;
  register f32 square_sum;
  register f32 ret_sqrt;
  register f32 n_0, n_1;

  // clang-format off
  asm {
    psq_l       f2, 0(vec1), 0, 0;
    ps_mul      xx_yy, f2, f2;
    psq_l       f3, 8(vec1), 1, 0;
    ps_madd     xx_zz, f3, f3, xx_yy;
    ps_sum0     square_sum, xx_zz, f3, xx_yy;
    frsqrte     ret_sqrt, square_sum;
    fmuls       n_0, ret_sqrt, ret_sqrt;
    fmuls       n_1, ret_sqrt, half;
    fnmsubs     n_0, n_0, square_sum, three;
    fmuls       ret_sqrt, n_0, n_1;
    ps_muls0    f2, f2, ret_sqrt;
    psq_st      f2, 0(ret), 0, 0;
    ps_muls0    f3, f3, ret_sqrt;
    psq_st      f3, 8(ret), 1, 0;
  }
  // clang-format on
}

f32 C_VECSquareMag(const Vec* v) {
    return v->x * v->x + v->y * v->y + v->z * v->z;
}

f32 C_VECMag(const Vec* v) {
    return sqrtf(C_VECSquareMag(v));
}

f32 C_VECDotProduct(const Vec* a, const Vec* b) {
    return (a->x * b->x) + (a->y * b->y) + (a->z * b->z);
}

void C_VECCrossProduct(const Vec* a, const Vec* b, Vec* axb) {
    Vec vTmp;

    vTmp.x = (a->y * b->z) - (a->z * b->y);
    vTmp.y = (a->z * b->x) - (a->x * b->z);
    vTmp.z = (a->x * b->y) - (a->y * b->x);
    axb->x = vTmp.x;
    axb->y = vTmp.y;
    axb->z = vTmp.z;
}

void C_VECHalfAngle(const Vec* a, const Vec* b, Vec* half) {
    Vec aTmp;
    Vec bTmp;
    Vec hTmp;

    aTmp.x = -a->x;
    aTmp.y = -a->y;
    aTmp.z = -a->z;
    bTmp.x = -b->x;
    bTmp.y = -b->y;
    bTmp.z = -b->z;
    VECNormalize(&aTmp, &aTmp);
    VECNormalize(&bTmp, &bTmp);
    VECAdd(&aTmp, &bTmp, &hTmp);
    if (VECDotProduct(&hTmp, &hTmp) > 0.0f) {
        VECNormalize(&hTmp, half);
    } else {
        *half = hTmp;
    }
}

void C_VECReflect(const Vec* src, const Vec* normal, Vec* dst) {
    f32 cosA;
    Vec uI;
    Vec uN;

    uI.x = -src->x;
    uI.y = -src->y;
    uI.z = -src->z;
    VECNormalize(&uI, &uI);
    VECNormalize(normal, &uN);
    cosA = VECDotProduct(&uI, &uN);
    dst->x = 2.0f * uN.x * cosA - uI.x;
    dst->y = 2.0f * uN.y * cosA - uI.y;
    dst->z = 2.0f * uN.z * cosA - uI.z;
    VECNormalize(dst, dst);
}
