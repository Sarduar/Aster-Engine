#ifndef ASTER_MATH_INTERNAL_H
#define ASTER_MATH_INTERNAL_H

#include "aster.h"

#define ASTER_PI 3.141592653589793238462643383279502884

/* Shared finite-value helpers used by the mathematical and physics modules. */
/* Converts a wide intermediate only when it is representable as a finite
 * double. */
bool aster_double_from_long_double(long double value, double *out_value);

#endif
