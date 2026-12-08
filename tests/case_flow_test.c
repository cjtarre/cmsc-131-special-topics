/* Runs with the C test adapter on a host, or the real NASM object on Windows. */
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "report.h"
static int failures;
static const char *case_title;
#define CHECK(ok,label) do { int passed=(ok); printf("%s %s: %s\n",passed?"PASS":"FAIL",case_title,label); if(!passed)failures++; } while(0)
static void check_case(size_t index)
{
    TleGame g;
    char error[200],text[16384];
    const TleCaseInfo *info=tle_case_at(index);
    case_title=info->title;
    CHECK(tle_case_validate(info,error,sizeof(error))==TLE_CASE_READY,"complete case data validates");
    if(!info->content)return;
    const TleCaseContent *c=info->content;
    CHECK(c->ending && c->ending->beat_count==3,"three findings and a final response are supplied");
    tle_game_init(&g);CHECK(tle_game_select_case(&g,index),"start a fresh investigation");
    const TleRequiredLink *unlock=&c->reveal->required_links[0];
    TleLink opening={unlock->claim_id,unlock->evidence_id,unlock->interpretation};
    const TleRequiredLink *required=c->accepted_arguments[0].required_links;
    CHECK(!tle_game_put_link(&g,(TleLink){required[0].claim_id,required[0].evidence_id,required[0].interpretation}),"hidden final evidence cannot be filed early");
    opening.interpretation=(opening.interpretation+1)%3;
    CHECK(tle_game_put_link(&g,opening),"record an initial theory");
    CHECK(tle_game_try_reveal(&g)==TLE_ACTION_INVALID && !g.reveal_unlocked,
          "incorrect opening interpretation leaves the reveal locked");
    opening.interpretation=unlock->interpretation;
    CHECK(tle_game_put_link(&g,opening) && tle_game_try_reveal(&g)==TLE_ACTION_OK && g.reveal_unlocked,
          "correct opening finding unlocks the expanded file");
    if(info==&tle_final_bow){
        TleEvaluatedLink result;
        CHECK(tle_game_evaluate_link(&g,(TleLink){302,402,TLE_INSUFFICIENT},&result)==TLE_ACTION_OK && result.computed==TLE_INSUFFICIENT,
              "early booth sighting cannot establish a later alibi");
        CHECK(tle_game_evaluate_link(&g,(TleLink){302,405,TLE_INSUFFICIENT},&result)==TLE_ACTION_OK && result.computed==TLE_INSUFFICIENT,
              "automatic cue cannot identify someone at the booth");
        CHECK(tle_game_evaluate_link(&g,(TleLink){306,406,TLE_CONTRADICTS},&result)==TLE_ACTION_OK && result.computed==TLE_CONTRADICTS,
              "voucher approval contradicts its denial without proving the assault");
    }
    size_t chosen[TLE_MAX_ARGUMENT_LINKS];
    const TleArgumentSet *arg=&c->accepted_arguments[0];
    for(size_t i=0;i<arg->required_count;i++){
        TleLink link={required[i].claim_id,required[i].evidence_id,required[i].interpretation};
        TleEvaluatedLink result;
        CHECK(tle_game_evaluate_link(&g,link,&result)==TLE_ACTION_OK && result.computed==link.interpretation && result.interpretation_correct,
              "accepted finding matches the evidence checker");
        chosen[i]=g.link_count;CHECK(tle_game_put_link(&g,link),"file an accepted finding");
    }
    int32_t wrong=c->suspects[0].id==c->culprit_id?c->suspects[1].id:c->suspects[0].id;
    CHECK(tle_game_submit_accusation(&g,wrong,chosen,arg->required_count)==TLE_ACTION_OK && g.report.outcome==TLE_INCORRECT_SUSPECT,
          "incorrect suspect leaves the case open");
    CHECK(tle_report_format(&g.report,text,sizeof(text))>0 && !strstr(text,c->solution) &&
          !strstr(text,c->ending->response),"open report withholds the solution and final response");
    CHECK(tle_game_submit_accusation(&g,c->culprit_id,chosen,arg->required_count-1)==TLE_ACTION_OK && g.report.outcome==TLE_CORRECT_WEAK,
          "missing required finding leaves a weak argument");
    CHECK(tle_game_submit_accusation(&g,c->culprit_id,chosen,arg->required_count)==TLE_ACTION_OK && g.report.outcome==TLE_CORRECT_STRONG,
          "complete argument unlocks the successful ending");
    CHECK(tle_report_format(&g.report,text,sizeof(text))>0 && strstr(text,c->solution) &&
          strstr(text,c->ending->response),"accepted report preserves the explanation and closing response");
    TleLink changed=g.links[chosen[0]];changed.interpretation=(changed.interpretation+1)%3;
    CHECK(tle_game_put_link(&g,changed) && !g.report_ready,"revising evidence invalidates the previous ending report");
    CHECK(tle_game_submit_accusation(&g,c->culprit_id,chosen,arg->required_count)==TLE_ACTION_OK && g.report.outcome==TLE_CORRECT_WEAK,
          "a wrong interpretation cannot close the file");
}
int main(void)
{
    for(size_t i=0;i<tle_case_count();i++)check_case(i);
#ifdef TLE_CASE_FLOW_ASM
    printf("%d failure(s). Three-case flow with production NASM.\n",failures);
#else
    printf("%d failure(s). Three-case flow with the C test adapter.\n",failures);
#endif
    return failures?1:0;
}
