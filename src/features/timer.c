/* Monotonic elapsed-time state and Win32-facing timer controls. */
#include "tle_features.h"
#include <stddef.h>

typedef struct {
    uint64_t session_id;
    uint64_t started_ms;
    uint64_t paused_at_ms;
    uint64_t total_paused_ms;
    uint64_t stopped_ms;
    int finished;
    int initialized;
    int paused;
} TleTimerState;

_Static_assert(offsetof(TleTimerState, session_id) == 0, "timer assembly session_id offset");
_Static_assert(offsetof(TleTimerState, started_ms) == 8, "timer assembly started_ms offset");
_Static_assert(offsetof(TleTimerState, paused_at_ms) == 16, "timer assembly paused_at_ms offset");
_Static_assert(offsetof(TleTimerState, total_paused_ms) == 24, "timer assembly total_paused_ms offset");
_Static_assert(offsetof(TleTimerState, stopped_ms) == 32, "timer assembly stopped_ms offset");
_Static_assert(offsetof(TleTimerState, finished) == 40, "timer assembly finished offset");
_Static_assert(offsetof(TleTimerState, initialized) == 44, "timer assembly initialized offset");
_Static_assert(offsetof(TleTimerState, paused) == 48, "timer assembly paused offset");

static TleTimerState timer_state;
static int timer_visible;

extern uint64_t tle_timer_elapsed_asm(TleTimerState *state, uint64_t now);
extern void tle_timer_pause_asm(TleTimerState *state, uint64_t now);
extern void tle_timer_start_asm(TleTimerState *state, uint64_t session_id,
                                uint64_t started_ms);
extern void tle_timer_finish_asm(TleTimerState *state, uint64_t now);

static void timer_start_session(const TleFeatureContext *context)
{
    tle_timer_start_asm(&timer_state, context->session_id, context->started_ms);
}

void tle_feature_timer(const TleFeatureContext *context)
{
    if (!context) return;

    timer_start_session(context);
    timer_visible = !timer_visible;
    if (context->parent) InvalidateRect(context->parent, NULL, FALSE);
}

int tle_timer_snapshot(const TleFeatureContext *context, uint64_t *elapsed, int *paused)
{
    if (!context) return 0;

    timer_start_session(context);
    if (elapsed) *elapsed = tle_timer_elapsed_asm(&timer_state, GetTickCount64());
    if (paused) *paused = timer_state.paused;
    return timer_visible;
}

void tle_timer_toggle_pause(const TleFeatureContext *context)
{
    if (!context) return;

    timer_start_session(context);
    tle_timer_pause_asm(&timer_state, GetTickCount64());
    if (context->parent) InvalidateRect(context->parent, NULL, FALSE);
}

void tle_timer_finish(const TleFeatureContext *context)
{
    if (!context) return;

    timer_start_session(context);
    tle_timer_finish_asm(&timer_state, GetTickCount64());
}

int tle_timer_finished(const TleFeatureContext *context)
{
    if (!context) return 0;

    timer_start_session(context);
    return timer_state.finished;
}
