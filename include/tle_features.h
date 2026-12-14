/* The boundary between the shell and investigator tools. The context address is temporary;
 * copy fields instead of keeping its address.
 */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_FEATURES_H

/* Define TLE_FEATURES_H for later compilation; uses of the name expand to the value/body below. */
#define TLE_FEATURES_H
#include <windows.h>                                    /* Import windows.h needed by this file. */
#include <stdint.h>                                     /* Import stdint.h needed by this file. */
#include "game.h"                                       /* Import game.h needed by this file. */

/* Shared entry-point data for investigator tools. Read this alongside CONTRIBUTING.md.
   This context is temporary: do not retain its address after a feature returns.
   A modeless window must copy the fields it needs and handle case/session changes.
   Feature code owns its own notes, filters, settings draft, and timer state. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Owning game-window handle; tools remain associated with the game. */
    HWND parent;                                        /* Owner for feature windows/dialogs. */
    /* Read-only access to current game data in a tool context. */
    const TleGame *game;                                /* Read only; never edit case progression. */
    /* Identifies the current investigation session so tools can detect a reset. */
    uint64_t session_id;                                /* Changes on each fresh investigation. */
    /* Monotonic timestamp at which active investigation timing starts. */
    uint64_t started_ms;                                /* GetTickCount64() timestamp for that session. */
    /* Apply size 14-22 and contrast 0/1 through the existing UI callback. */
    /* Store a callback function pointer that the shell supplies for applying display preferences. */
    void (*apply_display)(int text_size, int high_contrast);
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleFeatureContext;

/* Declare tle_feature_search so other code can call it with this signature. Open or
 * focus a single modeless Search, copy required state and return immediately to the main
 * loop.
 */
void tle_feature_search(const TleFeatureContext *context);

/* Declare tle_feature_notebook so other code can call it with this signature. Open
 * or focus the single modeless Notebook and load the active case without disabling the game.
 */
void tle_feature_notebook(const TleFeatureContext *context);

/* Declare tle_feature_display so other code can call it with this signature. Open
 * the standalone settings implementation; the shell normally uses its own in-game display
 * modal.
 */
void tle_feature_display(const TleFeatureContext *context);

/* Declare tle_feature_timer so other code can call it with this signature. Toggle
 * visibility of the inline timer; this does not pause it.
 */
void tle_feature_timer(const TleFeatureContext *context);
/* Inline timer state. Hiding it does not pause it. */
/* Declare tle_timer_snapshot so other code can call it with this signature. Read
 * elapsed time, pause state and visibility after syncing the timer session.
 */
int tle_timer_snapshot(const TleFeatureContext *context, uint64_t *elapsed, int *paused);

/* Declare tle_timer_toggle_pause so other code can call it with this signature. Sync
 * the session, toggle pause/resume and request a shell repaint.
 */
void tle_timer_toggle_pause(const TleFeatureContext *context);

/* Declare tle_timer_finish so other code can call it with this signature. Capture
 * the successful completion time once; exclude an active pause.
 */
void tle_timer_finish(const TleFeatureContext *context);

/* Declare tle_timer_finished so other code can call it with this signature. Report
 * whether the current investigation already has a recorded completion time.
 */
int tle_timer_finished(const TleFeatureContext *context);
/* In-game settings modal: draft changes are isolated until Apply. */
/* Start a structure type: these named fields travel together. */
typedef struct { int text_size; int high_contrast; } TleDisplayDraft;

/* Declare tle_display_begin so other code can call it with this signature. Copy saved display preferences into a fresh draft. */
void tle_display_begin(TleDisplayDraft *draft);

/* Declare tle_display_defaults so other code can call it with this signature. Set
 * draft size/contrast to the defaults without applying them.
 */
void tle_display_defaults(TleDisplayDraft *draft);

/* Declare tle_display_apply so other code can call it with this signature. Reject
 * invalid draft values and apply valid preferences through the supplied shell callback.
 */
int tle_display_apply(const TleFeatureContext *context, const TleDisplayDraft *draft);
/* Owned borderless tool windows request the same dimmed backdrop as Hint. */
/* Define TLE_TOOL_MODAL_BEGIN for later compilation; uses of the name expand to the value/body below. */
#define TLE_TOOL_MODAL_BEGIN (WM_APP + 51)

/* Define TLE_TOOL_MODAL_END for later compilation; uses of the name expand to the value/body below. */
#define TLE_TOOL_MODAL_END   (WM_APP + 52)
/* Floating tools share the game loop without blocking it. Message hooks only
   handle their own windows; sync Search after case/session/reveal changes. */
/* Declare tle_search_message so other code can call it with this signature. Route
 * messages to the open Search without consuming Notebook or main-window messages.
 */
int tle_search_message(MSG *message);

/* Declare tle_search_sync so other code can call it with this signature. Copy
 * current case/session/reveal fields into an open Search and refresh only when those fields
 * change.
 */
void tle_search_sync(const TleFeatureContext *context);

/* Declare tle_notebook_message so other code can call it with this signature. Let
 * the Windows dialog manager handle keys only for Notebook and its children.
 */
int tle_notebook_message(MSG *message);

/* Declare tle_notebook_sync_case so other code can call it with this signature. Tell
 * an open Notebook to save its old case and load the active case.
 */
void tle_notebook_sync_case(const TleFeatureContext *context);
#endif                                                  /* End this compile-time branch or include guard. */
