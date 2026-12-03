#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "report.h"

static int failures;
static void check(int condition, const char *name)
{
    printf("%s %s\n", condition ? "PASS" : "FAIL", name);
    if (!condition) { ++failures; }
}

int main(void)
{
    TleClaim claim = {1, TLE_ENTRY, 1, 1, 540, 600, 0, 0};
    TleEvidence evidence = {1, TLE_ENTRY, 1, 1, 582, 582, 0, 0};
    TleGame game;
    /* Metadata-only storage tests must not depend on unfinished production cases. */
    const TleCaseInfo pending_fixture = {
        .id=98, .title="Pending storage fixture", .focus="Test storage",
        .status="Fixture", .content=NULL, .story=NULL
    };
    char error[100];
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_SUPPORTS, "entry inside claim window");
    claim.negated = 1;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "entry contradicts denial");
    evidence.person_id = 2;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "another person");
    evidence.person_id = 1;
    evidence.location_id = 2;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "another location");
    evidence.location_id = 1;
    evidence.start_minute = evidence.end_minute = 540;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "inclusive start boundary");
    evidence.start_minute = evidence.end_minute = 600;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "inclusive end boundary");
    evidence.start_minute = evidence.end_minute = 601;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "outside window is not proof of absence");
    evidence.start_minute = 582; evidence.end_minute = 583;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "entry must be a point event");
    check(tle_evaluate_link_reference(NULL, &evidence) == TLE_INSUFFICIENT, "null claim");
    claim.kind = evidence.kind = TLE_PRESENCE; claim.negated = 0;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "partial presence cannot prove a whole alibi");
    evidence.start_minute = 530; evidence.end_minute = 610;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_SUPPORTS, "whole-window presence");
    claim.negated = 1; evidence.start_minute = 582; evidence.end_minute = 583;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "overlap contradicts absence claim");
    claim.kind = evidence.kind = TLE_IDENTITY; claim.negated = 0;
    claim.expected_identity = 17; evidence.observed_identity = 17;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_SUPPORTS, "matching visitor identity");
    evidence.observed_identity = 18;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_CONTRADICTS, "different visitor identity");
    claim.negated = 1;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_SUPPORTS, "negative identity claim");
    claim.negated = 3;
    check(tle_evaluate_link_reference(&claim, &evidence) == TLE_INSUFFICIENT, "invalid negation flag");
    tle_game_init(&game);
    check(game.screen == TLE_MENU && game.link_count == 0, "initial state");
    check(!tle_game_select_case(&game, 99), "out-of-range case");
    check(tle_game_select_case(&game, 1), "select second catalog case");
    game.active_case = &pending_fixture;
    check(tle_game_put_link(&game, (TleLink){1,1,TLE_CONTRADICTS}), "add link");
    check(tle_game_put_link(&game, (TleLink){1,1,TLE_SUPPORTS}) &&
          game.link_count == 1 && game.links[0].interpretation == TLE_SUPPORTS,
          "revise same pair without duplication");
    check(tle_game_put_link(&game, (TleLink){2,2,TLE_INSUFFICIENT}), "second link");
    check(tle_game_remove_link(&game, 0) && game.links[0].claim_id == 2, "remove and compact links");
    check(!tle_game_remove_link(&game, 8), "reject invalid removal");
    check(!tle_game_put_link(&game, (TleLink){0,1,TLE_SUPPORTS}), "reject invalid IDs");
    tle_game_select_case(&game, 2);
    check(game.link_count == 0 && !game.reveal_unlocked && !game.report_ready,
          "case switch resets investigation");
    game.active_case = &pending_fixture;
    {
        int filled = 1;
        for (int i = 1; i <= TLE_MAX_LINKS; ++i) {
            filled = tle_game_put_link(&game, (TleLink){i, i, TLE_SUPPORTS}) && filled;
        }
        check(filled && game.link_count == TLE_MAX_LINKS, "fill link storage");
    }
    check(!tle_game_put_link(&game, (TleLink){99,99,TLE_SUPPORTS}), "capacity enforced");
    check(tle_game_put_link(&game, (TleLink){1,1,TLE_CONTRADICTS}), "revision at full capacity");
    check(!tle_report_save(&game, NULL, error, sizeof(error)) && strlen(error)>0,
          "unfinished report is rejected");
    printf("\n%d failure(s). C reference/state checks only.\n", failures);
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
