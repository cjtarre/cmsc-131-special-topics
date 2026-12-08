#ifndef TLE_FEATURES_H
#define TLE_FEATURES_H
#include <windows.h>
#include <stdint.h>
#include "game.h"

/* Shared entry-point data for investigator tools. Read this alongside CONTRIBUTING.md.
   This context is temporary: do not retain its address after a feature returns.
   A modeless window must copy the fields it needs and handle case/session changes.
   Feature code owns its own notes, filters, settings draft, and timer state. */
typedef struct {
    HWND parent;                    /* Owner for feature windows/dialogs. */
    const TleGame *game;             /* Read only; never edit case progression. */
    uint64_t session_id;             /* Changes on each fresh investigation. */
    uint64_t started_ms;             /* GetTickCount64() timestamp for that session. */
    /* Apply size 14-22 and contrast 0/1 through the existing UI callback. */
    void (*apply_display)(int text_size, int high_contrast);
} TleFeatureContext;

void tle_feature_search(const TleFeatureContext *context);
void tle_feature_notebook(const TleFeatureContext *context);
void tle_feature_display(const TleFeatureContext *context);
void tle_feature_timer(const TleFeatureContext *context);
#endif
