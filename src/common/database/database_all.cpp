// database_all.cpp: the game's database and what is built on it: the state of a game in progress, the rows
// and columns of the tables, leagues, staff, seasons and high scores. EA built these files into one object.
// The names of the files and where one ends and the next starts are ours.
#include "common/main/tp.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/render/stadiumrender.h"
#include "common/animation/animationmarkers.h"
#include "common/database/ingamedata/ingameteam.h"
#include "gamelib/animlib/animgraph.h"
#include "common/debug/debughitpage.h"
#include "common/script/scriptrequest.h"
#include "common/script/scriptrecord.h"
#include "common/debug/debugpages.h"
#include "common/frontend/febeastmomentumlogic.h"
#include "common/ai/general/fieldpoints.h"
#include "common/ai/general/zeropoints.h"
#include "common/assetmanager/assetmanager.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasedescriptorops.h"
#include "common/database/databaseindex.h"
#include "common/database/databaselocale.h"
#include "common/database/databasepacking.h"
#include "common/database/databasepairedrows.h"
#include "common/database/databaserows.h"
#include "common/database/databasetablemanager.h"
#include "common/database/namelist.h"
#include "common/deleteandclear.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "realcore/realstd/locale.h"
#include "realcore/realstd/ustr.h"
#include "realcore/realsystem/synctask.h"
#include "common/calendar.h"
#include "unk/platformruntime.h"
#include "common/database/playertiredness.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The object starts with the scorekeeper.
#include "common/database/ingamedata/backend.cpp"
#include "common/database/databaseextendedrows.cpp"
#include "common/database/databaseindex.cpp"
#include "common/database/databaseload.cpp"
#include "common/database/databasequeries.cpp"
#include "common/database/databasepackedrows.cpp"
#include "common/database/ingamedata/ingamestate.cpp"
#include "common/database/databasetree.cpp"
#include "common/testhash.h"
#include "common/database/leagues.cpp"
#include "common/database/databasemanagers.cpp"
#include "common/database/gamesettings.cpp"
#include "common/database/ingamedata/pitchlog.cpp"
#include "common/database/databasestatrows.cpp"
#include "common/database/staff.cpp"
#include "common/database/tablemanager.cpp"
#include "common/database/ingamedata/ingameteam.cpp"
#include "common/database/databaselookuprows.cpp"
#include "common/database/season.cpp"
#include "common/database/highscores.cpp"

// The rows of the table by their keys.
inline cHashTable* DatabaseTableDescriptor::GetLookup() const
{
    return mState;
}

// A random number below range, from the numbers of this game.
inline int cBackend::GetRandomNumber(int range, const char* file, int line)
{
    return mRandom.Random(range, file, line);
}

// The team at bat: the home team, 0, or the visitors, 1.
inline int cBackend::GetTeamAtBat() const
{
    return GetBattingSide();
}
