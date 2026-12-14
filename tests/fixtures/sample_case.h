/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_SAMPLE_CASE_H

/* Define TLE_SAMPLE_CASE_H for later compilation; uses of the name expand to the value/body below. */
#define TLE_SAMPLE_CASE_H
#include "cases.h"                                      /* Import cases.h needed by this file. */

/* Declare shared data defined in another source file; do not allocate another copy here. */
extern const TleCaseInfo tle_sample_case;
#endif                                                  /* End this compile-time branch or include guard. */
