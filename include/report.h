/* Public declarations for formatting and saving an evaluated report. */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_REPORT_H

/* Define TLE_REPORT_H for later compilation; uses of the name expand to the value/body below. */
#define TLE_REPORT_H
#include "game.h"                                       /* Import game.h needed by this file. */
/* Returns required bytes excluding NUL, or -1 for invalid input/format errors.
   Once implemented, NULL buffer with capacity 0 is a size query. */

/* tle_report_format()
 * Build a report from a validated snapshot; return the required character count or an error.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_report_format(const TleReportSnapshot *snapshot, char *buffer,
                       size_t capacity);
/* Returns 1 on atomic save success; 0 with an error on failure. */

/* tle_report_save()
 * Validate the snapshot, format it, write a temporary file and replace the destination only after a successful write/close.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_report_save(const TleGame *game, const char *path,
                    char *error, size_t error_capacity);
#endif                                                  /* End this compile-time branch or include guard. */
