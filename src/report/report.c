#include "report.h"
#include <stdio.h>

int tle_report_save(const TleGame *game, const char *path,
                    char *error, size_t error_capacity)
{
    (void)game;
    (void)path;
    if (error != NULL && error_capacity > 0) {
        snprintf(error, error_capacity, "Report export is pending implementation.");
    }
    return 0;
}

/* TODO: format an evaluated report snapshot for both screen and text export.
   Only completed accusations can be exported. Handle write/close errors and
   avoid a success message when the user cancels the native save dialog. */
