// animation_all.cpp: the animation code as EA built it, one translation unit that includes each of
// its source files in turn. The name is ours: EA's name for it is not in the binary. EA's files
// with __FILE__ paths are choosers/randomchooser, choosers/playeridchooser,
// choosers/randomloadedchooser, goals/catchgoal, goals/reachgoal and goals/userpickupballgoal
// (docs/filemap.md "The gameplay objects"); files without one are placed by their code. Files
// follow here in the order of their code. Files not yet written in C are left out, so the unit
// stays unlinked until every file is here.
// Extent: .text from 0x8026C65C, after runner's static initializer (0x8026C630), to 0x802ACDB4, the
// end of this object's own static initializer.
#include "common/animation/animactor.cpp"
#include "common/animation/choicehelpers.cpp"
#include "common/animation/choicevalues.cpp"
#include "common/animation/matrixchooser.cpp"
#include "common/animation/randomchooser.cpp"
#include "common/animation/playeridchooser.cpp"
#include "common/animation/eventchooser.cpp"
#include "common/animation/handchooser.cpp"
#include "common/animation/pitchchooser.cpp"
#include "common/animation/circlechooser.cpp"
#include "common/animation/linearchooser.cpp"
#include "common/animation/fitnesschooser.cpp"
#include "common/animation/randomloadedchooser.cpp"
#include "common/animation/shortestpathchooser.cpp"
#include "common/animation/choosetarget.cpp"
#include "common/animation/animtimecache.cpp"
#include "common/animation/movementrequest.cpp"
#include "common/animation/catchgoal.cpp"
#include "common/animation/actiongoal2.cpp"
#include "common/animation/leadoffgoal.cpp"
#include "common/animation/actiongoal1.cpp"
#include "common/animation/movegoal.cpp"
#include "common/animation/reachgoal.cpp"
#include "common/animation/movementgoal.cpp"
#include "common/animation/actiongoal5.cpp"
#include "common/animation/userpickupballgoal.cpp"
#include "common/animation/actiongoal15.cpp"
#include "common/animation/cyclewarp.cpp"
#include "common/animation/rotationwarp.cpp"
#include "common/animation/timewarp.cpp"
#include "common/animation/posewarp.cpp"
#include "common/animation/nodelist.cpp"
#include "common/animation/registerevents.cpp"
#include "common/animation/swingevents.cpp"
#include "common/animation/blendevents.cpp"
#include "common/animation/exitevents.cpp"
#include "common/animation/gameevents.cpp"
#include "common/animation/registerrecords.cpp"
