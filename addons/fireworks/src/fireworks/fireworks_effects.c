#include "fireworks_internal.h"

static void
collect_fire_lights(FireworksRuntime *runtime, double t)
{
	size_t n = fw_firework_count;
	fire_light_count = 0;

	for (size_t i = 0; i < n && fire_light_count < 32; i++) {
		const Firework *f = &fw_fireworks[i];
		double age = t - (f->launch + f->flight);
		double power = 0.0;
		double h = firework_height(f);
		FireLight *l;

		if (t < f->launch || age > f->life * 1.45 + 2.20)
			continue;
		if (age < 0.0) {
			double u = addon_clamp01((t - f->launch) / f->flight);
			double e = 1.0 - (1.0 - u) * (1.0 - u);
			h *= e;
			power = .10 + .12 * sin(PI * u);
		} else {
			double fadeout =
				age > f->life * .68
					? exp(-(age - f->life * .68) / 1.75)
					: 1.0;
			power = (.70 * exp(-age * .34) +
				 .22 * exp(-age * 1.55)) *
				fadeout;
		}
		if (power < .018)
			continue;

		l = &fire_lights[fire_light_count++];
		l->x = firework_x(runtime, f);
		l->h = h;
		l->z = firework_depth(f);
		l->power = power;
		l->radius = 1900.0 + f->radius * 3.2;
		l->color = aster_color_lerp(f->main, f->hot, .28);
	}
}

static void
fireworks_draw(FireworksRuntime *runtime, double t)
{
	size_t n = fw_firework_count;

	if (!isfinite(t))
		return;
	frame_time = t;
	collect_fire_lights(runtime, t);
	draw_city_lighting(runtime, t);
	for (size_t i = 0; i < n; i++) {
		const Firework *f = &fw_fireworks[i];
		if (t >= f->launch && t < f->launch + f->flight)
			draw_rocket(runtime, f, t);
	}
	for (size_t i = 0; i < n; i++)
		draw_burst(runtime, &fw_fireworks[i], t);
	for (size_t i = 0; i < n; i++)
		draw_reflection(runtime, &fw_fireworks[i], t);
	draw_water_firelight(runtime, t);
}

void
fireworks_draw_fireworks(FireworksRuntime *runtime, double t)
{
	fireworks_draw(runtime, t);
}
