#include "tle_features.h"

/* INVESTIGATOR TOOL: Display settings
   Build: make FEATURE_DISPLAY=1
   Read: CONTRIBUTING.md -> Display settings.

   Goal: open a dialog with text-size choices (14-22), a high-contrast
   checkbox, Apply, and Cancel. The sidebar already calls this function.

   Your edit scope: src/features/display.c only.
   Read other files for context, but leave main.c, registry.c, shared
   headers, Makefile, case data, game/report code, assembly, and other
   members' feature files unchanged. If you need a helper/test file or
   a shared-code change, discuss it with Christie before including it.
   Describe the needed integration in your pull request.

   Suggested steps:
   1. Keep the last applied preferences in this module. Initial defaults
      match the game: text size 18 and high contrast off.
   2. Copy those preferences into a temporary dialog draft on opening.
      Changing a control should update the draft, not the game yet.
   3. On Apply, validate size and check context->apply_display is non-NULL.
      Call context->apply_display(size, contrast), remember the applied
      preferences, and close. The shared callback redraws the main view.
   4. Cancel/Close discards the draft. Defaults can restore 18/off in the
      draft; apply them only when the player chooses Apply.

   Use the existing callback rather than editing main.c or its fonts.
   Keep links, case progress, and unfinished comparisons intact.
   Check: Apply, Cancel, reopen, Defaults, and repeated changes. Inspect
   evidence, interviews, endings, and the report at the largest size.
*/

void tle_feature_display(const TleFeatureContext *context)
{
    /* TODO: implement the tool above and remove this placeholder notice. */
    MessageBoxA(context->parent,
                "This investigator tool is available to claim. The baseline game is playable.",
                "Display settings", MB_OK | MB_ICONINFORMATION);
}
