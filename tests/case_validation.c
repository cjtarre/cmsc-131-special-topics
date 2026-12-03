#include <stdio.h>
#include "cases.h"

int main(void)
{
    int incomplete = 0;
    for (size_t i = 0; i < tle_case_count(); ++i) {
        const TleCaseInfo *info = tle_case_at(i);
        char error[200];
        TleCaseStatus status = tle_case_validate(info, error, sizeof(error));
        printf("%s %s%s%s\n", status == TLE_CASE_READY ? "READY" :
               status == TLE_CASE_PENDING ? "PENDING" : "INVALID",
               info->title, error[0] ? ": " : "", error);
        if (status != TLE_CASE_READY) { ++incomplete; }
    }
    return incomplete ? 1 : 0;
}
