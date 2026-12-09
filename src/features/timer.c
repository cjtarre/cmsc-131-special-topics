#include "tle_features.h"

/* Inline investigation timer. This module owns time and visibility only.
   The game shell draws the widget; no modal window or game-state edits. */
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

static TleTimerState timer_state;

static uint64_t timer_elapsed_ms(void)
{
    if (!timer_state.started_ms) return 0;
    uint64_t now = timer_state.finished ? timer_state.stopped_ms : timer_state.paused ? timer_state.paused_at_ms : GetTickCount64();
    uint64_t elapsed = now >= timer_state.started_ms
        ? now - timer_state.started_ms
        : 0;

    return elapsed > timer_state.total_paused_ms
        ? elapsed - timer_state.total_paused_ms
        : 0;
}

static void timer_pause_or_resume(void)
{
    if (!timer_state.started_ms || timer_state.finished) return;
    uint64_t now = GetTickCount64();

    if (!timer_state.paused) {
        timer_state.paused_at_ms = now;
        timer_state.paused = 1;
    } else {
        uint64_t pause_duration = now >= timer_state.paused_at_ms
            ? now - timer_state.paused_at_ms
            : 0;

        if (UINT64_MAX - timer_state.total_paused_ms < pause_duration) {
            timer_state.total_paused_ms = UINT64_MAX;
        } else {
            timer_state.total_paused_ms += pause_duration;
        }
        timer_state.paused_at_ms = 0;
        timer_state.paused = 0;
    }
}

static void timer_start_session(const TleFeatureContext *context)
{
    if (!timer_state.initialized || timer_state.session_id != context->session_id ||
        timer_state.started_ms != context->started_ms) {
        timer_state.session_id = context->session_id;
        timer_state.started_ms = context->started_ms;
        timer_state.paused_at_ms = 0;
        timer_state.stopped_ms = 0;
        timer_state.finished = 0;
        timer_state.total_paused_ms = 0;
        timer_state.paused = 0;
        timer_state.initialized = 1;
    }
}

static int timer_visible;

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
    if (elapsed) *elapsed = timer_elapsed_ms();
    if (paused) *paused = timer_state.paused;
    return timer_visible;
}

void tle_timer_toggle_pause(const TleFeatureContext *context)
{
    if (!context) return;
    timer_start_session(context);
    timer_pause_or_resume();
    if (context->parent) InvalidateRect(context->parent, NULL, FALSE);
}

/* A successful case records its time once, even if the ending is replayed. */
void tle_timer_finish(const TleFeatureContext *context)
{
    if (!context) return;
    timer_start_session(context);
    if (!timer_state.started_ms || timer_state.finished) return;
    timer_state.stopped_ms = timer_state.paused ? timer_state.paused_at_ms : GetTickCount64();
    timer_state.finished = 1;
    timer_state.paused = 0;
}

int tle_timer_finished(const TleFeatureContext *context)
{
    if (!context) return 0;
    timer_start_session(context);
    return timer_state.finished;
}
