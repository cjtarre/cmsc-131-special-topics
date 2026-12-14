/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */
#include "game.h"                                       /* Import game.h needed by this file. */
#include "report.h"                                     /* Import report.h needed by this file. */
#include "fixtures/sample_case.h"                       /* Import fixtures/sample_case.h needed by this file. */

/* Declare or initialize the local/shared value used by the following operations. */
static int failures;

/* check()
 * Print the supplied PASS/FAIL label and update the test failure count.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check(int condition, const char *name)
{                                                       /* Open this block. */
    /* Print a test result or diagnostic. */
    printf("%s %s\n", condition ? "PASS" : "FAIL", name);
    if (!condition) { ++failures; }                     /* Choose this branch according to the condition shown below. */
}                                                       /* End check(). */


/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    char error[200];

    /* Declare or initialize the local/shared value used by the following operations. */
    char text[8] = "old";

    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseInfo changed = tle_sample_case;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseInfo pending_fixture = {
        /* Update the value or counter shown; later checks/drawing use the updated state. */
        .id=98, .title="Pending case fixture", .focus="Test readiness",

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        .status="Fixture", .content=NULL, .story=NULL
    };                                                  /* Close the preceding block. */

    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseContent content = *changed.content;
    TleGame game;                                       /* Read-only access to current game data in a tool context. */

    /* Declare or initialize the local/shared value used by the following operations. */
    TleGame before;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleEvaluatedLink evaluated;
    TleEvidenceCard evidence[2];                        /* The selected evidence data used by this operation. */

    /* Declare or initialize the local/shared value used by the following operations. */
    TleReveal reveal = *content.reveal;

    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    TleRequiredLink reveal_link = {101, 202, TLE_INSUFFICIENT};

    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    TleRequiredLink duplicates[] = {{101,201,TLE_CONTRADICTS}, {101,201,TLE_CONTRADICTS}};

    /* Declare or initialize the local/shared value used by the following operations. */
    TleArgumentSet argument = {duplicates, 2};

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t selected[] = {0, 1};

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t repeated[] = {0, 0};

    /* Verify: complete sample case validates. */
    puts("\nCASE CONTRACT / Lookup and visibility");
    check(tle_case_validate(&tle_sample_case, error, sizeof(error)) == TLE_CASE_READY,
          "complete sample case validates");

    /* Verify: metadata-only fixture stays pending. */
    check(tle_case_validate(&pending_fixture, error, sizeof(error)) == TLE_CASE_PENDING,
          "metadata-only fixture stays pending");
    /* Verify: null case. */
    check(tle_case_validate(NULL, NULL, 0) == TLE_CASE_INVALID, "null case");

    /* Verify: suspect lookup. */
    check(tle_case_suspect(&tle_sample_case, 2) != NULL, "suspect lookup");

    /* Verify: unknown claim. */
    check(tle_case_claim(&tle_sample_case, 999, 0) == NULL, "unknown claim");

    /* Verify: hidden evidence stays hidden. */
    check(tle_case_evidence(&tle_sample_case, 202, 0) == NULL, "hidden evidence stays hidden");

    /* Verify: reveal makes evidence available. */
    check(tle_case_evidence(&tle_sample_case, 202, 1) != NULL, "reveal makes evidence available");

    /* Verify: lookup with null case. */
    check(tle_case_evidence(NULL, 201, 0) == NULL, "lookup with null case");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    changed.content = &content;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    content.culprit_id = 99;

    /* Verify: reject unknown culprit. */
    puts("\nCASE CONTRACT / Invalid case data");
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reject unknown culprit");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    content = *tle_sample_case.content;
    /* Copy a fixed number of bytes. */
    memcpy(evidence, content.evidence, sizeof(evidence));

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    evidence[1].record.id = evidence[0].record.id;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    content.evidence = evidence;

    /* Verify: reject duplicate evidence IDs. */
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reject duplicate evidence IDs");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    content = *tle_sample_case.content;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    reveal.required_links = &reveal_link;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    content.reveal = &reveal;

    /* Verify: reveal cannot depend on its own hidden clue. */
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reveal cannot depend on its own hidden clue");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    content = *tle_sample_case.content;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    content.accepted_arguments = &argument;

    /* Verify: reject duplicate required links. */
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reject duplicate required links");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    content = *tle_sample_case.content;
    /* Copy a fixed number of bytes. */
    memcpy(evidence, content.evidence, sizeof(evidence));

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    evidence[0].record.end_minute = 1500;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    content.evidence = evidence;

    /* Verify: reject invalid time. */
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reject invalid time");

    /* Initialize a game when the pointer is valid; start with no active investigation. */
    tle_game_init(&game);

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.active_case = &tle_sample_case;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.screen = TLE_INVESTIGATION;

    /* Verify: pending NASM result cannot be mistaken for correctness. */
    puts("\nEVALUATION / Pending and invalid input");
    check(tle_game_evaluate_link(&game, (TleLink){101,201,TLE_CONTRADICTS}, &evaluated) == TLE_ACTION_PENDING &&
          evaluated.computed == TLE_PENDING && evaluated.interpretation_correct == TLE_PENDING,
          "pending NASM result cannot be mistaken for correctness");

    /* Verify: evaluation rejects hidden evidence. */
    check(tle_game_evaluate_link(&game, (TleLink){102,202,TLE_SUPPORTS}, &evaluated) == TLE_ACTION_INVALID,
          "evaluation rejects hidden evidence");

    /* Verify: evaluation rejects invalid interpretation. */
    check(tle_game_evaluate_link(&game, (TleLink){101,201,99}, &evaluated) == TLE_ACTION_INVALID,
          "evaluation rejects invalid interpretation");

    /* Verify: evaluation requires an output. */
    check(tle_game_evaluate_link(&game, (TleLink){101,201,TLE_SUPPORTS}, NULL) == TLE_ACTION_INVALID,
          "evaluation requires an output");

    /* Validate a link, revise an existing claim/evidence pair or append a new one, and invalidate the old report. */
    tle_game_put_link(&game, (TleLink){101,201,TLE_CONTRADICTS});

    /* Validate a link, revise an existing claim/evidence pair or append a new one, and invalidate the old report. */
    tle_game_put_link(&game, (TleLink){102,201,TLE_INSUFFICIENT});
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    before = game;

    /* Verify: pending engine leaves reveal state unchanged. */
    check(tle_game_try_reveal(&game) == TLE_ACTION_PENDING && memcmp(&game,&before,sizeof(game)) == 0,
          "pending engine leaves reveal state unchanged");

    /* Verify: accusation rejects selecting the same link twice. */
    puts("\nACCUSATION / Validation and report state");
    check(tle_game_submit_accusation(&game,1,repeated,2) == TLE_ACTION_INVALID,
          "accusation rejects selecting the same link twice");

    /* Verify: accusation rejects unknown suspect. */
    check(tle_game_submit_accusation(&game,99,selected,2) == TLE_ACTION_INVALID,
          "accusation rejects unknown suspect");

    /* Verify: accusation requires at least two links. */
    check(tle_game_submit_accusation(&game,1,selected,1) == TLE_ACTION_INVALID,
          "accusation requires at least two links");

    /* Verify: pending engine never fabricates a report. */
    check(tle_game_submit_accusation(&game,1,selected,2) == TLE_ACTION_PENDING &&
          !game.report_ready && memcmp(&game,&before,sizeof(game)) == 0,
          "pending engine never fabricates a report");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.report_ready = 1;

    /* Validate a link, revise an existing claim/evidence pair or append a new one, and invalidate the old report. */
    tle_game_put_link(&game, (TleLink){101,201,TLE_SUPPORTS});

    /* Verify: link revision invalidates old report. */
    check(!game.report_ready, "link revision invalidates old report");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.report_ready = 1;

    /* Remove one saved link, compact the remaining entries and invalidate the old report. */
    tle_game_remove_link(&game,0);

    /* Verify: link removal invalidates old report. */
    check(!game.report_ready, "link removal invalidates old report");

    /* Verify: invalid snapshot clears stale display text. */
    check(tle_report_format(&game.report,text,sizeof(text)) == -1 && text[0] == '\0',
          "invalid snapshot clears stale display text");

    /* Print a test result or diagnostic. */
    printf("\n%d failure(s). Host tests use pending-only ASM linker stubs.\n",failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures ? 1 : 0;
}                                                       /* End main(). */
