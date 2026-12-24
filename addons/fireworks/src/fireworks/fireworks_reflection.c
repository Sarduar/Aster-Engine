#include "fireworks_internal.h"

void
draw_water_firelight(FireworksRuntime *runtime, double t)
{

	for (int i = 0; i < fire_light_count; i++) {
		const FireLight *l = &fire_lights[i];
		ScreenPoint burst = project(runtime, l->x, l->h, l->z, t);
		ScreenPoint water = project(runtime, l->x, 0, l->z, t);
		AsterColor c = aster_color_lerp(l->color, C(255, 232, 208), .12);
		double extent, base_width;

		if (water.y <= burst.y)
			continue;
		extent = (28.0 + .035 * l->radius) * (.65 + water.s);
		if (extent < 45.0)
			extent = 45.0;
		if (extent > 160.0)
			extent = 160.0;
		base_width = (4.0 + 11.0 * water.s) * (.55 + .45 * l->power);

		/*
		 * Each shell becomes a tapered column of independently broken
		 * wave glints. The fragments drift laterally rather than
		 * forming a mirror.
		 */
		for (int k = 0; k < 24; k++) {
			double q = (k + .5) / 24.0;
			double envelope = .34 + .66 * sin(PI * q);
			double yy = water.y + 2.0 + q * extent;
			double wobble = sin(t * 1.35 + i * 1.71 + q * 11.0) *
					(1.0 + q * 5.0);
			double fragment =
				base_width * envelope *
				(.28 +
				 .72 * (.5 + .5 * sin(i * 4.1 + k * 2.37)));
			double alpha = (.11 + .28 * l->power) *
				       (1.0 - .58 * q) * (.58 + .42 * envelope);
			double drift = .8 * sin(t * 1.8 + i + q * 14.0);

			if ((k + i) % 7 == 0)
				continue;
			img_line(aster_vec2(water.x - fragment * .5 + wobble,
					    yy),
				 aster_vec2(water.x + fragment * .5 + wobble +
						    drift,
					    yy + .45),
				 addon_fade(c, alpha),
				 q < .25 ? 2 : 1);
			if (k < 5 && k % 2 == 0) {
				img_glow(aster_vec2(water.x + wobble, yy),
					 (1.0 + 1.8 * water.s) * envelope,
					 addon_fade(c, alpha * .48));
			}
		}
	}
}

static void
draw_water_rings(FireworksRuntime *runtime,
		 const Firework *f,
		 double age,
		 double t)
{
	ScreenPoint water = project(
		runtime, firework_x(runtime, f), 0.0, firework_depth(f), t);
	double base = water.y + 7 + age * 3.8;

	if (age < .05 || age > 1.35)
		return;
	for (int seg = 0; seg < 8; seg++) {
		double q = (double)seg / 7.0;
		double len = (16 + age * 12 + q * 18) * water.s *
			     (1.0 + .12 * firework_near_shadow(f));
		double yy = base + q * 1.5 + sin(t * 1.1 + q * 4.8) * .18;

		img_line(aster_vec2(water.x - len, yy),
			 aster_vec2(water.x + len, yy),
			 addon_fade(aster_color_lerp(f->accent, C(255, 236, 210), .18),
			      .015 * (1.0 - q)),
			 1);
	}
}

static void
draw_bloom_reflection(FireworksRuntime *runtime,
		      const Firework *f,
		      double age,
		      ScreenPoint burst,
		      ScreenPoint water,
		      double near,
		      double t)
{
	double bloom = addon_clamp01(1.0 - age / (.22 + f->life * .10));
	double linger =
		addon_clamp01((f->life * 1.25 + .70 - age) / (f->life * .55 + 1.10));
	double core_strength =
		bloom * (.08 + .13 * linger) * (.76 + .24 * water.s);
	double mirror_y = water.y + (water.y - burst.y);
	double mirror_x =
		water.x + sin(t * .85 + f->launch * .73) * (.45 + .45 * near);
	double spread = (12.0 + f->radius * .018) * (.72 + water.s) *
			(.70 + .50 * bloom);
	AsterColor core = aster_color_lerp(f->main, f->hot, .20 + .20 * bloom);
	AsterColor halo = aster_color_lerp(core, C(255, 244, 230), .16 + .14 * near);

	if (core_strength <= 0.0)
		return;

	/*
	 * The mirrored bloom itself should appear beneath the waterline, not
	 * just as a broken streak. A clustered halo plus a bright core makes
	 * the opening shell readable on the lake surface.
	 */
	img_glow(aster_vec2(mirror_x, mirror_y),
		 spread * 1.95,
		 addon_fade(halo, core_strength * .55));
	img_radial(aster_vec2(mirror_x, mirror_y),
		   spread * 1.15,
		   addon_fade(core, core_strength * .46),
		   addon_fade(core, 0));
	img_fillcircle(addon_fade(core, core_strength * .98),
		       aster_vec2(mirror_x, mirror_y),
		       fmax(1.0, spread * .11));
	img_fillcircle(
		addon_fade(halo, core_strength * .58),
		aster_vec2(mirror_x - spread * .20, mirror_y + spread * .08),
		fmax(.8, spread * .08));
	img_fillcircle(
		addon_fade(halo, core_strength * .58),
		aster_vec2(mirror_x + spread * .17, mirror_y - spread * .06),
		fmax(.8, spread * .08));
	img_line(aster_vec2(mirror_x - spread * .12, mirror_y - spread * .16),
		 aster_vec2(mirror_x + spread * .10, mirror_y + spread * .28),
		 addon_fade(core, core_strength * .20),
		 1);
}

void
draw_reflection(FireworksRuntime *runtime, const Firework *f, double t)
{
	double age = t - (f->launch + f->flight), z = firework_depth(f),
	       x = firework_x(runtime, f);
	double h = firework_height(f), near = firework_near_shadow(f);
	ScreenPoint burst, water;

	if (age < 0.0 || age > f->life * 1.55 + 2.45)
		return;
	burst = project(runtime, x, h, z, t);
	water = project(runtime, x, 0, z, t);
	if (water.y <= burst.y + 3.0)
		return;

	draw_reflected_burst_particles(runtime, f, age, t);
	draw_bloom_reflection(runtime, f, age, burst, water, near, t);
	draw_water_rings(runtime, f, age, t);
}
