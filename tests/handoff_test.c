#include <stdio.h>
#include <string.h>
#include "game.h"
#include "report.h"
#include "fixtures/sample_case.h"

static int failures;
static void check(int condition, const char *name)
{
    printf("%s %s\n", condition ? "PASS" : "FAIL", name);
    if (!condition) { ++failures; }
}

int main(void)
{
    char error[200];
    char text[8] = "old";
    TleCaseInfo changed = tle_sample_case;
    const TleCaseInfo pending_fixture = {
        .id=98, .title="Pending case fixture", .focus="Test readiness",
        .status="Fixture", .content=NULL, .story=NULL
    };
    TleCaseContent content = *changed.content;
    TleGame game;
    TleGame before;
    TleEvaluatedLink evaluated;
    TleEvidenceCard evidence[2];
    TleReveal reveal = *content.reveal;
    TleRequiredLink reveal_link = {101, 202, TLE_INSUFFICIENT};
    TleRequiredLink duplicates[] = {{101,201,TLE_CONTRADICTS}, {101,201,TLE_CONTRADICTS}};
    TleArgumentSet argument = {duplicates, 2};
    size_t selected[] = {0, 1};
    size_t repeated[] = {0, 0};

    check(tle_case_validate(&tle_sample_case, error, sizeof(error)) == TLE_CASE_READY,
          "complete sample case validates");
    check(tle_case_validate(&pending_fixture, error, sizeof(error)) == TLE_CASE_PENDING,
          "metadata-only fixture stays pending");
    check(tle_case_validate(NULL, NULL, 0) == TLE_CASE_INVALID, "null case");
    check(tle_case_suspect(&tle_sample_case, 2) != NULL, "suspect lookup");
    check(tle_case_claim(&tle_sample_case, 999, 0) == NULL, "unknown claim");
    check(tle_case_evidence(&tle_sample_case, 202, 0) == NULL, "hidden evidence stays hidden");
    check(tle_case_evidence(&tle_sample_case, 202, 1) != NULL, "reveal makes evidence available");
    check(tle_case_evidence(NULL, 201, 0) == NULL, "lookup with null case");
    changed.content = &content;
    content.culprit_id = 99;
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reject unknown culprit");
    content = *tle_sample_case.content;
    memcpy(evidence, content.evidence, sizeof(evidence));
    evidence[1].record.id = evidence[0].record.id;
    content.evidence = evidence;
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reject duplicate evidence IDs");
    content = *tle_sample_case.content;
    reveal.required_links = &reveal_link;
    content.reveal = &reveal;
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reveal cannot depend on its own hidden clue");
    content = *tle_sample_case.content;
    content.accepted_arguments = &argument;
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reject duplicate required links");
    content = *tle_sample_case.content;
    memcpy(evidence, content.evidence, sizeof(evidence));
    evidence[0].record.end_minute = 1500;
    content.evidence = evidence;
    check(tle_case_validate(&changed, error, sizeof(error)) == TLE_CASE_INVALID,
          "reject invalid time");

    tle_game_init(&game);
    game.active_case = &tle_sample_case;
    game.screen = TLE_INVESTIGATION;
    check(tle_game_evaluate_link(&game, (TleLink){101,201,TLE_CONTRADICTS}, &evaluated) == TLE_ACTION_PENDING &&
          evaluated.computed == TLE_PENDING && evaluated.interpretation_correct == TLE_PENDING,
          "pending NASM result cannot be mistaken for correctness");
    check(tle_game_evaluate_link(&game, (TleLink){102,202,TLE_SUPPORTS}, &evaluated) == TLE_ACTION_INVALID,
          "evaluation rejects hidden evidence");
    check(tle_game_evaluate_link(&game, (TleLink){101,201,99}, &evaluated) == TLE_ACTION_INVALID,
          "evaluation rejects invalid interpretation");
    check(tle_game_evaluate_link(&game, (TleLink){101,201,TLE_SUPPORTS}, NULL) == TLE_ACTION_INVALID,
          "evaluation requires an output");
    tle_game_put_link(&game, (TleLink){101,201,TLE_CONTRADICTS});
    tle_game_put_link(&game, (TleLink){102,201,TLE_INSUFFICIENT});
    before = game;
    check(tle_game_try_reveal(&game) == TLE_ACTION_PENDING && memcmp(&game,&before,sizeof(game)) == 0,
          "pending engine leaves reveal state unchanged");
    check(tle_game_submit_accusation(&game,1,repeated,2) == TLE_ACTION_INVALID,
          "accusation rejects selecting the same link twice");
    check(tle_game_submit_accusation(&game,99,selected,2) == TLE_ACTION_INVALID,
          "accusation rejects unknown suspect");
    check(tle_game_submit_accusation(&game,1,selected,1) == TLE_ACTION_INVALID,
          "accusation requires at least two links");
    check(tle_game_submit_accusation(&game,1,selected,2) == TLE_ACTION_PENDING &&
          !game.report_ready && memcmp(&game,&before,sizeof(game)) == 0,
          "pending engine never fabricates a report");
    game.report_ready = 1;
    tle_game_put_link(&game, (TleLink){101,201,TLE_SUPPORTS});
    check(!game.report_ready, "link revision invalidates old report");
    game.report_ready = 1;
    tle_game_remove_link(&game,0);
    check(!game.report_ready, "link removal invalidates old report");
    check(tle_report_format(&game.report,text,sizeof(text)) == -1 && text[0] == '\0',
          "invalid snapshot clears stale display text");
    printf("\n%d failure(s). Host tests use pending-only ASM linker stubs.\n",failures);
    return failures ? 1 : 0;
}
