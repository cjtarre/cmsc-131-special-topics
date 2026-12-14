/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Runs with the C test adapter on a host, or the real NASM object on Windows. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */
#include "game.h"                                       /* Import game.h needed by this file. */
#include "report.h"                                     /* Import report.h needed by this file. */

/* Declare or initialize the local/shared value used by the following operations. */
static int failures;

/* Declare or initialize the local/shared value used by the following operations. */
static const char *case_title;

/* Test assertion helper: print PASS/FAIL and count failures without changing production rules. */
#define CHECK(ok,label) do { int passed=(ok); printf("%s %s: %s\n",passed?"PASS":"FAIL",case_title,label); if(!passed)failures++; } while(0)

/* check_case()
 * Exercise check case and record whether the expected behavior holds.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check_case(size_t index)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    TleGame g;

    /* Declare or initialize the local/shared value used by the following operations. */
    char error[200],text[16384];

    /* Return one catalog entry, or NULL when the index is outside the list. */
    const TleCaseInfo *info=tle_case_at(index);

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    case_title=info->title;

    /* Verify: complete case data validates. */
    puts("\nCASE STORY / Case validation");
    CHECK(tle_case_validate(info,error,sizeof(error))==TLE_CASE_READY,"complete case data validates");

    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if(!info->content)return;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseContent *c=info->content;

    /* Verify: three findings and a final response are supplied. */
    CHECK(c->ending && c->ending->beat_count==3,"three findings and a final response are supplied");

    /* Initialize a game when the pointer is valid; start with no active
     * investigation. Select a catalog case and reset links, reveal state and report state
     * for that investigation.
     */
    tle_game_init(&g);puts("\nCASE STORY / Opening and reveal");
    CHECK(tle_game_select_case(&g,index),"start a fresh investigation");

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleRequiredLink *unlock=&c->reveal->required_links[0];

    /* Declare or initialize the local/shared value used by the following operations. */
    TleLink opening={unlock->claim_id,unlock->evidence_id,unlock->interpretation};

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleRequiredLink *required=c->accepted_arguments[0].required_links;

    /* Verify: hidden final evidence cannot be filed early. */
    CHECK(!tle_game_put_link(&g,(TleLink){required[0].claim_id,required[0].evidence_id,required[0].interpretation}),"hidden final evidence cannot be filed early");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    opening.interpretation=(opening.interpretation+1)%3;

    /* Verify: record an initial theory. */
    CHECK(tle_game_put_link(&g,opening),"record an initial theory");

    /* Verify: incorrect opening interpretation leaves the reveal locked. */
    CHECK(tle_game_try_reveal(&g)==TLE_ACTION_INVALID && !g.reveal_unlocked,
          "incorrect opening interpretation leaves the reveal locked");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    opening.interpretation=unlock->interpretation;

    /* Verify: correct opening finding unlocks the expanded file. */
    CHECK(tle_game_put_link(&g,opening) && tle_game_try_reveal(&g)==TLE_ACTION_OK && g.reveal_unlocked,
          "correct opening finding unlocks the expanded file");

    if(info==&tle_final_bow){                           /* Choose this branch according to the condition shown below. */
        /* Declare or initialize the local/shared value used by the following operations. */
        TleEvaluatedLink result;

        /* Verify: early booth sighting cannot establish a later alibi. */
        CHECK(tle_game_evaluate_link(&g,(TleLink){302,402,TLE_INSUFFICIENT},&result)==TLE_ACTION_OK && result.computed==TLE_INSUFFICIENT,
              "early booth sighting cannot establish a later alibi");

        /* Verify: automatic cue cannot identify someone at the booth. */
        CHECK(tle_game_evaluate_link(&g,(TleLink){302,405,TLE_INSUFFICIENT},&result)==TLE_ACTION_OK && result.computed==TLE_INSUFFICIENT,
              "automatic cue cannot identify someone at the booth");

        /* Verify: voucher approval contradicts its denial without proving the assault. */
        CHECK(tle_game_evaluate_link(&g,(TleLink){306,406,TLE_CONTRADICTS},&result)==TLE_ACTION_OK && result.computed==TLE_CONTRADICTS,
              "voucher approval contradicts its denial without proving the assault");
    }                                                   /* Close the preceding block. */

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t chosen[TLE_MAX_ARGUMENT_LINKS];

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleArgumentSet *arg=&c->accepted_arguments[0];

    /* Walk each authored finding required by this reveal or accepted argument. */
    for(size_t i=0;i<arg->required_count;i++){
        /* Declare or initialize the local/shared value used by the following operations. */
        TleLink link={required[i].claim_id,required[i].evidence_id,required[i].interpretation};

        /* Declare or initialize the local/shared value used by the following operations. */
        TleEvaluatedLink result;

        /* Verify: accepted finding matches the evidence checker. */
        CHECK(tle_game_evaluate_link(&g,link,&result)==TLE_ACTION_OK && result.computed==link.interpretation && result.interpretation_correct,
              "accepted finding matches the evidence checker");

        /* Validate a link, revise an existing claim/evidence pair or append a new one, and invalidate the old report. */
        chosen[i]=g.link_count;CHECK(tle_game_put_link(&g,link),"file an accepted finding");
    }                                                   /* Close the preceding block. */

    /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
    int32_t wrong=c->suspects[0].id==c->culprit_id?c->suspects[1].id:c->suspects[0].id;

    /* Verify: incorrect suspect leaves the case open. */
    puts("\nCASE STORY / Accusation and ending");
    CHECK(tle_game_submit_accusation(&g,wrong,chosen,arg->required_count)==TLE_ACTION_OK && g.report.outcome==TLE_INCORRECT_SUSPECT,
          "incorrect suspect leaves the case open");

    /* Verify: open report withholds the solution and final response. */
    CHECK(tle_report_format(&g.report,text,sizeof(text))>0 && !strstr(text,c->solution) &&
          !strstr(text,c->ending->response),"open report withholds the solution and final response");

    /* Verify: missing required finding leaves a weak argument. */
    CHECK(tle_game_submit_accusation(&g,c->culprit_id,chosen,arg->required_count-1)==TLE_ACTION_OK && g.report.outcome==TLE_CORRECT_WEAK,
          "missing required finding leaves a weak argument");

    /* Verify: complete argument unlocks the successful ending. */
    CHECK(tle_game_submit_accusation(&g,c->culprit_id,chosen,arg->required_count)==TLE_ACTION_OK && g.report.outcome==TLE_CORRECT_STRONG,
          "complete argument unlocks the successful ending");

    /* Verify: accepted report preserves the explanation and closing response. */
    CHECK(tle_report_format(&g.report,text,sizeof(text))>0 && strstr(text,c->solution) &&
          strstr(text,c->ending->response),"accepted report preserves the explanation and closing response");

    /* Declare or initialize the local/shared value used by the following operations. */
    TleLink changed=g.links[chosen[0]];changed.interpretation=(changed.interpretation+1)%3;

    /* Verify: revising evidence invalidates the previous ending report. */
    CHECK(tle_game_put_link(&g,changed) && !g.report_ready,"revising evidence invalidates the previous ending report");

    /* Verify: a wrong interpretation cannot close the file. */
    CHECK(tle_game_submit_accusation(&g,c->culprit_id,chosen,arg->required_count)==TLE_ACTION_OK && g.report.outcome==TLE_CORRECT_WEAK,
          "a wrong interpretation cannot close the file");
}                                                       /* End check_case(). */

/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<tle_case_count();i++)check_case(i);

/* Compile this block only when the named platform/feature macro is defined. */
#ifdef TLE_CASE_FLOW_ASM

    /* Print a test result or diagnostic. */
    printf("%d failure(s). Three-case flow with production NASM.\n",failures);
#else                                                   /* Use the alternate compile-time implementation. */

    /* Print a test result or diagnostic. */
    printf("%d failure(s). Three-case flow with the C test adapter.\n",failures);
#endif                                                  /* End this compile-time branch or include guard. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures?1:0;
}                                                       /* End main(). */
