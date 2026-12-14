/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <stdlib.h>                                     /* Import stdlib.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */
#include "game.h"                                       /* Import game.h needed by this file. */
#include "report.h"                                     /* Import report.h needed by this file. */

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
    TleClaim claim = {1, TLE_ENTRY, 1, 1, 540, 600, 0, 0};

    /* Declare or initialize the local/shared value used by the following operations. */
    TleEvidence evidence = {1, TLE_ENTRY, 1, 1, 582, 582, 0, 0};
    TleGame game;                                       /* Read-only access to current game data in a tool context. */
    /* Metadata-only storage tests must not depend on unfinished production cases. */
    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseInfo pending_fixture = {
        /* Update the value or counter shown; later checks/drawing use the updated state. */
        .id=98, .title="Pending storage fixture", .focus="Test storage",

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        .status="Fixture", .content=NULL, .story=NULL
    };                                                  /* Close the preceding block. */

    /* Declare or initialize the local/shared value used by the following operations. */
    char error[100];

    /* Verify: entry inside claim window. */
    puts("\nC REFERENCE / Entry rules and boundaries");
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_SUPPORTS, "entry inside claim window");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    claim.negated = 1;

    /* Verify: entry contradicts denial. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "entry contradicts denial");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.person_id = 2;

    /* Verify: another person. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "another person");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.person_id = 1;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.location_id = 2;

    /* Verify: another location. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "another location");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.location_id = 1;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.start_minute = evidence.end_minute = 540;

    /* Verify: inclusive start boundary. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "inclusive start boundary");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.start_minute = evidence.end_minute = 600;

    /* Verify: inclusive end boundary. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "inclusive end boundary");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.start_minute = evidence.end_minute = 601;

    /* Verify: outside window is not proof of absence. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "outside window is not proof of absence");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.start_minute = 582; evidence.end_minute = 583;

    /* Verify: entry must be a point event. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "entry must be a point event");

    /* Verify: null claim. */
    check(tle_evaluate_link_reference(NULL, &evidence) == TLE_INSUFFICIENT, "null claim");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    claim.kind = evidence.kind = TLE_PRESENCE; claim.negated = 0;

    /* Verify: partial presence cannot prove a whole alibi. */
    puts("\nC REFERENCE / Presence rules");
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "partial presence cannot prove a whole alibi");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.start_minute = 530; evidence.end_minute = 610;

    /* Verify: whole-window presence. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_SUPPORTS, "whole-window presence");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    claim.negated = 1; evidence.start_minute = 582; evidence.end_minute = 583;

    /* Verify: overlap contradicts absence claim. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "overlap contradicts absence claim");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    claim.kind = evidence.kind = TLE_IDENTITY; claim.negated = 0;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    claim.expected_identity = 17; evidence.observed_identity = 17;

    /* Verify: matching visitor identity. */
    puts("\nC REFERENCE / Identity rules");
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_SUPPORTS, "matching visitor identity");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    evidence.observed_identity = 18;

    /* Verify: different visitor identity. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "different visitor identity");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    claim.negated = 1;

    /* Verify: negative identity claim. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_SUPPORTS, "negative identity claim");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    claim.negated = 3;

    /* Verify: invalid negation flag. */
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "invalid negation flag");

    /* Initialize a game when the pointer is valid; start with no active investigation. */
    tle_game_init(&game);

    /* Verify: initial state. */
    puts("\nGAME STATE / Case selection and links");
    check(game.screen == TLE_MENU && game.link_count == 0, "initial state");
    /* Verify: out-of-range case. */
    check(!tle_game_select_case(&game, 99), "out-of-range case");

    /* Verify: select second catalog case. */
    check(tle_game_select_case(&game, 1), "select second catalog case");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.active_case = &pending_fixture;

    /* Verify: add link. */
    check(tle_game_put_link(&game, (TleLink){1,1,TLE_CONTRADICTS}), "add link");

    /* Verify: revise same pair without duplication. */
    check(tle_game_put_link(&game, (TleLink){1,1,TLE_SUPPORTS}) &&
          game.link_count == 1 && game.links[0].interpretation == TLE_SUPPORTS,
          "revise same pair without duplication");

    /* Verify: second link. */
    check(tle_game_put_link(&game, (TleLink){2,2,TLE_INSUFFICIENT}), "second link");

    /* Verify: remove and compact links. */
    check(tle_game_remove_link(&game, 0) && game.links[0].claim_id == 2, "remove and compact links");

    /* Verify: reject invalid removal. */
    check(!tle_game_remove_link(&game, 8), "reject invalid removal");

    /* Verify: reject invalid IDs. */
    check(!tle_game_put_link(&game, (TleLink){0,1,TLE_SUPPORTS}), "reject invalid IDs");

    /* Select a catalog case and reset links, reveal state and report state for that investigation. */
    tle_game_select_case(&game, 2);

    /* Verify: case switch resets investigation. */
    check(game.link_count == 0 && !game.reveal_unlocked && !game.report_ready,
          "case switch resets investigation");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.active_case = &pending_fixture;
    {                                                   /* Open this block. */
        /* Declare or initialize the local/shared value used by the following operations. */
        int filled = 1;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (int i = 1; i <= TLE_MAX_LINKS; ++i) {
            /* Validate a link, revise an existing claim/evidence pair or append a new one, and invalidate the old report. */
            filled = tle_game_put_link(&game, (TleLink){i, i, TLE_SUPPORTS}) && filled;
        }                                               /* Close the preceding block. */

        /* Verify: fill link storage. */
        puts("\nGAME STATE / Capacity and unfinished reports");
        check(filled && game.link_count == TLE_MAX_LINKS, "fill link storage");
    }                                                   /* Close the preceding block. */

    /* Verify: capacity enforced. */
    check(!tle_game_put_link(&game, (TleLink){99,99,TLE_SUPPORTS}), "capacity enforced");

    /* Verify: revision at full capacity. */
    check(tle_game_put_link(&game, (TleLink){1,1,TLE_CONTRADICTS}), "revision at full capacity");

    /* Verify: unfinished report is rejected. */
    check(!tle_report_save(&game, NULL, error, sizeof(error)) && strlen(error)>0,
          "unfinished report is rejected");

    /* Print a test result or diagnostic. */
    printf("\n%d failure(s). C reference/state checks only.\n", failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}                                                       /* End main(). */
