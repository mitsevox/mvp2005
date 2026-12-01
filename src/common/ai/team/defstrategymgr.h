// defstrategymgr.h: the defense's strategy choices as the fielders read them. The file and class
// names are ours, by analogy with EA's offstrategymgr.cpp; no defstrategymgr path is in the binary.
// Owner: the ai_all object (the functions are in it); other objects add only what they call.
#ifndef DEFSTRATEGYMGR_H
#define DEFSTRATEGYMGR_H

// In progress: only the functions the fielder calls are declared; the layout is unknown.
class cDefStrategyMgr {
public:
    // The chosen infield alignment, an index into gInfieldAlignmentNames.
    int GetInfieldAlignment();
    // The chosen infield override, an index into gInfieldOverrideNames.
    int GetInfieldOverride();
    // The chosen outfield alignment, an index into gOutfieldAlignmentNames.
    int GetOutfieldAlignment();
    // The outfield depth setting cOutfieldStrategyCoords::GetCoords takes.
    int GetOutfieldDepth();
    // What the infielder at position (2 to 5) is doing on this pitch; 1 for anyone else.
    int GetFielderJob(int position);
};

// Whether a GetFielderJob result is anything other than 1, the alignment's ordinary spot.
inline bool IsSpecialJob(int job) { return job != 1; }

#endif
