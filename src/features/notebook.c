#include "tle_features.h"
#include <windowsx.h>
#include <stdlib.h>
#include <string.h>

/* INVESTIGATOR TOOL: Investigator's notebook
   Build: make FEATURE_NOTEBOOK=1
   Read: CONTRIBUTING.md -> Investigator's notebook.

   Goal: let the player type, edit, and clear personal notes. The sidebar
   already calls this function; replace the placeholder with your window.

   Your edit scope: src/features/notebook.c only.
   Read other files for context, but leave main.c, registry.c, shared
   headers, Makefile, case data, game/report code, assembly, and other
   members' feature files unchanged. If you need a helper/test file or
   a shared-code change, discuss it with Christie before including it.
   Describe the needed integration in your pull request.

   Suggested steps:
   1. Check context->game and its active_case before reading the case ID.
   2. Keep a private collection of note buffers keyed by active_case->id.
      Do not use a shared buffer that overwrites another case's notes.
   3. Open a multiline edit control with a vertical scrollbar. Restore
      that case's text, then capture edits before the window closes.
   4. Ask before clearing nonempty notes. Close should retain the notes.
   5. Size the buffer from the edit control's text length, including the
      terminator. Use matching Unicode APIs and handle allocation failure.

   In-memory notes are enough; writing a notes file is an optional extra.
   A modal window avoids switching cases while the editor is open.
   Personal notes are not evidence and must never affect the verdict.
   Check: reopen notes, switch cases, cancel Clear, confirm Clear, and
   paste a long note. Closing the app may discard notes for this version.
*/

void tle_feature_notebook(const TleFeatureContext *context)

/* STRUCTS */

#define TLE_MAX_CASES 3				// 3 cases

typedef struct {
    int case_id;                    // cases 1-3
    wchar_t *text;                  // text content; NULL = empty
    size_t capacity;                // allocated memory (includes terminator)
} NotebookEntry;

// declare fixed # of notebooks
static NotebookEntry s_notes[TLE_MAX_CASES] = {0};

{
    /* TODO: implement the tool above and remove this placeholder notice. */
    MessageBoxA(context->parent,
                "This investigator tool is available to claim. The baseline game is playable.",
                "Investigator's notebook", MB_OK | MB_ICONINFORMATION);
}
