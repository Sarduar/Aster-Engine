#include "fireworks_internal.h"

void
draw_rocket(FireworksRuntime *runtime, const Firework *f, double t)
{
	double u = addon_clamp01((t - f->launch) / f->flight),
	       ease = 1.0 - (1.0 - u) * (1.0 - u);
	double z = firework_depth(f), x = firework_x(runtime, f),
	       height = firework_height(f);
	double y = height * ease, oldx = x, oldh, tail = .22;

	oldh = height * (1.0 - (1.0 - addon_clamp01(u - tail / f->flight)) *
				       (1.0 - addon_clamp01(u - tail / f->flight)));
	for (int k = 1; k <= 9; k++) {
		double q = k / 9.0,
		       old = addon_clamp01(u - tail * (1.0 - q) / f->flight),
		       e = 1.0 - (1.0 - old) * (1.0 - old);
		double xx = x + sin((t - tail * (1.0 - q)) * 5.0) * 5.0,
		       hh = height * e;
		ScreenPoint a = project(runtime, oldx, oldh, z, t),
			    b = project(runtime, xx, hh, z, t);

		img_line(aster_vec2(a.x, a.y),
			 aster_vec2(b.x, b.y),
			 addon_fade(A(255, 178, 105, 210), .14 + .52 * q),
			 fmax(1.0, b.s * 1.4));
		img_fillcircle(addon_fade(A(255, 196, 130, 220), .10 + .32 * q),
			       aster_vec2(b.x, b.y),
			       .65 + q * .55 * b.s);
		oldx = xx;
		oldh = hh;
	}

	{
		double near = firework_near_shadow(f);
		ScreenPoint p = project(runtime, x, y, z, t);
		img_glow(aster_vec2(p.x, p.y),
			 11 * p.s,
			 addon_fade(A(255, 202, 139, 165), 1.0 - .10 * near));
		img_radial(aster_vec2(p.x, p.y),
			   8 * p.s,
			   addon_fade(A(255, 231, 183, 125), 1.0 - .12 * near),
			   A(255, 113, 53, 0));
		img_fillcircle(
			aster_color_lerp(C(255, 250, 225), C(220, 224, 230), .16 * near),
			aster_vec2(p.x, p.y),
			1.8 * p.s);
	}
}
