#ifndef TLE_REPORT_H
#define TLE_REPORT_H
#include "game.h"
/* Returns required bytes excluding NUL, or -1 for invalid input/format errors.
   Once implemented, NULL buffer with capacity 0 is a size query. */
int tle_report_format(const TleReportSnapshot *snapshot, char *buffer,
                       size_t capacity);
/* Returns 1 on atomic save success; 0 with an error on failure. */
int tle_report_save(const TleGame *game, const char *path,
                    char *error, size_t error_capacity);
#endif
