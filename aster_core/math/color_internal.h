#ifndef ASTER_MATH_COLOR_INTERNAL_H
#define ASTER_MATH_COLOR_INTERNAL_H

#include "aster.h"

typedef struct {
	float r, g, b, a;
} AsterLinearRgb;

AsterLinearRgb color_srgb8_to_linear(AsterColor color);
AsterResult color_linear_to_srgb8(AsterLinearRgb color, AsterColor *out);

#endif
