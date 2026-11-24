#ifndef TLE_REPORT_H
#define TLE_REPORT_H
#include "game.h"
/* Starter returns 0, sets an error message, and does not create a file. */
int tle_report_save(const TleGame *game, const char *path,
                    char *error, size_t error_capacity);
#endif
