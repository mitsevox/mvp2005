// batteraicpu.h: cBatterAICPU, the computer-controlled half of the batter AI. The class name is
// ours, read from EA's file name batteraicpu.cpp (its asserts' __FILE__); this header's own path
// is not in the binary.
// In progress: the layout is unknown; only the calls matched code makes are declared.
#ifndef BATTERAICPU_H
#define BATTERAICPU_H

// The CPU batter's decisions for one cBatterAI, which holds it at 0x20C (0x80 bytes, up to the
// next member at 0x28C). Its functions are the ones that follow batterai.cpp in the object.
class cBatterAICPU {
public:
    char mPad0[0x80];   // 0x00 layout unknown

    void Update();
};

#endif
