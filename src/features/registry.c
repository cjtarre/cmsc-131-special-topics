/* Fallback entry points for tools disabled at compile time. Enabled tool modules provide the real functions instead. */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */

/* Choose this compile-time branch; it is not a player decision. */
#if !TLE_FEATURE_SEARCH || !TLE_FEATURE_NOTEBOOK || !TLE_FEATURE_DISPLAY || !TLE_FEATURE_TIMER

/* available()
 * Show the fallback message used when a tool is not compiled into this build.
 */
/* Function signature: the types show what enters and what this function returns. */
static void available(const TleFeatureContext *context,const char *name)
{                                                       /* Open this block. */
    /* Show a native message or confirmation. */
    MessageBoxA(context->parent,"This investigator tool is available to claim. Continue the investigation using the baseline controls.",name,MB_OK|MB_ICONINFORMATION);
}                                                       /* End available(). */
#endif                                                  /* End this compile-time branch or include guard. */

/* Choose this compile-time branch; it is not a player decision. */
#if !TLE_FEATURE_SEARCH

/* tle_feature_search()
 * Open or focus a single modeless Search, copy required state and return immediately to the main loop.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_feature_search(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Show the fallback message used when a tool is not compiled into this build. */
    available(context,"Evidence search and filters");
}                                                       /* End tle_feature_search(). */
#endif                                                  /* End this compile-time branch or include guard. */

/* Choose this compile-time branch; it is not a player decision. */
#if !TLE_FEATURE_NOTEBOOK

/* tle_feature_notebook()
 * Open or focus the single modeless Notebook and load the active case without disabling the game.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_feature_notebook(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Show the fallback message used when a tool is not compiled into this build. */
    available(context,"Investigator's notebook");
}                                                       /* End tle_feature_notebook(). */
#endif                                                  /* End this compile-time branch or include guard. */

/* Choose this compile-time branch; it is not a player decision. */
#if !TLE_FEATURE_DISPLAY

/* tle_feature_display()
 * Open the standalone settings implementation; the shell normally uses its own in-game display modal.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_feature_display(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Show the fallback message used when a tool is not compiled into this build. */
    available(context,"Display settings");
}                                                       /* End tle_feature_display(). */
#endif                                                  /* End this compile-time branch or include guard. */

/* Choose this compile-time branch; it is not a player decision. */
#if !TLE_FEATURE_TIMER

/* tle_feature_timer()
 * Toggle visibility of the inline timer; this does not pause it.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_feature_timer(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Show the fallback message used when a tool is not compiled into this build. */
    available(context,"Investigation timer");
}                                                       /* End tle_feature_timer(). */
#endif                                                  /* End this compile-time branch or include guard. */
