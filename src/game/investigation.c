#include "game.h"
#include <string.h>

TleActionStatus tle_game_evaluate_link(const TleGame *game, TleLink link,
                                      TleEvaluatedLink *evaluation)
{
    const TleClaimCard *claim;
    const TleEvidenceCard *evidence;
    int32_t computed;
    int32_t matches;
    if (evaluation == NULL) {
        return TLE_ACTION_INVALID;
    }
    memset(evaluation, 0, sizeof(*evaluation));
    evaluation->selection = link;
    evaluation->computed = TLE_PENDING;
    evaluation->interpretation_correct = TLE_PENDING;
    if (game == NULL || game->active_case == NULL ||
        link.interpretation < TLE_SUPPORTS || link.interpretation > TLE_INSUFFICIENT) {
        return TLE_ACTION_INVALID;
    }
    claim = tle_case_claim(game->active_case, link.claim_id, game->reveal_unlocked);
    evidence = tle_case_evidence(game->active_case, link.evidence_id, game->reveal_unlocked);
    if (claim == NULL || evidence == NULL) {
        return TLE_ACTION_INVALID;
    }
    computed = tle_evaluate_link_asm(&claim->record, &evidence->record);
    if (computed == TLE_PENDING) {
        return TLE_ACTION_PENDING;
    }
    if (computed < TLE_SUPPORTS || computed > TLE_INSUFFICIENT) {
        return TLE_ACTION_INVALID;
    }
    matches = tle_interpretation_matches_asm(computed, link.interpretation);
    if (matches == TLE_PENDING) {
        return TLE_ACTION_PENDING;
    }
    if (matches != 0 && matches != 1) {
        return TLE_ACTION_INVALID;
    }
    evaluation->computed = computed;
    evaluation->interpretation_correct = matches;
    return TLE_ACTION_OK;
}


static int same_pair(TleLink link, TleRequiredLink required)
{
    return link.claim_id == required.claim_id &&
           link.evidence_id == required.evidence_id &&
           link.interpretation == required.interpretation;
}

TleActionStatus tle_game_try_reveal(TleGame *game)
{
    const TleReveal *reveal;
    if (game == NULL || game->active_case == NULL) {
        return TLE_ACTION_INVALID;
    }
    if (game->active_case->content == NULL) {
        return TLE_ACTION_PENDING;
    }
    if (game->reveal_unlocked) {
        return TLE_ACTION_OK;
    }
    reveal = game->active_case->content->reveal;
    if (reveal == NULL) {
        return TLE_ACTION_INVALID;
    }
    for (size_t i = 0; i < reveal->required_count; ++i) {
        int found = 0;
        for (size_t j = 0; j < game->link_count; ++j) {
            TleEvaluatedLink evaluation;
            TleActionStatus status;
            if (!same_pair(game->links[j], reveal->required_links[i])) {
                continue;
            }
            status = tle_game_evaluate_link(game, game->links[j], &evaluation);
            if (status != TLE_ACTION_OK) {
                return status;
            }
            found = evaluation.interpretation_correct == 1;
            break;
        }
        if (!found) {
            return TLE_ACTION_INVALID;
        }
    }
    game->reveal_unlocked = 1;
    game->report_ready = 0;
    return TLE_ACTION_OK;
}

TleActionStatus tle_game_submit_accusation(TleGame *game, int32_t suspect_id,
                                          const size_t *link_indices, size_t count)
{
    TleReportSnapshot report = {0};
    const TleCaseContent *content;
    int all_correct = 1;
    int complete_argument = 0;
    if (game == NULL || game->active_case == NULL || link_indices == NULL ||
        count < TLE_MIN_ARGUMENT_LINKS || count > TLE_MAX_ARGUMENT_LINKS ||
        tle_case_suspect(game->active_case, suspect_id) == NULL) {
        return TLE_ACTION_INVALID;
    }
    content = game->active_case->content;
    if (content == NULL) {
        return TLE_ACTION_PENDING;
    }
    for (size_t i = 0; i < count; ++i) {
        if (link_indices[i] >= game->link_count) {
            return TLE_ACTION_INVALID;
        }
        for (size_t j = 0; j < i; ++j) {
            if (link_indices[i] == link_indices[j]) {
                return TLE_ACTION_INVALID;
            }
        }
    }
    for (size_t i = 0; i < count; ++i) {
        TleActionStatus status = tle_game_evaluate_link(game, game->links[link_indices[i]], &report.selected[i]);
        if (status != TLE_ACTION_OK) {
            return status;
        }
        all_correct = all_correct && report.selected[i].interpretation_correct == 1;
    }
    for (size_t i = 0; i < content->argument_count; ++i) {
        const TleArgumentSet *argument = &content->accepted_arguments[i];
        size_t found = 0;
        for (size_t j = 0; j < argument->required_count; ++j) {
            for (size_t k = 0; k < count; ++k) {
                if (same_pair(report.selected[k].selection, argument->required_links[j])) {
                    ++found;
                    break;
                }
            }
        }
        if (found == argument->required_count) {
            complete_argument = 1;
            break;
        }
    }
    report.case_info = game->active_case;
    report.accused_id = suspect_id;
    report.selected_count = count;
    if (suspect_id != content->culprit_id) {
        report.outcome = TLE_INCORRECT_SUSPECT;
    } else {
        report.outcome = all_correct && complete_argument ? TLE_CORRECT_STRONG : TLE_CORRECT_WEAK;
    }
    game->report = report;
    game->accused_id = suspect_id;
    game->report_ready = 1;
    game->screen = TLE_REPORT;
    return TLE_ACTION_OK;
}
