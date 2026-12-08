#include "tle_features.h"

#if !TLE_FEATURE_SEARCH || !TLE_FEATURE_NOTEBOOK || !TLE_FEATURE_DISPLAY || !TLE_FEATURE_TIMER
static void available(const TleFeatureContext *context,const char *name)
{
    MessageBoxA(context->parent,"This investigator tool is available to claim. Continue the investigation using the baseline controls.",name,MB_OK|MB_ICONINFORMATION);
}
#endif

#if !TLE_FEATURE_SEARCH
void tle_feature_search(const TleFeatureContext *context)
{
    available(context,"Evidence search and filters");
}
#endif

#if !TLE_FEATURE_NOTEBOOK
void tle_feature_notebook(const TleFeatureContext *context)
{
    available(context,"Investigator's notebook");
}
#endif

#if !TLE_FEATURE_DISPLAY
void tle_feature_display(const TleFeatureContext *context)
{
    available(context,"Display settings");
}
#endif

#if !TLE_FEATURE_TIMER
void tle_feature_timer(const TleFeatureContext *context)
{
    available(context,"Investigation timer");
}
#endif
