#include "fireworks_internal.h"

void
draw_smoke(FireworksRuntime *runtime, const Firework *f, double age)
{

	if (age < .18 || age > f->life + 2.45)
		return;
	/*
	 * On the lake, only a thin, cool haze catches the burst light; city
	 * smoke keeps its original denser treatment below.
	 */
	if (fw_scene->city_band_count == 0) {
		for (int i = 0; i < 8; i++) {
			double q = addon_noise(i, (int)(f->launch * 31) + 4);
			double q2 = addon_noise(i, 27);
			double drift = age * (9.0 + q * 15.0);
			double x = firework_x(runtime, f) +
				   (q - .5) * f->radius * .72 +
				   age * (4.0 + q * 7.0);
			double h = firework_height(f) +
				   (q2 - .5) * f->radius * .28 +
				   age * (6.0 + q * 8.0);
			double z =
				firework_depth(f) + (q - .5) * f->radius * .34;
			double grow = (21.0 + age * (25.0 + q2 * 11.0)) *
				      (.72 + q2 * .48);
			double smoke_fade =
				age > f->life * .55
					? exp(-(age - f->life * .55) / 1.65)
					: 1.0;
			double alpha =
				.058 * addon_clamp01((age - .12) / .45) * smoke_fade;
			ScreenPoint p =
				project(runtime,
					x + sin(age * .8 + i) * drift * .12,
					h,
					z,
					frame_time);
			AsterColor smoke = aster_color_lerp(C(61, 70, 88), f->main, .08);
			img_radial(aster_vec2(p.x, p.y),
				   grow * p.s,
				   addon_fade(smoke, alpha),
				   addon_fade(smoke, 0));
		}
		return;
	}
	/*
	 * Smoke is a faint, broken veil. Large overlapping radial blobs looked
	 * artificial.
	 */
	for (int i = 0; i < 7; i++) {
		double q = addon_noise(i, (int)(f->launch * 31) + 4);
		double q2 = addon_noise(i, 27);
		double drift = age * (7 + q * 12);
		double x = firework_x(runtime, f) + (q - .5) * f->radius * .88 +
			   age * (6 + q * 9) + sin(age * .7 + i * 1.8) * drift;
		double h = firework_height(f) + (q2 - .5) * f->radius * .42 +
			   age * (9 + q * 10);
		double z = firework_depth(f) + (q - .5) * f->radius * .42;
		double grow = (5 + age * (5 + q2 * 3)) * (.78 + q2 * .42);
		double smoke_fade = age > f->life * .66
					    ? exp(-(age - f->life * .66) / 2.10)
					    : 1.0;
		double alpha = 5 * (.42 + q * .58) *
			       addon_clamp01((age - .12) / .45) * smoke_fade;
		ScreenPoint p = project(runtime, x, h, z, frame_time);
		AsterColor smoke = aster_color_lerp(C(28, 37, 54),
				       aster_color_lerp(f->main,
					   C(18, 20, 30),
					   .12 * firework_near_shadow(f)),
				       .045);

		img_radial(aster_vec2(p.x, p.y),
			   grow * 1.08 * p.s,
			   addon_fade(smoke, alpha / 255.0 * .22),
			   addon_fade(smoke, 0));
	}
}
