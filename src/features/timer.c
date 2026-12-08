#include "tle_features.h"

/* INVESTIGATOR TOOL: Investigation timer
   Build: make FEATURE_TIMER=1
   Read: CONTRIBUTING.md -> Investigation timer.

   Goal: show elapsed minutes/seconds with Pause and Resume. This is a
   personal timer, not a countdown or a condition for winning the game.

   Your edit scope: src/features/timer.c only.
   Read other files for context, but leave main.c, registry.c, shared
   headers, Makefile, case data, game/report code, assembly, and other
   members' feature files unchanged. If you need a helper/test file or
   a shared-code change, discuss it with Christie before including it.
   Describe the needed integration in your pull request.

   Suggested steps:
   1. Keep timing state in this module, keyed by context->session_id.
      A changed session ID means a fresh investigation, even in the same
      case. Copy context->started_ms as the session's start timestamp.
   2. Use GetTickCount64(), not the date/time clock. Track paused_at,
      total_paused_ms, and whether the timer is currently paused.
   3. elapsed = (paused ? paused_at : now) - started_ms - total_paused_ms.
      On Resume, add now - paused_at to total_paused_ms.
   4. Refresh a time label with a window timer. Kill that Windows timer
      when its window closes; retain the session state for reopening.
   5. A running investigation timer should keep counting while its window
      is closed. A paused timer should stay paused until Resume.

   A modal timer window is acceptable. Copy any context values you keep;
   never store the caller's temporary context pointer in window state.
   Pause only the timer, not the game. Check: reopen, pause/resume, close
   while paused, and start a fresh investigation. No time-based penalty.
*/

void tle_feature_timer(const TleFeatureContext *context)
{
    /* TODO: implement the tool above and remove this placeholder notice. */
    MessageBoxA(context->parent,
                "This investigator tool is available to claim. The baseline game is playable.",
                "Investigation timer", MB_OK | MB_ICONINFORMATION);
}
