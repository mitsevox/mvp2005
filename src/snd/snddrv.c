// Both SN maps place the GameCube sound driver in snddrv.o.
// Its retail edges remain provisional beside 0x803AE124 and 0x803B1320.
#include "realcore/realsystem/osmutex.h"
#include "snd/cmn/sndarammem.h"
#include "snd/cmn/sndcmn.h"
#include "snd/cmn/snddrv.h"

#include <string.h>

struct MIXCREATEOPTS {
    int rate;
    void (*freeVoice)(int);
    unsigned char voices;
    unsigned char channels;
    unsigned char reservedA;
};

extern "C" {
void DCFlushRange(void *address, unsigned long size);
unsigned long ARGetBaseAddress(void);
void ARQPostRequest(ARQRequest *request, unsigned long owner, unsigned long type,
                    unsigned long priority, unsigned long source, unsigned long destination,
                    unsigned long size, void (*callback)(unsigned long));
void ARQRemoveRequest(ARQRequest *request);
void AXFreeVoice(_AXVPB *voice);
void AXSetVoiceState(_AXVPB *voice, unsigned short state);
int OSDisableInterrupts(void);
int OSRestoreInterrupts(int enabled);
int MIX_getframe(int voice);
void SNDSYS_linkmaincpumixer();
}

extern OSMutex lbl_806AA030;
extern SNDDRVSTATE lbl_8069E200;
extern void (*lbl_806AA4C8)(MIXCREATEOPTS *);
extern void (*lbl_806AA4CC)();
extern void (*lbl_806AA4DC)(int);

// How loud a sound is in the four speakers (front left, front right, back left, back right), by its
// angle in 256 steps.
unsigned short gPanVolumes[256][4] = {
    {23170, 23170, 0, 0}, {22719, 23612, 0, 0}, {22259, 24047, 0, 0}, {21789, 24473, 0, 0},
    {21310, 24891, 0, 0}, {20820, 25302, 0, 0}, {20320, 25706, 0, 0}, {19807, 26103, 0, 0},
    {19283, 26493, 0, 0}, {18745, 26876, 0, 0}, {18194, 27252, 0, 0}, {17628, 27621, 0, 0},
    {17047, 27984, 0, 0}, {16450, 28339, 0, 0}, {15835, 28687, 0, 0}, {15202, 29028, 0, 0},
    {14549, 29360, 0, 0}, {13875, 29685, 0, 0}, {13179, 30000, 0, 0}, {12459, 30306, 0, 0},
    {11714, 30602, 0, 0}, {10942, 30886, 0, 0}, {10141, 31159, 0, 0}, {9308, 31417, 0, 0},
    {8443, 31661, 0, 0}, {7542, 31888, 0, 0}, {6603, 32095, 0, 0}, {5623, 32281, 0, 0},
    {4599, 32443, 0, 0}, {3529, 32577, 0, 0}, {2408, 32679, 0, 0}, {1232, 32744, 0, 0},
    {0, 32767, 0, 0}, {0, 32744, 604, 1074}, {0, 32679, 1180, 2098}, {0, 32577, 1729, 3076},
    {0, 32443, 2254, 4009}, {0, 32281, 2756, 4901}, {0, 32095, 3236, 5755}, {0, 31888, 3696, 6574},
    {0, 31661, 4138, 7359}, {0, 31417, 4562, 8113}, {0, 31159, 4970, 8839}, {0, 30886, 5363, 9537},
    {0, 30602, 5742, 10210}, {0, 30306, 6107, 10860}, {0, 30000, 6460, 11487}, {0, 29685, 6801, 12094},
    {0, 29360, 7131, 12681}, {0, 29028, 7451, 13250}, {0, 28687, 7761, 13802}, {0, 28339, 8063, 14338},
    {0, 27984, 8356, 14859}, {0, 27621, 8640, 15365}, {0, 27252, 8918, 15858}, {0, 26876, 9188, 16339},
    {0, 26493, 9451, 16807}, {0, 26103, 9708, 17265}, {0, 25706, 9960, 17711}, {0, 25302, 10205, 18148},
    {0, 24891, 10445, 18575}, {0, 24473, 10680, 18992}, {0, 24047, 10910, 19402}, {0, 23612, 11136, 19803},
    {0, 23170, 11357, 20196}, {0, 22719, 11573, 20581}, {0, 22259, 11786, 20960}, {0, 21789, 11995, 21331},
    {0, 21310, 12200, 21696}, {0, 20820, 12402, 22054}, {0, 20320, 12600, 22406}, {0, 19807, 12794, 22752},
    {0, 19283, 12985, 23092}, {0, 18745, 13173, 23426}, {0, 18194, 13357, 23754}, {0, 17628, 13539, 24076},
    {0, 17047, 13716, 24392}, {0, 16450, 13890, 24701}, {0, 15835, 14061, 25005}, {0, 15202, 14228, 25301},
    {0, 14549, 14391, 25591}, {0, 13875, 14550, 25874}, {0, 13179, 14704, 26149}, {0, 12459, 14854, 26416},
    {0, 11714, 14999, 26674}, {0, 10942, 15139, 26922}, {0, 10141, 15272, 27159}, {0, 9308, 15399, 27384},
    {0, 8443, 15519, 27597}, {0, 7542, 15630, 27794}, {0, 6603, 15731, 27975}, {0, 5623, 15823, 28137},
    {0, 4599, 15902, 28278}, {0, 3529, 15967, 28395}, {0, 2408, 16017, 28484}, {0, 1232, 16050, 28541},
    {0, 0, 16061, 28561}, {0, 0, 16433, 28349}, {0, 0, 16786, 28141}, {0, 0, 17121, 27939},
    {0, 0, 17440, 27741}, {0, 0, 17744, 27547}, {0, 0, 18035, 27358}, {0, 0, 18313, 27172},
    {0, 0, 18580, 26990}, {0, 0, 18837, 26812}, {0, 0, 19084, 26636}, {0, 0, 19322, 26464},
    {0, 0, 19553, 26294}, {0, 0, 19776, 26127}, {0, 0, 19992, 25962}, {0, 0, 20202, 25799},
    {0, 0, 20406, 25638}, {0, 0, 20605, 25478}, {0, 0, 20799, 25320}, {0, 0, 20988, 25164},
    {0, 0, 21173, 25008}, {0, 0, 21354, 24853}, {0, 0, 21532, 24700}, {0, 0, 21706, 24547},
    {0, 0, 21878, 24394}, {0, 0, 22046, 24242}, {0, 0, 22212, 24089}, {0, 0, 22376, 23937},
    {0, 0, 22538, 23785}, {0, 0, 22698, 23632}, {0, 0, 22857, 23479}, {0, 0, 23014, 23325},
    {0, 0, 23170, 23170}, {0, 0, 23325, 23014}, {0, 0, 23479, 22857}, {0, 0, 23632, 22698},
    {0, 0, 23785, 22538}, {0, 0, 23937, 22376}, {0, 0, 24089, 22212}, {0, 0, 24242, 22046},
    {0, 0, 24394, 21878}, {0, 0, 24547, 21706}, {0, 0, 24700, 21532}, {0, 0, 24853, 21354},
    {0, 0, 25008, 21173}, {0, 0, 25164, 20988}, {0, 0, 25320, 20799}, {0, 0, 25478, 20605},
    {0, 0, 25638, 20406}, {0, 0, 25799, 20202}, {0, 0, 25962, 19992}, {0, 0, 26127, 19776},
    {0, 0, 26294, 19553}, {0, 0, 26464, 19322}, {0, 0, 26636, 19084}, {0, 0, 26812, 18837},
    {0, 0, 26990, 18580}, {0, 0, 27172, 18313}, {0, 0, 27358, 18035}, {0, 0, 27547, 17744},
    {0, 0, 27741, 17440}, {0, 0, 27939, 17121}, {0, 0, 28141, 16786}, {0, 0, 28349, 16433},
    {0, 0, 28561, 16061}, {1232, 0, 28541, 16050}, {2408, 0, 28484, 16017}, {3529, 0, 28395, 15967},
    {4599, 0, 28278, 15902}, {5623, 0, 28138, 15823}, {6603, 0, 27975, 15731}, {7542, 0, 27794, 15630},
    {8443, 0, 27597, 15519}, {9308, 0, 27384, 15399}, {10141, 0, 27159, 15272}, {10942, 0, 26922, 15139},
    {11714, 0, 26674, 14999}, {12459, 0, 26416, 14854}, {13179, 0, 26149, 14704}, {13875, 0, 25874, 14550},
    {14549, 0, 25591, 14391}, {15202, 0, 25301, 14228}, {15835, 0, 25005, 14061}, {16450, 0, 24701, 13890},
    {17047, 0, 24392, 13716}, {17628, 0, 24076, 13539}, {18194, 0, 23754, 13357}, {18745, 0, 23426, 13173},
    {19283, 0, 23092, 12985}, {19807, 0, 22752, 12794}, {20320, 0, 22406, 12600}, {20820, 0, 22054, 12402},
    {21310, 0, 21696, 12200}, {21789, 0, 21331, 11995}, {22259, 0, 20960, 11786}, {22719, 0, 20581, 11573},
    {23170, 0, 20196, 11357}, {23612, 0, 19803, 11136}, {24047, 0, 19402, 10910}, {24473, 0, 18992, 10680},
    {24891, 0, 18575, 10445}, {25302, 0, 18148, 10205}, {25706, 0, 17711, 9959}, {26103, 0, 17265, 9708},
    {26493, 0, 16807, 9451}, {26876, 0, 16339, 9188}, {27252, 0, 15858, 8918}, {27621, 0, 15365, 8640},
    {27984, 0, 14859, 8356}, {28339, 0, 14338, 8063}, {28687, 0, 13802, 7761}, {29028, 0, 13250, 7451},
    {29360, 0, 12681, 7131}, {29685, 0, 12094, 6801}, {30000, 0, 11487, 6460}, {30306, 0, 10860, 6107},
    {30602, 0, 10210, 5742}, {30886, 0, 9537, 5363}, {31159, 0, 8839, 4970}, {31417, 0, 8113, 4562},
    {31661, 0, 7359, 4138}, {31888, 0, 6574, 3696}, {32095, 0, 5755, 3236}, {32281, 0, 4901, 2756},
    {32443, 0, 4009, 2254}, {32577, 0, 3076, 1729}, {32679, 0, 2098, 1180}, {32744, 0, 1074, 604},
    {32768, 0, 0, 0}, {32744, 1232, 0, 0}, {32679, 2408, 0, 0}, {32577, 3529, 0, 0},
    {32443, 4599, 0, 0}, {32281, 5623, 0, 0}, {32095, 6603, 0, 0}, {31888, 7542, 0, 0},
    {31661, 8443, 0, 0}, {31417, 9308, 0, 0}, {31159, 10141, 0, 0}, {30886, 10942, 0, 0},
    {30602, 11714, 0, 0}, {30306, 12459, 0, 0}, {30000, 13179, 0, 0}, {29685, 13875, 0, 0},
    {29360, 14549, 0, 0}, {29028, 15202, 0, 0}, {28687, 15835, 0, 0}, {28339, 16450, 0, 0},
    {27984, 17047, 0, 0}, {27621, 17628, 0, 0}, {27252, 18194, 0, 0}, {26876, 18745, 0, 0},
    {26493, 19283, 0, 0}, {26103, 19807, 0, 0}, {25706, 20320, 0, 0}, {25302, 20820, 0, 0},
    {24891, 21310, 0, 0}, {24473, 21789, 0, 0}, {24047, 22259, 0, 0}, {23612, 22719, 0, 0},
};

// Counts the sound frames.
int gSoundFrameCount = 0;
// The clock of the variable timer. It starts over at 30.
float gVariableTimerClock = 0.1f;
// Whether the sound memory is set up.
int gSoundMemoryReady = 0;

// Nothing reads the rest. The two tables of 6 by 6 look like maps from channels to speakers.
int gUnk80625C74 = 0;
signed char gUnk80625C78[6][6][6][6] = {
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, 3, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, 3, 4, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, 3, 4, 5, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {3, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, 2, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {3, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {2, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {2, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {4, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
    {
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
        {{-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1},
         {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}, {-1, -1, -1, -1, -1, -1}},
    },
};
signed char gUnk80626188[6][6][6] = {
    {{1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {1, 2, 0, 0, 0, 0}, {1, 3, 0, 0, 0, 0}, {1, 3, 0, 0, 0, 0}, {1, 4, 0, 0, 0, 0}, {1, 4, 0, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 0, 0, 0}, {1, 0, 3, 0, 0, 0}, {2, 1, 4, 0, 0, 0}, {2, 1, 4, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 0, 0}, {1, 3, 4, 5, 0, 0}, {1, 3, 4, 5, 0, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 5, 0}, {1, 2, 3, 4, 5, 0}},
    {{0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0}, {1, 2, 3, 4, 5, 6}},
};
int gUnk80626260[10] = {32, 40, 88, 88, 88, 64, 32, 52, 36, 40};
int gUnk80626288[10] = {4, 8, 4, 4, 8, 8, 4, 8, 4, 4};

void SNDDRV_freeaxvoice(int voice, int freeMode);

enum {
    SND_PLAYLOC_DSP = 0x200,
    SND_SAMPLEREP_DSP_ADPCM = 0x12
};

// Releases the hardware voices deferred from the prior audio frame.
void SNDDRV_freenextframe() {
    if (lbl_8069E200.pendingVoiceFrees) {
        for (int i = 0; i < 48; ++i) {
            if (lbl_8069E200.voices[i].freeNextFrame) {
                AXFreeVoice(lbl_8069E200.voices[i].axvoice);
                lbl_8069E200.voices[i].freeNextFrame = 0;
                --lbl_8069E200.pendingVoiceFrees;
                lbl_8069E200.voices[i].axvoice = 0;
                if (!lbl_8069E200.pendingVoiceFrees) {
                    break;
                }
            }
        }
    }
}

// Returns a finished mixer voice to its reserved range.
void SNDDRV_mixvoicefree(int voice) {
    SNDVOICEI_free(voice + sndgs.sso.set.voicesdsp);
}

// Detaches all channels of the sample after the DSP takes back one hardware voice.
void SNDDRV_callbackdropvoice(void *voice) {
    const SNDDRVAXCURSOR *ax = (const SNDDRVAXCURSOR *)voice;
    int voiceIndex = ax->userContext;
    CHANPUB *channel = &sndgs.chan[voiceIndex];
    int masterChannel = channel->masterchan;
    unsigned int master = masterChannel != -1 ? masterChannel : voiceIndex;
    channel = &sndgs.chan[master];
    for (int i = 0; i < channel->numchan; ++i) {
        int index = channel->voices[i];
        if (lbl_8069E200.voices[index].axvoice) {
            if (index == (int)ax->userContext) {
                SNDDRV_freeaxvoice(index, 1);
            } else {
                SNDDRV_freeaxvoice(index, 2);
            }
            lbl_8069E200.voices[channel->voices[i]].active = 0;
        }
    }
}

// Releases SND's DSP voice ownership immediately, on reassignment, or on the next frame.
void SNDDRV_freeaxvoice(int voice, int freeMode) {
    SNDDRVAXVOICE *dsp = &lbl_8069E200.voices[voice];
    _AXVPB *ax = dsp->axvoice;
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRV_DSPMixerReleaseChannel(ax);
    dsp->startAddress = ~0U;
    if (channel->status) {
        SNDVOICEI_free(voice);
    }
    if (freeMode == 0) {
        if (ax) {
            AXFreeVoice(ax);
            dsp->axvoice = 0;
        }
    } else if (freeMode == 2) {
        if (!dsp->released && ax) {
            dsp->freeNextFrame = 1;
            ++lbl_8069E200.pendingVoiceFrees;
        }
    } else if (freeMode == 1) {
        if (dsp->freeNextFrame == 1) {
            dsp->freeNextFrame = 0;
            --lbl_8069E200.pendingVoiceFrees;
        }
        dsp->axvoice = 0;
    }
    if (!dsp->released) {
        dsp->released = 1;
    }
}

// Reserves an ARAM transfer slot. The queue must have a free entry before posting.
int SNDDRV_dmaslotenter(int handle) {
    int slot = 0;
    int interrupts = OSDisableInterrupts();
    while (slot < 64 && lbl_8069E200.transfers[slot].handle != -1) {
        ++slot;
    }
    lbl_8069E200.transfers[slot].handle = handle;
    OSRestoreInterrupts(interrupts);
    return slot;
}

// Releases the queue slot whose request finished.
void SNDDRV_dmcallback(unsigned long requestAddress) {
    SNDDRVREQUEST *request = (SNDDRVREQUEST *)requestAddress;
    lbl_8069E200.lastDmaHandle = request->owner;
    for (int slot = 0; slot < 64; ++slot) {
        if (lbl_8069E200.transfers[slot].handle == (int)request->owner) {
            lbl_8069E200.transfers[slot].handle = -1;
            return;
        }
    }
}

// Records a new transfer for retry or submits the request again in its existing slot.
int SNDDRV_dmapost(unsigned long priority, void *source, void *destination, unsigned long size, int slot) {
    int interrupts = OSDisableInterrupts();
    int transfer;
    int handle;
    if (slot == -1) {
        transfer = SNDDRV_dmaslotenter(lbl_8069E200.nextDmaHandle);
        handle = lbl_8069E200.nextDmaHandle;
        lbl_8069E200.transfers[transfer].priority = priority;
        lbl_8069E200.transfers[transfer].source = source;
        lbl_8069E200.transfers[transfer].destination = destination;
        lbl_8069E200.transfers[transfer].size = (size + 31) & ~31UL;
        lbl_8069E200.transfers[transfer].tick = sndgs.audiotick;
    } else {
        transfer = slot;
        handle = lbl_8069E200.transfers[transfer].handle;
    }
    ARQPostRequest((ARQRequest *)&lbl_8069E200.transfers[transfer].request, handle, 0,
                   priority, (unsigned long)source, (unsigned long)destination,
                   (size + 31) & ~31UL, SNDDRV_dmcallback);
    OSRestoreInterrupts(interrupts);
    return lbl_8069E200.nextDmaHandle++;
}

// Reposts stale transfers using their saved parameters and queue slots.
void SNDDRV_restoredma(int handle) {
    int interrupts = OSDisableInterrupts();
    for (int slot = 0; slot < 64; ++slot) {
        if (lbl_8069E200.transfers[slot].handle == handle) {
            ARQRemoveRequest((ARQRequest *)&lbl_8069E200.transfers[slot].request);
            SNDDRV_dmapost(lbl_8069E200.transfers[slot].priority,
                           lbl_8069E200.transfers[slot].source,
                           lbl_8069E200.transfers[slot].destination,
                           lbl_8069E200.transfers[slot].size, slot);
        }
    }
    OSRestoreInterrupts(interrupts);
}

// Starts the software mixer and allocates aligned output buffers for its channels.
void SNDDRV_initmixer() {
    SNDSYS_linkmaincpumixer();
    MIXCREATEOPTS options;
    options.voices = sndgs.sso.set.voicesmaincpu;
    if (sndgs.sso.set.outputchannels != 1) {
        options.channels = sndgs.sso.set.outputchannels;
    } else {
        options.channels = 2;
    }
    options.rate = sndgs.sso.set.outputrate;
    options.freeVoice = SNDDRV_mixvoicefree;
    options.reservedA = 0;
    lbl_806AA4C8(&options);

    SNDSYS_entercritical();
    for (int i = 0; i < options.channels; ++i) {
        lbl_8069E200.outputAllocations[i] = SNDMEMI_allocz(0x2A0);
        lbl_8069E200.alignedOutputs[i] =
            (void *)(((unsigned int)lbl_8069E200.outputAllocations[i] + 31) & ~31U);
    }
    SNDSYS_leavecritical();
    lbl_8069E200.mixerActive = 1;
}

// Releases the output buffers before tearing down the software mixer.
void SNDDRV_restoremixer() {
    lbl_8069E200.mixerActive = 0;
    SNDSYS_entercritical();
    for (int i = 0; i < sndgs.sso.set.outputchannels; ++i) {
        SNDMEMI_free(lbl_8069E200.outputAllocations[i]);
    }
    SNDSYS_leavecritical();
    lbl_806AA4CC();
}

// Publishes the software and DSP playback modes and the GameCube ARAM pool.
int SNDPLATFORM_outputcaps() {
    sndgs.sso.cap.voicesmaincpumax = 32;
    sndgs.sso.cap.outputratemin = 32000;
    sndgs.sso.set.rendermode[0] = 0x220;
    sndgs.sso.cap.outputchannelsmax = 4;
    sndgs.sso.set.rendermode[1] = 0x24;
    sndgs.sso.set.voicesdsp = 48;
    sndgs.sso.set.maxstreams = 8;
    sndgs.sso.set.outputrate = 32000;
    sndgs.sso.set.outputchannels = 2;
    sndgs.sso.set.initaram = 1;
    sndgs.sso.cap.voicesdspmax = 48;
    sndgs.sso.cap.outputratemax = 32000;
    sndgs.sso.cap.outputchannelsmin = 1;
    sndgs.sso.set.outputspdifmode = 1;
    sndgs.sso.cap.numrendermodes = 2;
    sndgs.sso.cap.rendermode[0] = 0x220;
    sndgs.sso.cap.rendermode[1] = 0x24;
    sndgs.sso.set.numrendermodes = 2;
    sndgs.sso.set.voicesmaincpu = 8;
    sndgs.sso.set.arampooladdr = ARGetBaseAddress() + 256;
    sndgs.sso.set.arampoolsize = 0x800000 - sndgs.sso.set.arampooladdr;
    return 0;
}

// Validates the requested GameCube playback settings before installing them.
int SNDPLATFORM_outputset() {
    SNDSYSSET requested = sndgs.sso.set;
    if (sndgs.installed) {
        sndgs.sso.set = sndgs.prevset;
    }
    requested.outputrate = 32000;
    if (requested.outputchannels < sndgs.sso.cap.outputchannelsmin) {
        requested.outputchannels = sndgs.sso.cap.outputchannelsmin;
    }
    if (requested.outputchannels > sndgs.sso.cap.outputchannelsmax) {
        requested.outputchannels = sndgs.sso.cap.outputchannelsmax;
    }
    if (requested.voicesmaincpu > sndgs.sso.cap.voicesmaincpumax) {
        requested.voicesmaincpu = sndgs.sso.cap.voicesmaincpumax;
    }
    if (requested.voicesdsp > sndgs.sso.cap.voicesdspmax) {
        requested.voicesdsp = sndgs.sso.cap.voicesdspmax;
    }
    if (requested.maxstreams > 32) {
        requested.maxstreams = 32;
    }
    if (sndgs.installed) {
        return 0;
    }
    sndgs.voicestotal = requested.voicesmaincpu + requested.voicesdsp;
    sndgs.sso.set = requested;
    return 0;
}

// Supplies the voice range for the playback location requested by the allocator.
void SNDPLATFORM_getvoicerange(int playloc, int *minimum, int *maximum) {
    if (playloc & 0x200) {
        *minimum = 0;
        *maximum = sndgs.sso.set.voicesdsp;
    } else if (playloc & SND_PLAYLOC_MAINCPU) {
        *minimum = sndgs.sso.set.voicesdsp;
        *maximum = sndgs.voicestotal;
    }
}

// Resolves a timbre's sample address relative to the first payload in its bank.
int SNDPLATFORM_asyncresolvetimbre(SNDIPATCHHEADER *header, char *data, int *firstOffset) {
    if (!*firstOffset) {
        *firstOffset = header->sampleoffset[0];
    }
    *header->paudioramaddr = (int)(data + (header->sampleoffset[0] - *firstOffset));
    return 0;
}

// Looks up the controlling voice and uses the voice itself for a standalone sample.
int SNDDRV_getmastervoice(int voice) {
    voice += sndgs.sso.set.voicesdsp;
    CHANPUB *channel = &sndgs.chan[voice];
    short master = channel->masterchan;
    if (master == -1) {
        return voice;
    }
    return master;
}

// Returns the packet channel within a multichannel sample, with channel zero as the default.
int SNDDRV_getsamplechan(int voice) {
    voice += sndgs.sso.set.voicesdsp;
    CHANPUB *entry = &sndgs.chan[voice];
    short master = entry->masterchan;
    if (master == -1) {
        return 0;
    }
    entry = &sndgs.chan[master];
    for (int channel = 1; channel < 6; ++channel) {
        if (entry->voices[channel] == voice) {
            return channel;
        }
    }
    return 0;
}

// Reports how much memory the GameCube packet player needs for its private state.
int SNDPLATFORM_packetoverhead() {
    return 0x25E4;
}

// Gives each DSP sample channel its own aligned staging buffer and ARAM range.
int SNDPLATFORM_packetplaycreate(int slot, void *memory) {
    SNDDRVPKTCHAN *packet = (SNDDRVPKTCHAN *)memory;
    memset(packet, 0, sizeof(*packet));
    packet->aramBuffers[0] = SNDPLATFORM_memalloc(0, 0x4800);
    if (!packet->aramBuffers[0]) {
        return -9;
    }
    for (int i = 0; i < 6; ++i) {
        packet->aramBuffers[i] = packet->aramBuffers[0] + i * 0xC00;
        packet->alignedBuffers[i] = (void *)(((unsigned int)packet->buffers[i] + 31) & ~31U);
    }
    packet->voice = -1;
    lbl_8069E200.packets[slot] = packet;
    return 0;
}

// Releases the packet's shared ARAM allocation and clears its channel addresses.
int SNDPLATFORM_packetplaydestroy(int slot) {
    SNDDRVPKTCHAN *packet = lbl_8069E200.packets[slot];
    SNDPLATFORM_memfree(0, packet->aramBuffers[0]);
    for (int i = 0; i < 6; ++i) {
        packet->aramBuffers[i] = 0;
    }
    lbl_8069E200.packets[slot] = 0;
    return 0;
}

// Returns the platform latency correction consumed by the public SND latency query.
int SNDPLATFORM_outputlatency() {
    return -15;
}

// Refreshes the direct mix when an active voice's dry level changes.
void Snd::Hal::SetDry(int voice) {
    if (sndgs.chan[voice].rendermode & (SND_PLAYLOC_MAINCPU | SND_PLAYLOC_DSP)) {
        SetVol(voice);
    }
}

// Keeps all software-mixed channels of a voice on the same time scale.
int SNDPLATFORM_timemult(int voice, int multiplier) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        for (int i = 0; i < channel->numchan; ++i) {
            MIX_settimemult(channel->voices[i] - sndgs.sso.set.voicesdsp, multiplier);
        }
    }
    return 0;
}

// Scales the low-pass cutoff against the configured output rate.
void SNDPLATFORM_lowpass(int voice, int cutoff) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        float factor = (float)cutoff * (1.0f / ((unsigned int)sndgs.sso.set.outputrate * 0.5f));
        for (int i = 0; i < channel->numchan; ++i) {
            MIX_setlowpass(channel->voices[i] - sndgs.sso.set.voicesdsp, factor);
        }
    }
}

// Applies the high-pass cutoff to each software-mixed sample channel.
void SNDPLATFORM_highpass(int voice, int cutoff) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        for (int i = 0; i < channel->numchan; ++i) {
            MIX_sethighpass(channel->voices[i] - sndgs.sso.set.voicesdsp, cutoff);
        }
    }
}

// Returns the number of frames played by either the DSP or the software mixer.
int SNDPLATFORM_getcurframe(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRVAXVOICE *dsp = &lbl_8069E200.voices[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        const SNDDRVAXCURSOR *cursor = (const SNDDRVAXCURSOR *)dsp->axvoice;
        if (!cursor) {
            return SNDERR_INV_PARAM;
        }
        unsigned int address = ((unsigned int)cursor->currentAddressHi << 16) + cursor->currentAddressLo;
        if (channel->samplerep == SND_SAMPLEREP_DSP_ADPCM) {
            return ((int)(address - dsp->startAddress) * 7) >> 3;
        }
        return address - dsp->startAddress;
    }
    return MIX_getframe(voice - sndgs.sso.set.voicesdsp);
}

// Stops every channel of a voice and clears any associated DSP packet instance.
int SNDPLATFORM_stop(int voice) {
    CHANPUB *channel = &sndgs.chan[voice];
    SNDDRVAXVOICE *dsp = &lbl_8069E200.voices[voice];
    if (channel->rendermode & SND_PLAYLOC_DSP) {
        if (dsp->packetSlot >= 0) {
            lbl_8069E200.packets[dsp->packetSlot]->voice = -1;
            dsp->packetSlot = -1;
        }
        for (int i = 0; i < channel->numchan; ++i) {
            _AXVPB *ax = lbl_8069E200.voices[channel->voices[i]].axvoice;
            if (!ax) {
                return SNDERR_INV_PARAM;
            }
            AXSetVoiceState(ax, 0);
            if (lbl_8069E200.voices[channel->voices[i]].active) {
                SNDDRV_freeaxvoice(channel->voices[i], 0);
                lbl_8069E200.voices[channel->voices[i]].active = 0;
            }
        }
    } else {
        for (int i = 0; i < channel->numchan; ++i) {
            lbl_806AA4DC(channel->voices[i] - sndgs.sso.set.voicesdsp);
            SNDVOICEI_free(channel->voices[i]);
        }
    }
    return 0;
}

// Provides a matching filter chain for each channel when the CPU mixes the sample.
int SNDPLATFORM_filteradd(int voice, SNDFILTERDEF *filter) {
    CHANPUB *channel = &sndgs.chan[voice];
    if (channel->rendermode & SND_PLAYLOC_MAINCPU) {
        for (int i = 0; i < channel->numchan; ++i) {
            MIX_filteradd(channel->voices[i] - sndgs.sso.set.voicesdsp, i, filter);
        }
        return 0;
    }
    return -7;
}

// Delegates ARAM allocation to the installed callback or falls back to the built-in pool.
unsigned int SNDPLATFORM_memalloc(int, int size) {
    size = (size + 31) & ~31;
    if (sndgs.sso.vec.aramalloc) {
        return sndgs.sso.vec.aramalloc(size);
    }
    return SNDARAM_alloc(size);
}

// Returns the sample range to the same allocation service used for downloads.
unsigned int SNDPLATFORM_memfree(int, unsigned int address) {
    if (!sndgs.sso.vec.aramfree) {
        SNDARAM_free(address);
    } else {
        sndgs.sso.vec.aramfree(address);
    }
    return 0;
}

// Flushes CPU writes before handing the sample data to the ARAM transfer queue.
int SNDPLATFORM_download(int, void *source, void *destination, int size) {
    DCFlushRange(source, size);
    return SNDDRV_dmapost(0, source, destination, size, -1);
}

// Polls a queued download and resubmits stale transfers after releasing the interrupt lock.
int SNDPLATFORM_downloadcomplete(int handle) {
    int interrupts = OSDisableInterrupts();
    for (int i = 0; i < 64; ++i) {
        if (lbl_8069E200.transfers[i].handle != -1 && lbl_8069E200.transfers[i].handle == handle) {
            if (sndgs.audiotick - lbl_8069E200.transfers[i].tick > 200) {
                OSRestoreInterrupts(interrupts);
                SNDDRV_restoredma(handle);
            } else {
                OSRestoreInterrupts(interrupts);
            }
            return 0;
        }
    }
    OSRestoreInterrupts(interrupts);
    return 1;
}

// Creates the GameCube mutex that serializes changes to the sound state.
void SNDI_mutexalloc() {
    OSInitMutex(&lbl_806AA030);
}

// Leaves the driver-owned GameCube mutex storage in place during sound shutdown.
void SNDI_mutexfree() {}

// Acquires the shared sound-state lock.
void SNDI_mutexlock() {
    OSLockMutex(&lbl_806AA030);
}

// Releases the shared sound-state lock.
void SNDI_mutexunlock() {
    OSUnlockMutex(&lbl_806AA030);
}
