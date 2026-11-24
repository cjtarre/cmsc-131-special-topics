#include "game.h"
#include <string.h>

void tle_game_init(TleGame *game)
{
    if (game != NULL) {
        memset(game, 0, sizeof(*game));
        game->screen = TLE_MENU;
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
    for (index = 0; index < game->link_count; ++index) {
        if (game->links[index].claim_id == link.claim_id &&
            game->links[index].evidence_id == link.evidence_id) {
            game->links[index] = link;
            return 1;
        }
    }
    if (game->link_count == TLE_MAX_LINKS) {
        return 0;
    }
    game->links[game->link_count++] = link;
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
    return 1;
}

/* TODO: case record lookup, reveal conditions, and final-argument evaluation.
   Recompute interpretations with NASM when evaluating a reveal or argument.
   A pending ASM result must never unlock a reveal or count as a valid link.
   Add report snapshots once argument evaluation is implemented. */
