// ai_all.cpp: the game's AI, physics, umpire and team code as EA built it, one translation unit
// that includes each of its source files in turn. The name is ours: EA's name for it is not in the
// binary. EA's files are known from their __FILE__ paths and follow here in .rodata order: bullpenai,
// benchai, aimanager, stadium, ball, bat, scene, defsubstitutionmgr, offstrategymgr,
// substitutionmgr, umpireai (docs/filemap.md "The gameplay objects"). The names of the other files are
// ours. The unit stays unlinked until every function is exact.
// Extent: .text from 0x80176620 to 0x801C19B4, between two static-initializer ends.
#include "common/ai/bullpen/bullpenai.cpp"
#include "common/ai/bench/benchai.cpp"
#include "common/ai/general/aimanager.cpp"
#include "common/ai/general/skilltunables.cpp"
#include "common/ai/general/stadium.cpp"
#include "common/ai/physics/ball.cpp"
#include "common/ai/physics/bat.cpp"
#include "common/ai/physics/collider.cpp"
#include "common/ai/physics/throwsolver.cpp"
#include "common/ai/scenes/practicestates.cpp"
#include "common/ai/scenes/scenepair.cpp"
#include "common/ai/scenes/gamestates.cpp"
#include "common/ai/scenes/scenebase.cpp"
#include "common/ai/scenes/scene.cpp"
#include "common/ai/team/defstrategymgr.cpp"
#include "common/ai/team/defsubstitutionmgr.cpp"
#include "common/ai/team/offstrategymgr.cpp"
#include "common/ai/team/offsubstitutionmgr.cpp"
#include "common/ai/team/substitutionmgr.cpp"
#include "common/ai/team/teamai.cpp"
#include "common/ai/umpire/umpireactor.cpp"
#include "common/ai/umpire/umpireai.cpp"
