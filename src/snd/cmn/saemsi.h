/* Imported from dbalatoni13/nfsmw @ 9ca26bc1 (src/Speed/Indep/Libs/snd/9/source/library/cmn/saemsi.h). EA SND audio library (rwaudiocore), matched against NFS Most Wanted GC; CC0. */
#ifndef SND_CMN_AEMS_H
#define SND_CMN_AEMS_H

#include "slinklist.h"
#include "snd/extern/aemsdef.h"
#include "sndcmn.h"

namespace AemsDef {

// total size: 0x60
struct SNDAEMSSTREAMCHANNEL {
    // Members
    struct CListDNode ln; // offset 0x0, size 0x8
    int handle; // offset 0x8, size 0x4
    int priority; // offset 0xC, size 0x4
    unsigned int timestamp; // offset 0x10, size 0x4
    unsigned char state; // offset 0x14, size 0x1
    char pad[3]; // offset 0x15, size 0x3
    int sndstrmhandle; // offset 0x18, size 0x4
    int leadinrequesthandle; // offset 0x1C, size 0x4
    int leadinsamples; // offset 0x20, size 0x4
    SAMPLEENTRY * psampleentry; // offset 0x24, size 0x4
    char * filename; // offset 0x28, size 0x4
    int fileoffset; // offset 0x2C, size 0x4
    int input[12]; // offset 0x30, size 0x30
};

struct SNDAEMS {
    CListDStack timerclient; // offset 0x0, size 0x4, Decl: C:/packages/rwaudiocore/2.09.00/source/9/cmn/saemsi.h:14
    CListDStack modulebank; // offset 0x4, size 0x4, Decl: C:/packages/rwaudiocore/2.09.00/source/9/cmn/saemsi.h:17
    unsigned char streamchannels; // offset 0x8, size 0x1
    volatile signed char timerUpdatesSkipped; // offset 0x9, size 0x1
    volatile bool instreamsynctask; // offset 0xC, size 0x1
    bool asyncloading; // offset 0x10, size 0x1
    Snd::VariableTimerClient variabletimerclient; // offset 0x14, size 0x10, Decl: C:/packages/rwaudiocore/2.09.00/source/9/cmn/saemsi.h:20
    SNDAEMSSTREAMCHANNEL *pstreamchannel; // offset 0x24, size 0x4
    CListDStack allocatedstreams; // offset 0x28, size 0x4
    CListDStack freestreams; // offset 0x2C, size 0x4
    void (* logaddmodulebank)(); // offset 0x30, size 0x4
    void (* logremovemodulebank)(); // offset 0x34, size 0x4

    SNDAEMS() {}
};
typedef struct SNDAEMS SNDAEMS;

typedef void PLAYERINTERFACEFN(int, int);
typedef PLAYERHANDLE PLAYERPLAYFN(PLAYERSTATE *, SAMPLEENTRY *);
typedef void PLAYERSTOPFN(PLAYERSTATE *);
typedef void PLAYERPAUSEFN(PLAYERHANDLE);
typedef PLAYERSTOPFN PLAYERUNPAUSEFN;
typedef int PLAYERUPDATEFN(PLAYERSTATE *);
typedef void PLAYERSETOPTSFN(SNDPLAYOPTS *, int);

} // namespace AemsDef

void SNDAEMSI_bankpitchmult(int handle, int value);
void SNDAEMSI_banktimemult(int handle, int value);
void SNDAEMSI_bankvol(int handle, int value);
void SNDAEMSI_bankazimuth(int handle, int value);
void SNDAEMSI_bankinputstub(int handle, int value);
void SNDAEMSI_bankfxwet0(int handle, int value);
void SNDAEMSI_banklowpass(int handle, int value);
void SNDAEMSI_bankhighpass(int handle, int value);
void SNDAEMSI_bankdrylevel(int handle, int value);

void SNDAEMSI_optpitchmult(SNDPLAYOPTS *psndplayopts, int value);
void SNDAEMSI_opttimemult(SNDPLAYOPTS *psndplayopts, int value);
void SNDAEMSI_optvol(SNDPLAYOPTS *psndplayopts, int value);
void SNDAEMSI_optazimuth(SNDPLAYOPTS *psndplayopts, int value);
void SNDAEMSI_optstub(SNDPLAYOPTS *psndplayopts, int value);
void SNDAEMSI_optfxwet0(SNDPLAYOPTS *psndplayopts, int value);
void SNDAEMSI_optlowpass(SNDPLAYOPTS *psndplayopts, int value);
void SNDAEMSI_opthighpass(SNDPLAYOPTS *psndplayopts, int value);
void SNDAEMSI_optdrylevel(SNDPLAYOPTS *psndplayopts, int value);

AemsDef::PLAYERHANDLE SNDAEMSI_playerplaybank(AemsDef::PLAYERSTATE *pplayerstate, AemsDef::SAMPLEENTRY *psampleentry);

void SNDAEMSI_playerstopbank(AemsDef::PLAYERSTATE *pplayerstate);

void SNDAEMSI_playerpausebank(AemsDef::PLAYERHANDLE pplayerstate);

void SNDAEMSI_playerunpausebank(AemsDef::PLAYERSTATE *pplayerstate);

int SNDAEMSI_playerupdatebank(AemsDef::PLAYERSTATE *pplayerstate);

int SNDAEMSI_createmodulebankhandle();

void SNDAEMSI_resolvemodulebank(
    AemsDef::ModuleBank *pModuleBank,
    AemsDef::FUNCFIXUPHEADER *pfuncfixupheader,
    char *streamfilename,
    int streamfileoffset
);

// The kinds of sample a player can play.
enum {
    SAMPLETYPE_PATCH = 0,
    SAMPLETYPE_STREAM = 1,
    SAMPLETYPE_LOOPEDSTREAM = 2 // A lead-in, then a second file over and over.
};

int SNDAEMSI_playerresetoutputs(AemsDef::PLAYERSTATE *pplayerstate);

void SNDAEMSI_playerunpausestream(AemsDef::PLAYERSTATE *pplayerstate);

int SNDAEMSI_streamrestore();

extern AemsDef::SNDAEMS sndaems;
extern AemsDef::PLAYERPLAYFN *SNDAEMSplayerplayfn[4];
extern AemsDef::PLAYERSTOPFN *SNDAEMSplayerstopfn[4];
extern AemsDef::PLAYERPAUSEFN *SNDAEMSplayerpausefn[4];
extern AemsDef::PLAYERUNPAUSEFN *SNDAEMSplayerunpausefn[4];
extern AemsDef::PLAYERUPDATEFN *SNDAEMSplayerupdatefn[4];
extern AemsDef::PLAYERINTERFACEFN *SNDAEMSstreaminputfn[12]; // Sets each kind of input on a stream.
extern AemsDef::PLAYERSETOPTSFN *SNDAEMSoptfn[12];

#endif
