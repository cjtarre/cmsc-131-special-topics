#include "tle_features.h"

/* INVESTIGATOR TOOL: Search clues
   Build: make FEATURE_SEARCH=1
   Read: CONTRIBUTING.md -> Evidence search and filters.

   Goal: open a small window with a keyword box, record-type filter,
   results list, and a read-only clue preview. The sidebar already calls
   this function; replace the placeholder below with your window.

   Your edit scope: src/features/search.c only.
   Read other files for context, but leave main.c, registry.c, shared
   headers, Makefile, case data, game/report code, assembly, and other
   members' feature files unchanged. If you need a helper/test file or
   a shared-code change, discuss it with Christie before including it.
   Describe the needed integration in your pull request.

   Suggested steps:
   1. Check context, context->game, active_case, and its content first.
   2. Walk the current case's evidence array. For each ID, call
      tle_case_evidence(active_case, id, game->reveal_unlocked).
      Only include non-NULL results, so locked clues stay hidden.
   3. Match the keyword against title/text without ASCII case sensitivity.
      An empty keyword shows every available clue of the selected type.
   4. Store each result's record ID as list item data. Resolve that ID
      again when selected; a filtered row number is not a record ID.
   5. Show the selected clue's text and an empty-state message if no match.

   Keep the search local to this window. Do not unlock clues, create
   findings, or change the main board selection. A modal window is fine.
   Check: empty query, mixed case, no matches, type filters, and locked
   clues before/after the reveal. Try all three cases.
*/

void tle_feature_search(const TleFeatureContext *context)
{
    /* TODO: implement the tool above and remove this placeholder notice. */
    MessageBoxA(context->parent,
                "This investigator tool is available to claim. The baseline game is playable.",
                "Evidence search and filters", MB_OK | MB_ICONINFORMATION);
}
