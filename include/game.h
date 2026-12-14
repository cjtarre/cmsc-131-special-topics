/* Mutable investigation state and the functions that edit it. Distinguish a saved link
 * from its computed evaluation and report snapshot.
 */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_GAME_H

/* Define TLE_GAME_H for later compilation; uses of the name expand to the value/body below. */
#define TLE_GAME_H

#include "cases.h"                                      /* Import cases.h needed by this file. */
#include "evidence.h"                                   /* Import evidence.h needed by this file. */

/* Define TLE_MAX_LINKS for later compilation; uses of the name expand to the value/body below. */
#define TLE_MAX_LINKS 24

/* Start a structure type: these named fields travel together. */
typedef struct {
    int32_t claim_id;                                   /* Stable ID of the statement in this finding. */
    int32_t evidence_id;                                /* Stable ID of the clue in this finding. */
    /* The player-selected Supports/Contradicts/Insufficient classification. */
    int32_t interpretation;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleLink;

/* Start an enum type: named values represent the allowed states. */
typedef enum {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    TLE_MENU, TLE_ASSIGNMENT, TLE_ARCHIVE, TLE_BRIEFING,

    /* Supply the next part of the surrounding declaration, call or data entry. */
    TLE_INVESTIGATION, TLE_ARGUMENT, TLE_REPORT
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleScreen;

/* Start an enum type: named values represent the allowed states. */
typedef enum {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_ACTION_PENDING = -1,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_ACTION_INVALID = 0,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_ACTION_OK = 1
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleActionStatus;

/* Start an enum type: named values represent the allowed states. */
typedef enum {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_OUTCOME_PENDING = -1,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_CORRECT_STRONG = 0,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_CORRECT_WEAK = 1,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_INCORRECT_SUSPECT = 2
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleOutcome;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    TleLink selection;
    int32_t computed;                                   /* Classification returned by the evaluator. */
    /* Match status between the chosen and computed classifications. */
    int32_t interpretation_correct;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleEvaluatedLink;

/* Copy values at submission; case data itself stays const for the app lifetime. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    const TleCaseInfo *case_info;                       /* Read-only metadata/content for this case. */
    int32_t accused_id;                                 /* Suspect selected for the submitted accusation. */

    /* Internal accusation result; the UI withholds solution details for an open case. */
    TleOutcome outcome;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleEvaluatedLink selected[TLE_MAX_ARGUMENT_LINKS];
    size_t selected_count;                              /* Number of findings copied into the report. */
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleReportSnapshot;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    TleScreen screen;
    const TleCaseInfo *active_case;                     /* Read-only case selected for the current investigation. */

    /* Declare or initialize the local/shared value used by the following operations. */
    TleLink links[TLE_MAX_LINKS];
    size_t link_count;                                  /* Number of saved findings currently in use. */
    int reveal_unlocked;                                /* Whether the expanded case file is available. */
    int32_t accused_id;                                 /* Suspect selected for the submitted accusation. */
    /* Whether the current report snapshot is valid for display/export. */
    int report_ready;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleReportSnapshot report;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleGame;

/* Declare tle_game_init so other code can call it with this signature. Initialize a
 * game when the pointer is valid; start with no active investigation.
 */
void tle_game_init(TleGame *game);

/* Declare tle_game_select_case so other code can call it with this signature. Select
 * a catalog case and reset links, reveal state and report state for that investigation.
 */
int tle_game_select_case(TleGame *game, size_t index);
/* Replace an existing claim/evidence pair instead of duplicating it. */
/* Declare tle_game_put_link so other code can call it with this signature. Validate
 * a link, revise an existing claim/evidence pair or append a new one, and invalidate the old
 * report.
 */
int tle_game_put_link(TleGame *game, TleLink link);

/* Declare tle_game_remove_link so other code can call it with this signature. Remove
 * one saved link, compact the remaining entries and invalidate the old report.
 */
int tle_game_remove_link(TleGame *game, size_t index);

/* Lookup checks availability before invoking NASM. Pending never means correct. */

/* tle_game_evaluate_link()
 * Resolve the selected visible records, call both NASM routines and fill the evaluation output only with valid results.
 */
/* Function signature: the types show what enters and what this function returns. */
TleActionStatus tle_game_evaluate_link(const TleGame *game, TleLink link,
                                      TleEvaluatedLink *evaluation);
/* Invalid or pending operations leave game state unchanged. */
/* Declare tle_game_try_reveal so other code can call it with this signature. Find
 * every required opening finding and confirm its NASM interpretation before unlocking the
 * expanded case.
 */
TleActionStatus tle_game_try_reveal(TleGame *game);

/* tle_game_submit_accusation()
 * Validate distinct selected links, evaluate them through NASM, and save a report based on the culprit and accepted argument.
 */
/* Function signature: the types show what enters and what this function returns. */
TleActionStatus tle_game_submit_accusation(TleGame *game, int32_t suspect_id,
                                          const size_t *link_indices, size_t count);

#endif                                                  /* End this compile-time branch or include guard. */
