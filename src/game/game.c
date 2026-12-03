#include "game.h"
#include <string.h>

void tle_game_init(TleGame *game)
{
    if (game != NULL) {
        memset(game, 0, sizeof(*game));
        game->screen = TLE_MENU;
        game->report.outcome = TLE_OUTCOME_PENDING;
    }
}

int tle_game_select_case(TleGame *game, size_t index)
{
    const TleCaseInfo *selected = tle_case_at(index);
    if (game == NULL || selected == NULL) {
        return 0;
    }
    tle_game_init(game);
    game->active_case = selected;
    game->screen = TLE_BRIEFING;
    return 1;
}

int tle_game_put_link(TleGame *game, TleLink link)
{
    size_t index;
    if (game == NULL || game->active_case == NULL ||
        link.claim_id <= 0 || link.evidence_id <= 0 ||
        link.interpretation < TLE_SUPPORTS || link.interpretation > TLE_INSUFFICIENT) {
        return 0;
    }
    if (game->active_case->content != NULL &&
        (tle_case_claim(game->active_case, link.claim_id, game->reveal_unlocked) == NULL ||
         tle_case_evidence(game->active_case, link.evidence_id, game->reveal_unlocked) == NULL)) {
        return 0;
    }
    for (index = 0; index < game->link_count; ++index) {
        if (game->links[index].claim_id == link.claim_id &&
            game->links[index].evidence_id == link.evidence_id) {
            game->links[index] = link;
            game->report_ready = 0;
            return 1;
        }
    }
    if (game->link_count == TLE_MAX_LINKS) {
        return 0;
    }
    game->links[game->link_count++] = link;
    game->report_ready = 0;
    return 1;
}

int tle_game_remove_link(TleGame *game, size_t index)
{
    if (game == NULL || index >= game->link_count) {
        return 0;
    }
    memmove(&game->links[index], &game->links[index + 1],
            (game->link_count - index - 1) * sizeof(game->links[0]));
    --game->link_count;
    game->report_ready = 0;
    return 1;
}

/* Case metadata placeholders accept positive IDs for starter compatibility.
   Complete cases validate record IDs and hidden-card availability above. */
