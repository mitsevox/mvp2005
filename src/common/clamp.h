// clamp.h: limits a value to a range. EA has both forms, one that copies its value and one that
// repeats it. MIN and MAX repeat theirs too. The path and names are ours.
#ifndef COMMON_CLAMP_H
#define COMMON_CLAMP_H

#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef MIN
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#endif

#define CLAMP(value, low, high) \
    ((value) > (high) ? (high) : (value) < (low) ? (low) : (value))

// The smaller and the larger of two numbers.
inline int Min(int a, int b) { return a > b ? b : a; }
inline int Max(int a, int b) { return a < b ? b : a; }
inline unsigned int Min(unsigned int a, unsigned int b) { return a > b ? b : a; }
inline unsigned int Max(unsigned int a, unsigned int b) { return a >= b ? a : b; }

template <class T>
inline T Clamp(T value, T low, T high)
{
    return CLAMP(value, low, high);
}

// The same with the value between its limits.
inline float ClampBetween(float low, float value, float high)
{
    return CLAMP(value, low, high);
}

#endif
