#ifndef TLE_GAME_H
#define TLE_GAME_H

#include "cases.h"
#include "evidence.h"

#define TLE_MAX_LINKS 24
#define TLE_MAX_ARGUMENT_LINKS 3

typedef struct {
    int32_t claim_id;
    int32_t evidence_id;
    int32_t interpretation;
} TleLink;

typedef enum {
    TLE_MENU, TLE_ASSIGNMENT, TLE_ARCHIVE, TLE_BRIEFING,
    TLE_INVESTIGATION, TLE_ARGUMENT, TLE_REPORT
} TleScreen;

typedef struct {
    TleScreen screen;
    const TleCaseInfo *active_case;
    TleLink links[TLE_MAX_LINKS];
    size_t link_count;
    int reveal_unlocked;
    int32_t accused_id;
    int report_ready;
} TleGame;

void tle_game_init(TleGame *game);
int tle_game_select_case(TleGame *game, size_t index);
/* Replace an existing claim/evidence pair instead of duplicating it. */
int tle_game_put_link(TleGame *game, TleLink link);
int tle_game_remove_link(TleGame *game, size_t index);

#endif
