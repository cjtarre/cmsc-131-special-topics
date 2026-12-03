#include "tle_features.h"

void tle_feature_display(const TleFeatureContext *context)
{
    /* Claim this feature in the shared Google Doc. See CONTRIBUTING.md.
       The game works while this independent feature is being implemented. */
    MessageBoxA(context->parent,
                "This feature is available to claim. The baseline game is playable.",
                "Display settings", MB_OK | MB_ICONINFORMATION);
}
