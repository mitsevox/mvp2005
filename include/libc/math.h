/* Imported from emoose/re4 @ feb6805b (include/libc/math.h), based on doldecomp/dolsdk2004. Dolphin SDK header. */
#ifndef _MATH_H_
#define _MATH_H_

#define M_PI 3.14159265358979323846f

#define NAN       (0.0f / 0.0f)
#define HUGE_VALF (1.0f / 0.0f)
#define INFINITY  (1.0f / 0.0f)

/* ProDG (GCC) C++ code (EA's game) links these against SN's newlib libm, whose symbols are C. */
#if defined(__cplusplus) && !defined(__MWERKS__)
extern "C" {
#endif

double fabs(double x);
double sin(double x);
double cos(double x);
double exp(double x);
double log(double x);

float sinf(float x);
float cosf(float x);
float tanf(float x);
float atanf(float x);
float atan2f(float y, float x);
float acosf(float x);
float asinf(float x);
float atan2f(float y, float x);
float powf(float base, float exponent);
float logf(float x);

double ldexp(double x, int exp);

double scalbn(double x, int n);

double copysign(double x, double y);

#ifdef __MWERKS__
#pragma cplusplus on
#endif

double floor(double x);

#ifndef __MWERKS__
double ceil(double x);
float ceilf(float x);
/* SN's newlib 1.8.2 libm: real calls (src/libm/ef_sqrt.c, e_sqrt.c). */
float sqrtf(float x);
double sqrt(double x);
#else
/* The SDK's CodeWarrior inlines. */
extern inline float sqrtf(float x)
{
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f)
    {
#ifdef __MWERKS__
        double guess = __frsqrte((double)x);   // returns an approximation to
#else
        double guess;
        asm("frsqrte %0, %1" : "=f"(guess) : "f"(x));
#endif
        guess = _half*guess*(_three - guess*guess*x);  // now have 12 sig bits
        guess = _half*guess*(_three - guess*guess*x);  // now have 24 sig bits
        guess = _half*guess*(_three - guess*guess*x);  // now have 32 sig bits
        y = (float)(x*guess);
        return y ;
    }
    return x;
}

// TODO: this isn't correct! It's just to generate sdata2 in GXDraw.o
extern inline float sqrt(float x)
{
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f)
    {
#ifdef __MWERKS__
        double guess = __frsqrte((double)x);   // returns an approximation to
#else
        double guess;
        asm("frsqrte %0, %1" : "=f"(guess) : "f"(x));
#endif
        guess = _half*guess*(_three - guess*guess*x);  // now have 12 sig bits
        guess = _half*guess*(_three - guess*guess*x);  // now have 24 sig bits
        guess = _half*guess*(_three - guess*guess*x);  // now have 32 sig bits
        y = (float)(x*guess);
        return y ;
    }
    return x;
}
#endif

#ifdef __MWERKS__
#define fabs(x) __fabs(x)
#define fabsf(x) __fabsf(x)
#else
double fabs(double x);
float fabsf(float x);
#endif

long __fpclassifyf(float x);
long __fpclassifyd(double x);

#define FP_NAN       1
#define FP_INFINITE  2
#define FP_ZERO      3
#define FP_NORMAL    4
#define FP_SUBNORMAL 5

#define fpclassify(x) (sizeof(x) == sizeof(float) ? __fpclassifyf((float)(x)) : __fpclassifyd((double)(x)))
#define isfinite(x) ((fpclassify(x) > FP_INFINITE))

#if defined(__cplusplus) || defined(__MWERKS__)
inline float fmodf(float x, float m)
{
    float a = fabsf(m);
    float b = fabsf(x);
    if (a > b)
        return x;
    else
    {
        long long c = (long long)(x / m);
        return x - m * c;
    }
}
#endif

#if defined(__cplusplus) && !defined(__MWERKS__)
}
#endif

#ifdef __MWERKS__
#pragma cplusplus reset
#endif

#endif
