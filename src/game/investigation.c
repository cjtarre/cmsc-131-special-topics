/* Resolve visible record IDs, call real NASM, unlock the reveal and assess the selected suspect and final argument. */
#include "game.h"                                       /* Import game.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */


/* tle_game_evaluate_link()
 * Resolve the selected visible records, call both NASM routines and fill the evaluation output only with valid results.
 */
/* Function signature: the types show what enters and what this function returns. */
TleActionStatus tle_game_evaluate_link(const TleGame *game, TleLink link,
                                      TleEvaluatedLink *evaluation)
{                                                       /* Open this block. */
    const TleClaimCard *claim;                          /* The selected claim/statement data used by this operation. */
    const TleEvidenceCard *evidence;                    /* The selected evidence data used by this operation. */
    int32_t computed;                                   /* Classification returned by the evaluator. */

    /* Raw result of the interpretation-match call; validate it before treating it as a Boolean. */
    int32_t matches;

    /* Check that the required context/data is present before using it. */
    if (evaluation == NULL) {
        return TLE_ACTION_INVALID;                      /* Reject the action rather than continue with invalid data. */
    }                                                   /* Close the preceding block. */
    memset(evaluation, 0, sizeof(*evaluation));         /* Initialize the selected memory bytes. */

    /* Copy the chosen pair and interpretation into the output before evaluating it. */
    evaluation->selection = link;

    /* Initialize the output classification to Pending so errors cannot leave a stale result. */
    evaluation->computed = TLE_PENDING;

    /* Initialize interpretation correctness to Pending until the match routine succeeds. */
    evaluation->interpretation_correct = TLE_PENDING;

    /* Check that the required context/data is present before using it. */
    if (game == NULL || game->active_case == NULL ||
        link.interpretation < TLE_SUPPORTS || link.interpretation > TLE_INSUFFICIENT) {
        return TLE_ACTION_INVALID;                      /* Reject the action rather than continue with invalid data. */
    }                                                   /* Close the preceding block. */

    /* Look up a claim and hide reveal-only claims before the reveal. */
    claim = tle_case_claim(game->active_case, link.claim_id, game->reveal_unlocked);

    /* Look up evidence and hide reveal-only evidence before the reveal. */
    evidence = tle_case_evidence(game->active_case, link.evidence_id, game->reveal_unlocked);

    /* Check the required handle/pointer/state before taking this branch. */
    if (claim == NULL || evidence == NULL) {
        return TLE_ACTION_INVALID;                      /* Reject the action rather than continue with invalid data. */
    }                                                   /* Close the preceding block. */

    /* Declare/call the 32-bit NASM evaluator at the production C boundary. */
    computed = tle_evaluate_link_asm(&claim->record, &evidence->record);

    /* Handle Pending separately; an unfinished evaluator is not a correct answer. */
    if (computed == TLE_PENDING) {
        /* Report unfinished evaluation without treating it as success. */
        return TLE_ACTION_PENDING;
    }                                                   /* Close the preceding block. */

    /* Reject a computed classification outside the shared Supports..Insufficient range. */
    if (computed < TLE_SUPPORTS || computed > TLE_INSUFFICIENT) {
        return TLE_ACTION_INVALID;                      /* Reject the action rather than continue with invalid data. */
    }                                                   /* Close the preceding block. */

    /* Declare/call the NASM classification-match routine at the production C boundary. */
    matches = tle_interpretation_matches_asm(computed, link.interpretation);

    /* Handle Pending separately; an unfinished evaluator is not a correct answer. */
    if (matches == TLE_PENDING) {
        /* Report unfinished evaluation without treating it as success. */
        return TLE_ACTION_PENDING;
    }                                                   /* Close the preceding block. */

    /* Require the match routine to return a valid Boolean rather than an unexpected value. */
    if (matches != 0 && matches != 1) {
        return TLE_ACTION_INVALID;                      /* Reject the action rather than continue with invalid data. */
    }                                                   /* Close the preceding block. */

    /* Copy the checked NASM classification into the evaluation output. */
    evaluation->computed = computed;

    /* Copy the validated interpretation-match Boolean into the output. */
    evaluation->interpretation_correct = matches;
    /* Report a valid completed action; this is not itself a culprit verdict. */
    return TLE_ACTION_OK;
}                                                       /* End tle_game_evaluate_link(). */



/* same_pair()
 * Compare claim ID, evidence ID and interpretation against one authored required finding.
 */
/* Function signature: the types show what enters and what this function returns. */
static int same_pair(TleLink link, TleRequiredLink required)
{                                                       /* Open this block. */
    /* Return true only when the claim ID, evidence ID and interpretation all match. */
    return link.claim_id == required.claim_id &&

           /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
           link.evidence_id == required.evidence_id &&

           /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
           link.interpretation == required.interpretation;
}                                                       /* End same_pair(). */


/* tle_game_try_reveal()
 * Find every required opening finding and confirm its NASM interpretation before unlocking the expanded case.
 */
/* Function signature: the types show what enters and what this function returns. */
TleActionStatus tle_game_try_reveal(TleGame *game)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    const TleReveal *reveal;

    /* Check that the required context/data is present before using it. */
    if (game == NULL || game->active_case == NULL) {
        return TLE_ACTION_INVALID;                      /* Reject the action rather than continue with invalid data. */
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch. */
    if (game->active_case->content == NULL) {
        /* Report unfinished evaluation without treating it as success. */
        return TLE_ACTION_PENDING;
    }                                                   /* Close the preceding block. */
    /* Use the reveal state to decide whether this path is available. */
    if (game->reveal_unlocked) {
        /* Report a valid completed action; this is not itself a culprit verdict. */
        return TLE_ACTION_OK;
    }                                                   /* Close the preceding block. */

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    reveal = game->active_case->content->reveal;

    /* Use the reveal state to decide whether this path is available. */
    if (reveal == NULL) {
        return TLE_ACTION_INVALID;                      /* Reject the action rather than continue with invalid data. */
    }                                                   /* Close the preceding block. */

    /* Walk each authored finding required by this reveal or accepted argument. */
    for (size_t i = 0; i < reveal->required_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        int found = 0;

        /* Walk the saved findings currently in use. */
        for (size_t j = 0; j < game->link_count; ++j) {
            /* Declare or initialize the local/shared value used by the following operations. */
            TleEvaluatedLink evaluation;

            /* Declare or initialize the local/shared value used by the following operations. */
            TleActionStatus status;

            /* Use the reveal state to decide whether this path is available. */
            if (!same_pair(game->links[j], reveal->required_links[i])) {
                continue;                               /* Skip the rest of this iteration and examine the next item. */
            }                                           /* Close the preceding block. */

            /* Resolve the selected visible records, call both NASM routines and fill
             * the evaluation output only with valid results.
             */
            status = tle_game_evaluate_link(game, game->links[j], &evaluation);

            /* Choose this branch according to the condition shown below. */
            if (status != TLE_ACTION_OK) {
                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return status;
            }                                           /* Close the preceding block. */

            /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
            found = evaluation.interpretation_correct == 1;
            break;                                      /* Leave this switch/loop so execution continues after it. */
        }                                               /* Close the preceding block. */
        if (!found) {                                   /* Choose this branch according to the condition shown below. */
            return TLE_ACTION_INVALID;                  /* Reject the action rather than continue with invalid data. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->reveal_unlocked = 1;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->report_ready = 0;
    /* Report a valid completed action; this is not itself a culprit verdict. */
    return TLE_ACTION_OK;
}                                                       /* End tle_game_try_reveal(). */


/* tle_game_submit_accusation()
 * Validate distinct selected links, evaluate them through NASM, and save a report based on the culprit and accepted argument.
 */
/* Function signature: the types show what enters and what this function returns. */
TleActionStatus tle_game_submit_accusation(TleGame *game, int32_t suspect_id,
                                          const size_t *link_indices, size_t count)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    TleReportSnapshot report = {0};

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseContent *content;

    /* Declare or initialize the local/shared value used by the following operations. */
    int all_correct = 1;

    /* Declare or initialize the local/shared value used by the following operations. */
    int complete_argument = 0;

    /* Check that the required context/data is present before using it. Look up
     * a suspect by ID; return NULL if the case or ID is unavailable.
     */
    if (game == NULL || game->active_case == NULL || link_indices == NULL ||
        count < TLE_MIN_ARGUMENT_LINKS || count > TLE_MAX_ARGUMENT_LINKS ||
        tle_case_suspect(game->active_case, suspect_id) == NULL) {
        return TLE_ACTION_INVALID;                      /* Reject the action rather than continue with invalid data. */
    }                                                   /* Close the preceding block. */

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    content = game->active_case->content;

    /* Check the required handle/pointer/state before taking this branch. */
    if (content == NULL) {
        /* Report unfinished evaluation without treating it as success. */
        return TLE_ACTION_PENDING;
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < count; ++i) {
        /* Choose this branch according to the condition shown below. */
        if (link_indices[i] >= game->link_count) {
            return TLE_ACTION_INVALID;                  /* Reject the action rather than continue with invalid data. */
        }                                               /* Close the preceding block. */

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t j = 0; j < i; ++j) {
            /* Choose this branch according to the condition shown below. */
            if (link_indices[i] == link_indices[j]) {
                /* Reject the action rather than continue with invalid data. */
                return TLE_ACTION_INVALID;
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < count; ++i) {
        /* Resolve the selected visible records, call both NASM routines and fill the evaluation output only with valid results. */
        TleActionStatus status = tle_game_evaluate_link(game, game->links[link_indices[i]], &report.selected[i]);

        if (status != TLE_ACTION_OK) {                  /* Choose this branch according to the condition shown below. */
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return status;
        }                                               /* Close the preceding block. */

        /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
        all_correct = all_correct && report.selected[i].interpretation_correct == 1;
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < content->argument_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleArgumentSet *argument = &content->accepted_arguments[i];

        /* Declare or initialize the local/shared value used by the following operations. */
        size_t found = 0;

        /* Walk each authored finding required by this reveal or accepted argument. */
        for (size_t j = 0; j < argument->required_count; ++j) {
            /* Repeat the body for the range shown, keeping its index inside the stated bound. */
            for (size_t k = 0; k < count; ++k) {
                /* Choose this branch according to the condition shown below. */
                if (same_pair(report.selected[k].selection, argument->required_links[j])) {
                    /* Update the value or counter shown; later checks/drawing use the updated state. */
                    ++found;
                    break;                              /* Leave this switch/loop so execution continues after it. */
                }                                       /* Close the preceding block. */
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */

        /* Choose this branch according to the condition shown below. */
        if (found == argument->required_count) {
            /* Update the value or counter shown; later checks/drawing use the updated state. */
            complete_argument = 1;
            break;                                      /* Leave this switch/loop so execution continues after it. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    report.case_info = game->active_case;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    report.accused_id = suspect_id;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    report.selected_count = count;

    /* Check identifiers or bounds before using the selected item. */
    if (suspect_id != content->culprit_id) {
        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        report.outcome = TLE_INCORRECT_SUSPECT;
    /* Finish this block/table entry and continue with the surrounding operation. */
    } else {
        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        report.outcome = all_correct && complete_argument ? TLE_CORRECT_STRONG : TLE_CORRECT_WEAK;
    }                                                   /* Close the preceding block. */

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->report = report;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->accused_id = suspect_id;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->report_ready = 1;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->screen = TLE_REPORT;
    /* Report a valid completed action; this is not itself a culprit verdict. */
    return TLE_ACTION_OK;
}                                                       /* End tle_game_submit_accusation(). */
