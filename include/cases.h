#ifndef TLE_CASES_H
#define TLE_CASES_H

#include <stddef.h>

typedef struct {
    int id;
    const char *title;
    const char *focus;
    const char *status;
} TleCaseInfo;

extern const TleCaseInfo tle_after_hours;
extern const TleCaseInfo tle_final_bow;
extern const TleCaseInfo tle_midnight_exhibit;
size_t tle_case_count(void);
const TleCaseInfo *tle_case_at(size_t index);

#endif
