/* Monotonic elapsed-time state and Win32-facing timer controls. */
#include "tle_features.h"
#include <stddef.h>

/* Keep this layout synchronized with the offsets in asm/timer.asm. */
typedef struct {
    uint64_t session_id;        /* Detects a fresh investigation session. */
    uint64_t started_ms;        /* Monotonic timestamp at which timing begins. */
    uint64_t paused_at_ms;      /* Timestamp captured at the start of a pause. */
    uint64_t total_paused_ms;   /* Completed pause intervals excluded from elapsed time. */
    uint64_t stopped_ms;        /* Frozen completion timestamp after a successful case. */
    int finished;               /* Whether a completion timestamp has been captured. */
    int initialized;            /* Whether this state has been initialized. */
    int paused;                 /* Whether elapsed time is currently frozen. */
} TleTimerState;

/* Assembly accesses these fields by fixed 32-bit offsets. */
_Static_assert(offsetof(TleTimerState, session_id) == 0, "timer assembly session_id offset");
_Static_assert(offsetof(TleTimerState, started_ms) == 8, "timer assembly started_ms offset");
_Static_assert(offsetof(TleTimerState, paused_at_ms) == 16, "timer assembly paused_at_ms offset");
_Static_assert(offsetof(TleTimerState, total_paused_ms) == 24, "timer assembly total_paused_ms offset");
_Static_assert(offsetof(TleTimerState, stopped_ms) == 32, "timer assembly stopped_ms offset");
_Static_assert(offsetof(TleTimerState, finished) == 40, "timer assembly finished offset");
_Static_assert(offsetof(TleTimerState, initialized) == 44, "timer assembly initialized offset");
_Static_assert(offsetof(TleTimerState, paused) == 48, "timer assembly paused offset");

static TleTimerState timer_state; /* Timer state owned by this feature module. */
static int timer_visible;         /* Visibility is independent from pause state. */

/* 32-bit cdecl routines implement the state transitions in NASM. */
extern uint64_t tle_timer_elapsed_asm(TleTimerState *state, uint64_t now);
extern void tle_timer_pause_asm(TleTimerState *state, uint64_t now);
extern void tle_timer_start_asm(TleTimerState *state, uint64_t session_id,
                                uint64_t started_ms);
extern void tle_timer_finish_asm(TleTimerState *state, uint64_t now);

static void timer_start_session(const TleFeatureContext *context)
{
    /* NASM resets the state only when session or start timestamp changes. */
    tle_timer_start_asm(&timer_state, context->session_id, context->started_ms);
}

void tle_feature_timer(const TleFeatureContext *context)
{
    /* A missing context cannot be associated with a game window. */
    if (!context) return;

    timer_start_session(context);
    timer_visible = !timer_visible; /* Show/hide does not affect timing. */
    /* Ask the shell to repaint the inline timer when it is owned by a window. */
    if (context->parent) InvalidateRect(context->parent, NULL, FALSE);
}

int tle_timer_snapshot(const TleFeatureContext *context, uint64_t *elapsed, int *paused)
{
    /* Preserve the public API's null-context behavior. */
    if (!context) return 0;

    timer_start_session(context);
    /* NASM selects the active, paused, or frozen completion timestamp. */
    if (elapsed) *elapsed = tle_timer_elapsed_asm(&timer_state, GetTickCount64());
    /* Report the assembly-managed pause state without exposing the full state. */
    if (paused) *paused = timer_state.paused;
    return timer_visible;
}

void tle_timer_toggle_pause(const TleFeatureContext *context)
{
    /* Ignore calls without a valid session context. */
    if (!context) return;

    timer_start_session(context);
    /* NASM records a pause or adds the completed interval to total_paused_ms. */
    tle_timer_pause_asm(&timer_state, GetTickCount64());
    /* Refresh the shell so the pause/resume state is drawn immediately. */
    if (context->parent) InvalidateRect(context->parent, NULL, FALSE);
}

void tle_timer_finish(const TleFeatureContext *context)
{
    /* A null context cannot identify the timer session to finish. */
    if (!context) return;

    timer_start_session(context);
    /* NASM captures the current or paused timestamp only on the first finish. */
    tle_timer_finish_asm(&timer_state, GetTickCount64());
}

int tle_timer_finished(const TleFeatureContext *context)
{
    /* A missing context has no completed timer session. */
    if (!context) return 0;

    timer_start_session(context);
    /* The completion flag is updated exclusively by the assembly routine. */
    return timer_state.finished;
}
