// The recordings of the names that a game needs: of the players on the two teams, of the teams, and of the
// ballpark. Each name has a bank of its own in an archive. The file's name is ours.
#include "common/audio/audio.h"
#include "common/audio/soundstream.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common/assetmanager/assetmanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/femanager.h"
#include "realcore/realfile/locatbig.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "spch/spch.h"

extern "C" void* LoadResourceFile(const char* path, int* length, int flags);
extern "C" int ReportDebugMessage(const char* format, ...);

extern int gSpeechBankLimit;
extern int gSpeechBankCount;

// The archives with the banks' headers, and those with their recordings.
const char* gPaPlayerHeaders = "AUDIO/spch_pa/pnamehdr.big";
const char* gPaTeamHeaders = "AUDIO/spch_pa/tnamehdr.big";
const char* gPbpPlayerHeaders = "AUDIO/spch_pbp/pnamehdr.big";
const char* gPbpTeamHeaders = "AUDIO/spch_pbp/tnamehdr.big";
const char* gPbpStadiumHeaders = "AUDIO/spch_pbp/stdnmhdr.big";
const char* gPaPlayerData = "AUDIO/spch_pa/pnamedat.big";
const char* gPaTeamData = "AUDIO/spch_pa/tnamedat.big";
const char* gPbpPlayerData = "AUDIO/spch_pbp/pnamedat.big";
const char* gPbpTeamData = "AUDIO/spch_pbp/tnamedat.big";
const char* gPbpStadiumData = "AUDIO/spch_pbp/stdnmdat.big";

PlayerNames* gPlayerNames = 0;

// Puts the numbers of the names in order, for qsort.
static int CompareNames(const void* a, const void* b)
{
    const int* first = (const int*)a;
    const int* second = (const int*)b;
    if (*first < *second) {
        return -1;
    }
    return *first > *second;
}

// Makes room for the most banks that a game can have.
PlayerNames::PlayerNames()
{
    mNumPbpPlayers = 0;
    mNumPbpTeams = 0;
    mNumPaPlayers = 0;
    mNumPaTeams = 0;
    mLoaded = false;
    mpPaPlayers = new ((cMemHeap*)0) Bank[MAX_PLAYERS];
    mpPbpPlayers = new ((cMemHeap*)0) Bank[MAX_PBP_PLAYER_BANKS];
    mpPaTeams = new ((cMemHeap*)0) Bank[MAX_TEAM_BANKS];
    mpPbpTeams = new ((cMemHeap*)0) Bank[MAX_TEAM_BANKS];
    mpPbpStadiums = new ((cMemHeap*)0) Bank[MAX_STADIUM_BANKS];
    mpPlayers = new ((cMemHeap*)0) int[MAX_PLAYERS];
    MEM_validateclasses();
}

// Only the list of the players is freed; the lists of the banks are not.
PlayerNames::~PlayerNames()
{
    if (mLoaded) {
        Unload();
    }
    delete[] mpPlayers;
    MEM_validateclasses();
}

// How many banks the speech library has to have room for.
int PlayerNames::GetBankCount()
{
    return MAX_PLAYERS + MAX_PBP_PLAYER_BANKS + 2 * MAX_TEAM_BANKS + MAX_STADIUM_BANKS;
}

// Loads the banks for the game that is about to start.
void PlayerNames::Load()
{
    MEM_validateclasses();
    if (mLoaded) {
        Unload();
    }
    mBytes = 0;
    FindPlayers();
    LoadPaPlayers();
    LoadPbpPlayers();
    LoadPaTeams();
    LoadPbpTeams();
    LoadPbpStadiums();
    int total = mNumPaPlayers + mNumPaTeams + mNumPbpTeams + mNumPbpPlayers + mNumPbpStadiums;
    MEM_validateclasses();
    ReportDebugMessage("Name manager loaded a total of %d banks taking up %d bytes in memory.\n", total, mBytes);
    mLoaded = true;
}

// Lists the names of the players on both teams, each once. A team that plays itself is only looked at once. The
// numbers from 20000 on stand for the same recordings as those from 0 on.
void PlayerNames::FindPlayers()
{
    int numTeams = NUM_TEAM_SIDES;
    cInGameState* state = gGameStore->mGames[0]->mGame.mState;
    cInGameTeam* home = state->GetTeam(TEAM_HOME);
    cInGameTeam* away = state->GetTeam(TEAM_AWAY);
    if (state->GetHomeTeamID() == state->GetAwayTeamID()) {
        numTeams = 1;
    }
    mNumPlayers = numTeams * ROSTER_SIZE;
    for (int i = 0; i < ROSTER_SIZE; i++) {
        mpPlayers[i] = home->GetPlayerRating(PLAYERATTRIB_AUDIOID, i);
        if (mpPlayers[i] >= 20000) {
            mpPlayers[i] -= 20000;
        }
    }
    if (numTeams > 1) {
        for (int i = ROSTER_SIZE; i < MAX_PLAYERS; i++) {
            mpPlayers[i] = away->GetPlayerRating(PLAYERATTRIB_AUDIOID, i - ROSTER_SIZE);
            if (mpPlayers[i] >= 20000) {
                mpPlayers[i] -= 20000;
            }
        }
    }
    qsort(mpPlayers, mNumPlayers, sizeof(int), CompareNames);
    for (int i = mNumPlayers - 1; i > 0; i--) {
        if (mpPlayers[i] == mpPlayers[i - 1]) {
            for (int j = i; j < mNumPlayers - 1; j++) {
                mpPlayers[j] = mpPlayers[j + 1];
            }
            mNumPlayers--;
            mpPlayers[mNumPlayers] = 0;
        }
    }
}

// Loads the header of one bank from the archive that is open, and looks up where its recordings are in the other
// archive. The speech library must keep room for one more bank.
bool PlayerNames::LoadBank(const char* name, void* archive, Bank* bank)
{
    char header[16];
    char data[16];
    int length;
    bool result = false;
    strcpy(header, name);
    strcat(header, ".hdr");
    strcpy(data, name);
    strcat(data, ".dat");
    if (ResourceFileExists(header, 1)) {
        bank->mpHeader = (char*)LoadResourceFile(header, &length, 0);
        mBytes += length;
        if (gSpeechBankCount < gSpeechBankLimit - 1) {
            bank->mHandle = SPCH_AddBank(bank->mpHeader);
            gSpeechBankCount++;
        }
        bank->mOffset = BIG_locateoffset(archive, data);
        result = true;
    }
    return result;
}

// Reads the list of what is in an archive.
void* PlayerNames::LoadArchiveHeader(const char* path)
{
    return LoadResourceArchiveHeader(path, 0);
}

// Loads the play-by-play's names of the players. A name can have been recorded in up to three ways.
void PlayerNames::LoadPbpPlayers()
{
    void* archive = LoadArchiveHeader(gPbpPlayerData);
    if (archive) {
        HANDLE_def* handle;
        if (FILESYS_addbigsync(gPbpPlayerHeaders, 0, 0, &handle)) {
            mNumPbpPlayers = 0;
            for (int i = 0; i < mNumPlayers; i++) {
                char name[16];
                sprintf(name, "%04da", mpPlayers[i]);
                if (LoadBank(name, archive, &mpPbpPlayers[mNumPbpPlayers])) {
                    mNumPbpPlayers++;
                }
                name[4] = 'c';
                if (LoadBank(name, archive, &mpPbpPlayers[mNumPbpPlayers])) {
                    mNumPbpPlayers++;
                }
                name[4] = 'd';
                if (LoadBank(name, archive, &mpPbpPlayers[mNumPbpPlayers])) {
                    mNumPbpPlayers++;
                }
            }
            FILESYS_delbigsync(handle, 0);
        }
        MEM_free(archive);
    }
}

// Loads the stadium announcer's names of the players.
void PlayerNames::LoadPaPlayers()
{
    void* archive = LoadArchiveHeader(gPaPlayerData);
    if (archive) {
        HANDLE_def* handle;
        if (FILESYS_addbigsync(gPaPlayerHeaders, 0, 0, &handle)) {
            mNumPaPlayers = 0;
            for (int i = 0; i < mNumPlayers; i++) {
                char name[16];
                sprintf(name, "%04d", mpPlayers[i]);
                if (LoadBank(name, archive, &mpPaPlayers[mNumPaPlayers])) {
                    mNumPaPlayers++;
                }
            }
            FILESYS_delbigsync(handle, 0);
        }
        MEM_free(archive);
    }
}

// Loads the play-by-play's names of the teams.
void PlayerNames::LoadPbpTeams()
{
    void* archive = LoadArchiveHeader(gPbpTeamData);
    if (archive) {
        HANDLE_def* handle;
        if (FILESYS_addbigsync(gPbpTeamHeaders, 0, 0, &handle)) {
            char name[16];
            cInGameTeam* teams = gGameStore->mGames[0]->mGame.mState->mTeams;
            int first = teams[0].mTeamInfo.ReadInt(2, 0);
            int second = teams[1].mTeamInfo.ReadInt(2, 0);
            mNumPbpTeams = 0;
            sprintf(name, "%02d", first);
            if (LoadBank(name, archive, &mpPbpTeams[mNumPbpTeams])) {
                mNumPbpTeams++;
            }
            if (first != second) {
                sprintf(name, "%02d", second);
                if (LoadBank(name, archive, &mpPbpTeams[mNumPbpTeams])) {
                    mNumPbpTeams++;
                }
            }
            FILESYS_delbigsync(handle, 0);
        }
        MEM_free(archive);
    }
}

// Loads the stadium announcer's names of the teams.
void PlayerNames::LoadPaTeams()
{
    void* archive = LoadArchiveHeader(gPaTeamData);
    if (archive) {
        HANDLE_def* handle;
        if (FILESYS_addbigsync(gPaTeamHeaders, 0, 0, &handle)) {
            char name[16];
            cInGameTeam* teams = gGameStore->mGames[0]->mGame.mState->mTeams;
            int first = teams[0].mTeamInfo.ReadInt(2, 0);
            int second = teams[1].mTeamInfo.ReadInt(2, 0);
            mNumPaTeams = 0;
            sprintf(name, "%02d", first);
            if (LoadBank(name, archive, &mpPaTeams[mNumPaTeams])) {
                mNumPaTeams++;
            }
            if (first != second) {
                sprintf(name, "%02d", second);
                if (LoadBank(name, archive, &mpPaTeams[mNumPaTeams])) {
                    mNumPaTeams++;
                }
            }
            FILESYS_delbigsync(handle, 0);
        }
        MEM_free(archive);
    }
}

// Loads the play-by-play's name of the ballpark, which goes by the club that plays there. It can have been
// recorded in two ways.
void PlayerNames::LoadPbpStadiums()
{
    void* archive = LoadArchiveHeader(gPbpStadiumData);
    if (archive) {
        HANDLE_def* handle;
        if (FILESYS_addbigsync(gPbpStadiumHeaders, 0, 0, &handle)) {
            char name[16];
            int team;
            cBackend* game = gGameStore->mGames[0];
            int park = game->mConditions->mPark;
            if (park == PARK_OWNER) {
                const int teams[16] = {
                    101, 114, 102, 103, 104, 115, 105, 106, 107, 108, 109, 110, 111, 112, 113, 116
                };
                int owner = game->mConditions->mUnk78;
                team = owner >= 1 && owner <= 16 ? teams[owner - 1] : 0;
            } else {
                team = gBallparkTeams[park];
            }
            mNumPbpStadiums = 0;
            sprintf(name, "%02da", team);
            if (LoadBank(name, archive, &mpPbpStadiums[mNumPbpStadiums])) {
                mNumPbpStadiums++;
            }
            name[2] = 'b';
            if (LoadBank(name, archive, &mpPbpStadiums[mNumPbpStadiums])) {
                mNumPbpStadiums++;
            }
            FILESYS_delbigsync(handle, 0);
        }
        MEM_free(archive);
    }
}

// Takes a bank away from the speech library and frees it.
void PlayerNames::UnloadBank(Bank* bank)
{
    if (bank->mHandle != -1) {
        SPCH_FreeBank(bank->mHandle);
        gSpeechBankCount--;
        bank->mHandle = -1;
    }
    bank->mOffset = 0;
    if (bank->mpHeader) {
        MEM_free(bank->mpHeader);
        bank->mpHeader = 0;
    }
}

// Unloads every bank.
void PlayerNames::Unload()
{
    int i;
    MEM_validateclasses();
    for (i = 0; i < mNumPaPlayers; i++) {
        UnloadBank(&mpPaPlayers[i]);
    }
    for (i = 0; i < mNumPbpPlayers; i++) {
        UnloadBank(&mpPbpPlayers[i]);
    }
    for (i = 0; i < mNumPbpTeams; i++) {
        UnloadBank(&mpPbpTeams[i]);
    }
    for (i = 0; i < mNumPaTeams; i++) {
        UnloadBank(&mpPaTeams[i]);
    }
    for (i = 0; i < mNumPbpStadiums; i++) {
        UnloadBank(&mpPbpStadiums[i]);
    }
    MEM_validateclasses();
    mLoaded = false;
}

// Looks for the bank with a handle, first among those of the play-by-play and then among the stadium
// announcer's. Sets the debug menu has switched off are left out.
int PlayerNames::Find(int bank, int* offset, const char** path)
{
    int stream = -1;
    int i;
    if (gStreamEnabled[STREAM_PBP_SPEECH]) {
        for (i = 0; i < mNumPbpPlayers; i++) {
            if (mpPbpPlayers[i].mHandle == bank) {
                stream = STREAM_PBP_SPEECH;
                *offset = mpPbpPlayers[i].mOffset;
                *path = gPbpPlayerData;
                break;
            }
        }
        if (stream == -1) {
            for (i = 0; i < mNumPbpTeams; i++) {
                if (mpPbpTeams[i].mHandle == bank) {
                    stream = STREAM_PBP_SPEECH;
                    *offset = mpPbpTeams[i].mOffset;
                    *path = gPbpTeamData;
                    break;
                }
            }
        }
        if (stream == -1) {
            for (i = 0; i < mNumPbpStadiums; i++) {
                if (mpPbpStadiums[i].mHandle == bank) {
                    stream = STREAM_PBP_SPEECH;
                    *offset = mpPbpStadiums[i].mOffset;
                    *path = gPbpStadiumData;
                    break;
                }
            }
        }
    }
    if (gStreamEnabled[STREAM_PA_SPEECH] && stream == -1) {
        for (i = 0; i < mNumPaPlayers; i++) {
            if (mpPaPlayers[i].mHandle == bank) {
                stream = STREAM_PA_SPEECH;
                *offset = mpPaPlayers[i].mOffset;
                *path = gPaPlayerData;
                break;
            }
        }
        if (stream == -1) {
            for (i = 0; i < mNumPaTeams; i++) {
                if (mpPaTeams[i].mHandle == bank) {
                    stream = STREAM_PA_SPEECH;
                    *offset = mpPaTeams[i].mOffset;
                    *path = gPaTeamData;
                    break;
                }
            }
        }
    }
    return stream;
}
