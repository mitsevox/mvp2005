// festamps.h: the stamps. Many screens are shared (one statistics screen shows batting, pitching and
// fielding), and the stamp a transition sets tells the screen which version of itself to show. The
// names are EA's, from the text of the transition records' SetStamp field; the path is ours
// (evidence.tsv).
#ifndef FESTAMPS_H
#define FESTAMPS_H

#define FE_STAMPS(CHOICE)                           \
    CHOICE(TRANSACTIONS, 1)                         \
    CHOICE(ROSTERS, 2)                              \
    CHOICE(BATTING_STATS, 3)                        \
    CHOICE(PITCHING_STATS, 4)                       \
    CHOICE(FIELDING_STATS, 5)                       \
    CHOICE(BASERUNNING_STATS, 6)                    \
    CHOICE(PITCHING, 7)                             \
    CHOICE(BATTING, 8)                              \
    CHOICE(DEFENSE, 9)                              \
    CHOICE(POSSIBLE_CPU_INITIATED_TRADE, 10)        \
    CHOICE(REVIEW_CPU_INITIATED_TRADE, 11)          \
    CHOICE(FREE_AGENTS, 12)                         \
    CHOICE(ROOKIES, 13)                             \
    CHOICE(CHECK_FOR_EMPTY, 14)                     \
    CHOICE(TEAMGOALSMODE_MONTHLY_SUMMARY, 15)       \
    CHOICE(TEAMGOALSMODE_END_OF_REGULAR_SEASON, 16) \
    CHOICE(TEAMGOALSMODE_TEAM_SELECT, 17)           \
    CHOICE(TEAMGOALSMODE_TEAM_GOALS, 18)            \
    CHOICE(TEAMGOALSMODE_ORGANIZATION_INFO, 19)     \
    CHOICE(TEAMGOALSMODE_SEASON_SUMMARY, 20)        \
    CHOICE(TEAMGOALSMODE_MANAGEMENT_OFFER, 21)      \
    CHOICE(STANDINGS_FRANCHISE, 22)                 \
    CHOICE(STANDINGS_FRANCHISE_STATIC, 23)          \
    CHOICE(PAYROLL_RE_SIGN, 24)                     \
    CHOICE(PAYROLL_SIGN_ROOKIES, 25)                \
    CHOICE(REVIEW_DRAFT, 26)                        \
    CHOICE(PLAYOFFTREE_STATIC, 27)                  \
    CHOICE(SIM_TODAYS_USER_GAME, 28)                \
    CHOICE(SIM_MODE_PER_HALF_INNING, 29)            \
    CHOICE(SIM_MODE_PER_AT_BAT, 30)                 \
    CHOICE(SIM_MODE_PER_HALF_INNING_INTERVENED, 31) \
    CHOICE(SIM_RESUME_AFTER_INTERVENE, 32)          \
    CHOICE(INACTIVECONTROLLER, 33)                  \
    CHOICE(ROSTER_INVALID, 34)                      \
    CHOICE(PINCH_HITTER, 35)                        \
    CHOICE(PINCH_RUNNER, 36)                        \
    CHOICE(BULLPEN, 37)                             \
    CHOICE(SUB_PITCHER, 38)                         \
    CHOICE(CHANGE_DEFENSIVE_POSITION, 39)           \
    CHOICE(DEFENSIVE_SUB, 40)                       \
    CHOICE(DOUBLE_SWITCH_1, 41)                     \
    CHOICE(DOUBLE_SWITCH_2, 42)                     \
    CHOICE(ENDOFGAME, 43)                           \
    CHOICE(GAMEPLAYOPTIONS_GLOBAL, 44)              \
    CHOICE(GAMEPLAYOPTIONS_GAME, 45)                \
    CHOICE(EDITCREATEDPLAYER, 46)                   \
    CHOICE(AWARDS_OFF_MENU, 47)                     \
    CHOICE(FANTASY_DRAFT, 48)                       \
    CHOICE(DRAFT_OVER, 49)                          \
    CHOICE(PLAY_MOVIE, 50)                          \
    CHOICE(OPTIONS_GAMEPPLAY, 51)                   \
    CHOICE(OPTIONS_NEW_TOURNAMENT, 52)              \
    CHOICE(OPTIONS_NEW_FRANCHISE, 53)               \
    CHOICE(OPTIONS_NEW_OWNERMODE, 54)               \
    CHOICE(OPTIONS_TOURNAMENT, 55)                  \
    CHOICE(OPTIONS_FRANCHISE, 56)                   \
    CHOICE(OPTIONS_OWNERMODE, 57)                   \
    CHOICE(OPTIONS_HRD, 58)                         \
    CHOICE(OPTIONS_PITCHER_SHOWDOWN, 59)            \
    CHOICE(OPTIONS_BATTERPITCHERDUEL, 60)           \
    CHOICE(OPTIONS_MANAGERCHALLENGE, 61)            \
    CHOICE(OPTIONS_SCENARIOEDIT, 62)                \
    CHOICE(OPTIONS_AUDIO, 63)                       \
    CHOICE(OPTIONS_VIDEO, 64)                       \
    CHOICE(OPTIONS_TUNING, 65)                      \
    CHOICE(MINIGAME_BATTING, 66)                    \
    CHOICE(MINIGAME_PITCHING, 67)                   \
    CHOICE(MINIGAME_PITCHING_UNTIMED, 68)           \
    CHOICE(INGAMESETTINGS_GAMEPLAY, 69)             \
    CHOICE(INGAMESETTINGS_VISUAL, 70)               \
    CHOICE(INGAMESETTINGS_DISPLAY, 71)              \
    CHOICE(INGAMESETTINGS_CONTROLLER, 72)           \
    CHOICE(INGAMESETTINGS_AUDIO, 73)                \
    CHOICE(HOMERUNSHOWDOWN, 74)                     \
    CHOICE(PITCHERSHOWDOWN, 75)                     \
    CHOICE(BATTERPITCHERDUEL, 76)                   \
    CHOICE(EDIT, 77)                                \
    CHOICE(CONTSIGNMENU, 78)                        \
    CHOICE(FREEAGENTSIGN, 79)                       \
    CHOICE(UNLOCKABLE_JERSEYS, 80)                  \
    CHOICE(UNLOCKABLE_PLAYERS, 81)                  \
    CHOICE(UNLOCKABLE_TEAMS, 82)                    \
    CHOICE(UNLOCKABLE_STADIUMS, 83)                 \
    CHOICE(FREEAGENTSIGN_FIRST_TIME_IN, 84)         \
    CHOICE(OFFSEASON_ACTION_COMPLETED, 85)          \
    CHOICE(EMAIL, 86)                               \
    CHOICE(DISCONNECT_AFTER_TRANS, 87)              \
    CHOICE(CURRENT_BATTER, 88)                      \
    CHOICE(ON_DECK_BATTER, 89)                      \
    CHOICE(OWNERSBOX_CONCESSIONS, 90)               \
    CHOICE(OWNERSBOX_TICKETS, 91)                   \
    CHOICE(OWNERSBOX_STORE_ITEMS, 92)               \
    CHOICE(ROUND_SUMMARY, 93)

#define FE_STAMP_ENUM(name, value) FE_STAMP_##name = value,
enum eFEStamp {
    FE_STAMP_NONE = 0,
    FE_STAMPS(FE_STAMP_ENUM)
    FE_NUM_STAMPS
};
#undef FE_STAMP_ENUM

// How the next screen behaves. A transition can set any number of these; the names are EA's, from
// the text of its StampFlags field.
#define FE_STAMP_FLAGS(CHOICE)                    \
    CHOICE(SET_TO_DEFAULTS, 1 << 0)               \
    CHOICE(ALLOW_TEAM_CHANGE, 1 << 1)             \
    CHOICE(DISALLOW_TEAM_CHANGE, 1 << 2)          \
    CHOICE(DISABLE_RIGHTBAR, 1 << 3)              \
    CHOICE(ALLOW_GOING_BACK, 1 << 4)              \
    CHOICE(DISALLOW_GOING_BACK, 1 << 5)           \
    CHOICE(DISALLOW_LINEUP_CHANGE, 1 << 6)        \
    CHOICE(CHECK_IF_TRANSACTIONS_ALLOWED, 1 << 7) \
    CHOICE(LOCAL_ONLY, 1 << 8)                    \
    CHOICE(SAVE_TO_DB_ON_ACCEPT, 1 << 9)          \
    CHOICE(DO_NOT_RETRIEVE_FROM_DB, 1 << 10)      \
    CHOICE(UPDATE_BACKEND, 1 << 11)               \
    CHOICE(USE_EMPTY_STATE, 1 << 12)              \
    CHOICE(IS_IN_DAILY_LOOP, 1 << 13)             \
    CHOICE(IS_IN_APT, 1 << 14)

#define FE_STAMP_FLAG_ENUM(name, value) FE_STAMP_FLAG_##name = value,
enum eFEStampFlag {
    FE_STAMP_FLAGS(FE_STAMP_FLAG_ENUM)
};
#undef FE_STAMP_FLAG_ENUM

#endif
