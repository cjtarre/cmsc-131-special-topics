/* Create/reset an investigation and add, revise or remove saved links. Changing findings
 * invalidates a previously submitted report.
 */
#include "game.h"                                       /* Import game.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */


/* tle_game_init()
 * Initialize a game when the pointer is valid; start with no active investigation.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_game_init(TleGame *game)
{                                                       /* Open this block. */
    /* Check the required handle/pointer/state before taking this branch. */
    if (game != NULL) {
        memset(game, 0, sizeof(*game));                 /* Initialize the selected memory bytes. */

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        game->screen = TLE_MENU;

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        game->report.outcome = TLE_OUTCOME_PENDING;
    }                                                   /* Close the preceding block. */
}                                                       /* End tle_game_init(). */


/* tle_game_select_case()
 * Select a catalog case and reset links, reveal state and report state for that investigation.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_game_select_case(TleGame *game, size_t index)
{                                                       /* Open this block. */
    /* Return one catalog entry, or NULL when the index is outside the list. */
    const TleCaseInfo *selected = tle_case_at(index);

    /* Check that the required context/data is present before using it. */
    if (game == NULL || selected == NULL) {
        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */

    /* Initialize a game when the pointer is valid; start with no active investigation. */
    tle_game_init(game);

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->active_case = selected;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->screen = TLE_BRIEFING;

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End tle_game_select_case(). */


/* tle_game_put_link()
 * Validate a link, revise an existing claim/evidence pair or append a new one, and invalidate the old report.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_game_put_link(TleGame *game, TleLink link)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    size_t index;

    /* Check that the required context/data is present before using it. */
    if (game == NULL || game->active_case == NULL ||
        link.claim_id <= 0 || link.evidence_id <= 0 ||
        link.interpretation < TLE_SUPPORTS || link.interpretation > TLE_INSUFFICIENT) {
        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch. Look
     * up a claim and hide reveal-only claims before the reveal.
     */
    if (game->active_case->content != NULL &&
        (tle_case_claim(game->active_case, link.claim_id, game->reveal_unlocked) == NULL ||
         tle_case_evidence(game->active_case, link.evidence_id, game->reveal_unlocked) == NULL)) {
        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */

    /* Walk the saved findings currently in use. */
    for (index = 0; index < game->link_count; ++index) {
        /* Check identifiers or bounds before using the selected item. */
        if (game->links[index].claim_id == link.claim_id &&
            game->links[index].evidence_id == link.evidence_id) {
            /* Update the value or counter shown; later checks/drawing use the updated state. */
            game->links[index] = link;

            /* Update this named field in the current structure; the right-hand side supplies the new value. */
            game->report_ready = 0;

            /* Return one according to this function's contract, usually a successful check or handled dialog event. */
            return 1;
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Choose this branch according to the condition shown below. */
    if (game->link_count == TLE_MAX_LINKS) {
        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    game->links[game->link_count++] = link;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->report_ready = 0;

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End tle_game_put_link(). */


/* tle_game_remove_link()
 * Remove one saved link, compact the remaining entries and invalidate the old report.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_game_remove_link(TleGame *game, size_t index)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. */
    if (game == NULL || index >= game->link_count) {
        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */

    /* Call memmove with the arguments shown; follow the declaration for its
     * return contract. Supply the next part of the surrounding declaration, call or data
     * entry.
     */
    memmove(&game->links[index], &game->links[index + 1],
            (game->link_count - index - 1) * sizeof(game->links[0]));

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    --game->link_count;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game->report_ready = 0;

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End tle_game_remove_link(). */

/* Case metadata placeholders accept positive IDs for starter compatibility.
   Complete cases validate record IDs and hidden-card availability above. */
