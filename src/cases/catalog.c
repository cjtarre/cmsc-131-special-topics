#include "cases.h"

static const TleCaseInfo *const cases[] = {
    &tle_after_hours, &tle_final_bow, &tle_midnight_exhibit
};

size_t tle_case_count(void)
{
    return sizeof(cases) / sizeof(cases[0]);
}

const TleCaseInfo *tle_case_at(size_t index)
{
    return index < tle_case_count() ? cases[index] : NULL;
}
