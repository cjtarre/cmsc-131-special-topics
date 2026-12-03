#ifndef TLE_GAME_H
#define TLE_GAME_H

#include "cases.h"
#include "evidence.h"

#define TLE_MAX_LINKS 24

typedef struct {
    int32_t claim_id;
    int32_t evidence_id;
    int32_t interpretation;
} TleLink;

typedef enum {
    TLE_MENU, TLE_ASSIGNMENT, TLE_ARCHIVE, TLE_BRIEFING,
    TLE_INVESTIGATION, TLE_ARGUMENT, TLE_REPORT
} TleScreen;

typedef enum {
    TLE_ACTION_PENDING = -1,
    TLE_ACTION_INVALID = 0,
    TLE_ACTION_OK = 1
} TleActionStatus;

typedef enum {
    TLE_OUTCOME_PENDING = -1,
    TLE_CORRECT_STRONG = 0,
    TLE_CORRECT_WEAK = 1,
    TLE_INCORRECT_SUSPECT = 2
} TleOutcome;

typedef struct {
    TleLink selection;
    int32_t computed;
    int32_t interpretation_correct;
} TleEvaluatedLink;

/* Copy values at submission; case data itself stays const for the app lifetime. */
typedef struct {
    const TleCaseInfo *case_info;
    int32_t accused_id;
    TleOutcome outcome;
    TleEvaluatedLink selected[TLE_MAX_ARGUMENT_LINKS];
    size_t selected_count;
} TleReportSnapshot;

typedef struct {
    TleScreen screen;
    const TleCaseInfo *active_case;
    TleLink links[TLE_MAX_LINKS];
    size_t link_count;
    int reveal_unlocked;
    int32_t accused_id;
    int report_ready;
    TleReportSnapshot report;
} TleGame;

void tle_game_init(TleGame *game);
int tle_game_select_case(TleGame *game, size_t index);
/* Replace an existing claim/evidence pair instead of duplicating it. */
int tle_game_put_link(TleGame *game, TleLink link);
int tle_game_remove_link(TleGame *game, size_t index);

/* Lookup checks availability before invoking NASM. Pending never means correct. */
TleActionStatus tle_game_evaluate_link(const TleGame *game, TleLink link,
                                      TleEvaluatedLink *evaluation);
/* Invalid or pending operations leave game state unchanged. */
TleActionStatus tle_game_try_reveal(TleGame *game);
TleActionStatus tle_game_submit_accusation(TleGame *game, int32_t suspect_id,
                                          const size_t *link_indices, size_t count);

#endif
