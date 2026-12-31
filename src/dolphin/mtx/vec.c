/* PSVECNormalize is from PrimeDecomp/prime @ ca286f45 (vec.c, the Dolphin SDK of 2002). The other two are written here. The game uses none of the file's functions: only constants are left, and these three functions are the ones that they show. 1.0 is C_VECNormalize's, 0.5 and 3.0 are PSVECNormalize's, 2.0 is C_VECReflect's. */
#include <dolphin.h>
#include <dolphin/mtx.h>
#include "fake_tgmath.h"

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
