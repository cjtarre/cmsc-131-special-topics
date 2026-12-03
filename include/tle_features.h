#ifndef TLE_FEATURES_H
#define TLE_FEATURES_H
#include <windows.h>
#include <stdint.h>
#include "game.h"

typedef struct {
    HWND parent;
    const TleGame *game;
    uint64_t session_id;
    uint64_t started_ms;
    void (*apply_display)(int text_size, int high_contrast);
} TleFeatureContext;

void tle_feature_search(const TleFeatureContext *context);
void tle_feature_notebook(const TleFeatureContext *context);
void tle_feature_display(const TleFeatureContext *context);
void tle_feature_timer(const TleFeatureContext *context);
#endif
