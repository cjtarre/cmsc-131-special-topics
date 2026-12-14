/* A monotonic elapsed-time counter with show/hide, pause/resume and a frozen successful completion time. The shell draws it. */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */

/* Inline investigation timer. This module owns time and visibility only.
   The game shell draws the widget; no modal window or game-state edits. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Identifies the current investigation session so tools can detect a reset. */
    uint64_t session_id;
    /* Monotonic timestamp at which active investigation timing starts. */
    uint64_t started_ms;
    uint64_t paused_at_ms;                              /* Clock reading at the beginning of the current pause. */
    uint64_t total_paused_ms;                           /* Accumulated break time excluded from active elapsed time. */
    uint64_t stopped_ms;                                /* Clock reading captured for the successful completion. */
    int finished;                                       /* Whether the timer has captured a successful finish time. */
    /* Whether this timer state has been initialized for a session. */
    int initialized;
    int paused;                                         /* Whether elapsed active time is currently frozen. */
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleTimerState;

/* Declare or initialize the local/shared value used by the following operations. */
static TleTimerState timer_state;


/* timer_elapsed_ms()
 * Calculate active investigation time, excluding accumulated pauses and stopping at the saved finish time.
 */
/* Function signature: the types show what enters and what this function returns. */
static uint64_t timer_elapsed_ms(void)
{                                                       /* Open this block. */
    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!timer_state.started_ms) return 0;

    /* Read a monotonic millisecond clock. */
    uint64_t now = timer_state.finished ? timer_state.stopped_ms : timer_state.paused ? timer_state.paused_at_ms : GetTickCount64();

    /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
    uint64_t elapsed = now >= timer_state.started_ms

        /* Supply the next part of the surrounding declaration, call or data entry. */
        ? now - timer_state.started_ms
        /* Supply the next part of the surrounding declaration, call or data entry. */
        : 0;

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return elapsed > timer_state.total_paused_ms

        /* Supply the next part of the surrounding declaration, call or data entry. */
        ? elapsed - timer_state.total_paused_ms
        /* Supply the next part of the surrounding declaration, call or data entry. */
        : 0;
}                                                       /* End timer_elapsed_ms(). */


/* timer_pause_or_resume()
 * Freeze the current elapsed time or resume after adding the break to total paused time.
 */
/* Function signature: the types show what enters and what this function returns. */
static void timer_pause_or_resume(void)
{                                                       /* Open this block. */
    /* Choose the correct clock behavior for pause/finish state. This line also takes the shown early return. */
    if (!timer_state.started_ms || timer_state.finished) return;
    uint64_t now = GetTickCount64();                    /* Read a monotonic millisecond clock. */

    if (!timer_state.paused) {                          /* Choose the correct clock behavior for pause/finish state. */
        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.paused_at_ms = now;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.paused = 1;
    /* Finish this block/table entry and continue with the surrounding operation. */
    } else {
        /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
        uint64_t pause_duration = now >= timer_state.paused_at_ms

            /* Supply the next part of the surrounding declaration, call or data entry. */
            ? now - timer_state.paused_at_ms
            /* Supply the next part of the surrounding declaration, call or data entry. */
            : 0;

        /* Choose the correct clock behavior for pause/finish state. */
        if (UINT64_MAX - timer_state.total_paused_ms < pause_duration) {
            /* Update this named field in the current structure; the right-hand side supplies the new value. */
            timer_state.total_paused_ms = UINT64_MAX;
        /* Finish this block/table entry and continue with the surrounding operation. */
        } else {
            /* Update the value or counter shown; later checks/drawing use the updated state. */
            timer_state.total_paused_ms += pause_duration;
        }                                               /* Close the preceding block. */

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.paused_at_ms = 0;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.paused = 0;
    }                                                   /* Close the preceding block. */
}                                                       /* End timer_pause_or_resume(). */


/* timer_start_session()
 * Reset timer state only when the investigation session or start timestamp changes.
 */
/* Function signature: the types show what enters and what this function returns. */
static void timer_start_session(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check identifiers or bounds before using the selected item. */
    if (!timer_state.initialized || timer_state.session_id != context->session_id ||
        timer_state.started_ms != context->started_ms) {
        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.session_id = context->session_id;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.started_ms = context->started_ms;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.paused_at_ms = 0;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.stopped_ms = 0;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.finished = 0;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.total_paused_ms = 0;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.paused = 0;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        timer_state.initialized = 1;
    }                                                   /* Close the preceding block. */
}                                                       /* End timer_start_session(). */

/* Declare or initialize the local/shared value used by the following operations. */
static int timer_visible;


/* tle_feature_timer()
 * Toggle visibility of the inline timer; this does not pause it.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_feature_timer(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if (!context) return;

    /* Reset timer state only when the investigation session or start timestamp changes. */
    timer_start_session(context);

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    timer_visible = !timer_visible;

    /* Check the required handle/pointer/state before taking this branch. */
    if (context->parent) InvalidateRect(context->parent, NULL, FALSE);
}                                                       /* End tle_feature_timer(). */


/* tle_timer_snapshot()
 * Read elapsed time, pause state and visibility after syncing the timer session.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_timer_snapshot(const TleFeatureContext *context, uint64_t *elapsed, int *paused)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if (!context) return 0;

    /* Reset timer state only when the investigation session or start timestamp changes. */
    timer_start_session(context);

    /* Choose this branch according to the condition shown below. */
    if (elapsed) *elapsed = timer_elapsed_ms();

    /* Choose the correct clock behavior for pause/finish state. */
    if (paused) *paused = timer_state.paused;

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return timer_visible;
}                                                       /* End tle_timer_snapshot(). */


/* tle_timer_toggle_pause()
 * Sync the session, toggle pause/resume and request a shell repaint.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_timer_toggle_pause(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if (!context) return;

    /* Reset timer state only when the investigation session or start timestamp changes. */
    timer_start_session(context);

    /* Freeze the current elapsed time or resume after adding the break to total paused time. */
    timer_pause_or_resume();

    /* Check the required handle/pointer/state before taking this branch. */
    if (context->parent) InvalidateRect(context->parent, NULL, FALSE);
}                                                       /* End tle_timer_toggle_pause(). */

/* A successful case records its time once, even if the ending is replayed. */

/* tle_timer_finish()
 * Capture the successful completion time once; exclude an active pause.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_timer_finish(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if (!context) return;

    /* Reset timer state only when the investigation session or start timestamp changes. */
    timer_start_session(context);

    /* Choose the correct clock behavior for pause/finish state. This line also takes the shown early return. */
    if (!timer_state.started_ms || timer_state.finished) return;

    /* Read a monotonic millisecond clock. */
    timer_state.stopped_ms = timer_state.paused ? timer_state.paused_at_ms : GetTickCount64();

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    timer_state.finished = 1;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    timer_state.paused = 0;
}                                                       /* End tle_timer_finish(). */


/* tle_timer_finished()
 * Report whether the current investigation already has a recorded completion time.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_timer_finished(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if (!context) return 0;

    /* Reset timer state only when the investigation session or start timestamp changes. */
    timer_start_session(context);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return timer_state.finished;
}                                                       /* End tle_timer_finished(). */
