#include "math/color_internal.h"
#include <math.h>

static double
srgb_decode(double value)
{
	return value <= 0.04045 ? value / 12.92
				: pow((value + 0.055) / 1.055, 2.4);
}

static double
srgb_encode(double value)
{
	return value <= 0.0031308 ? 12.92 * value
				  : 1.055 * pow(value, 1.0 / 2.4) - 0.055;
}

static bool
finite_rgb(AsterLinearRgb color)
{
	return isfinite(color.r) && isfinite(color.g) && isfinite(color.b) &&
	       isfinite(color.a);
}

AsterColor
aster_color_lerp(AsterColor left, AsterColor right, double t)
{
	double k = aster_clamp(t, 0.0, 1.0);
	return (AsterColor){
		(unsigned char)(left.r + (right.r - left.r) * k + 0.5),
		(unsigned char)(left.g + (right.g - left.g) * k + 0.5),
		(unsigned char)(left.b + (right.b - left.b) * k + 0.5),
		(unsigned char)(left.a + (right.a - left.a) * k + 0.5)};
}

AsterLinearRgb
color_srgb8_to_linear(AsterColor color)
{
	double r, g, b;
	double x, y, z;
	AsterLinearRgb out;
	r = srgb_decode((double)color.r / 255.0);
	g = srgb_decode((double)color.g / 255.0);
	b = srgb_decode((double)color.b / 255.0);
	x = 0.4123907993 * r + 0.3575843394 * g + 0.1804807884 * b;
	y = 0.2126390059 * r + 0.7151686788 * g + 0.0721923154 * b;
	z = 0.0193308187 * r + 0.1191947798 * g + 0.9505321522 * b;
	out.r =
		(float)(1.7166511880 * x - 0.3556707838 * y - 0.2533662814 * z);
	out.g = (float)(-0.6666843518 * x + 1.6164812366 * y +
			 0.0157685458 * z);
	out.b =
		(float)(0.0176398574 * x - 0.0427706133 * y + 0.9421031212 * z);
	out.a = color.a / 255.0f;
	return out;
}

AsterResult
color_linear_to_srgb8(AsterLinearRgb color, AsterColor *out)
{
	double r, g, b;

	if (!finite_rgb(color))
		return ASTER_ERROR_ARGUMENT;
	r = 1.660491002111 * color.r - 0.587641138711 * color.g -
	    0.072849863255 * color.b;
	g = -0.124550474556 * color.r + 1.132899897067 * color.g -
	    0.008349422594 * color.b;
	b = -0.018150763354 * color.r - 0.100578898064 * color.g +
	    1.118729661302 * color.b;
	r = srgb_encode(fmax(0.0, fmin(1.0, r)));
	g = srgb_encode(fmax(0.0, fmin(1.0, g)));
	b = srgb_encode(fmax(0.0, fmin(1.0, b)));
	*out = (AsterColor){
		(unsigned char)lrint(r * 255.0),
		(unsigned char)lrint(g * 255.0),
		(unsigned char)lrint(b * 255.0),
		(unsigned char)lrint(fmax(0.0, fmin(1.0, color.a)) * 255.0)};
	return ASTER_OK;
}
