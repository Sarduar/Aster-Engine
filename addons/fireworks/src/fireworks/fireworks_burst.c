#include "fireworks_internal.h"

static double
spark_hash(int index, int salt)
{
	unsigned int x = (unsigned int)index * 1664525u +
			 (unsigned int)salt * 1013904223u + 0x9e3779b9u;
	x ^= x >> 16;
	x *= 0x7feb352du;
	x ^= x >> 15;
	x *= 0x846ca68bu;
	x ^= x >> 16;
	return (double)(x & 0x00ffffffu) / 16777215.0;
}

static void
particle_position(FireworksRuntime *runtime,
		  const Firework *f,
		  int index,
		  int layer,
		  double age,
		  double *x,
		  double *height,
		  double *z,
		  double *light)
{
	/*
	 * Independent, seeded directions avoid the mathematically perfect
	 * spiral that made earlier bursts look like vector fireworks.
	 */
	double nz = 2.0 * spark_hash(index, layer + 41) - 1.0;
	double rr = sqrt(fmax(0.0, 1.0 - nz * nz));
	double phi = 2.0 * PI * spark_hash(index, layer + 83);
	double vx = rr * cos(phi), vy = rr * sin(phi), vz = nz;
	double yaw = .24 + .10 * sin(f->launch * .7 + age * .4);
	double pitch = -.16 + .07 * cos(f->launch * .4 + age * .5);
	double cy = cos(yaw), sy = sin(yaw), cp = cos(pitch), sp = sin(pitch);
	double rx, rz, ry, variation, speed, drag, gravity, d;
	double wind, turbulence, bend, crosswind;

	/*
	 * A ring shell is almost planar; other shells occupy a softly
	 * irregular spherical volume, which gives near and far stars genuine
	 * parallax.
	 */
	if (f->kind == FIREWORKS_KIND_RING) {
		double a = 2.0 * PI * spark_hash(index, layer + 127);
		vx = cos(a);
		vy = sin(a) * .98;
		vz = (spark_hash(index, layer + 151) - .5) * .08;
	}

	rx = vx * cy + vz * sy;
	rz = -vx * sy + vz * cy;
	ry = vy * cp - rz * sp;
	rz = vy * sp + rz * cp;

	variation = .58 + pow(spark_hash(index, layer + 173), .78) * .92;
	if (f->kind == FIREWORKS_KIND_PALM)
		variation *= .88 + .12 * cos(phi * 7.0);
	if (f->kind == FIREWORKS_KIND_DAHLIA)
		variation *= 1.06;

	speed = f->radius *
		(f->kind == FIREWORKS_KIND_WILLOW ? .72
		 : f->kind == FIREWORKS_KIND_RING ? .90
						  : .98) *
		variation;
	if (layer == 1)
		speed *= .30 + .42 * spark_hash(index, layer + 199);
	else if (layer == 2)
		speed *= .12 + .26 * spark_hash(index, layer + 211);
	else if (layer == 3)
		speed *= .10 + .16 * spark_hash(index, layer + 223);
	else if (layer >= 4)
		speed *= .06 + .10 * spark_hash(index, layer + 239);

	drag = f->kind == FIREWORKS_KIND_WILLOW ? .30
	       : f->kind == FIREWORKS_KIND_RING ? .68
						: .46;
	gravity = f->kind == FIREWORKS_KIND_WILLOW ? 78.0
		  : f->kind == FIREWORKS_KIND_PALM ? 82.0
		  : f->kind == FIREWORKS_KIND_RING ? 18.0
						   : 70.0;
	d = speed * (1.0 - exp(-drag * age)) / drag;
	wind = (2.0 + 1.2 * sin(f->launch * .4) +
		(spark_hash(index, layer + 251) - .5) * 2.2) *
		       age +
	       .12 * age * age;
	turbulence = (sin(age * 2.4 + index * .91) * 1.55 +
		      sin(age * 1.05 + index * .23) * .92) *
		     age;
	crosswind = (sin(age * 1.65 + index * 1.37) * .72 +
		     cos(age * 2.8 + index * .41) * .28) *
		    age * age * 1.7;
	bend = f->kind == FIREWORKS_KIND_PALM
		       ? sin(phi * 5.0 + age * 1.8) * age * 7.0
		       : sin(phi * 2.0 + index * .17) * age * age * 1.8;

	if (f->kind == FIREWORKS_KIND_WILLOW)
		ry -= .12 * age;
	*x = firework_x(runtime, f) + rx * d + wind + turbulence +
	     sin(phi) * bend;
	*height = firework_height(f) - (ry * d + .5 * gravity * age * age) +
		  crosswind;
	*z = firework_depth(f) +
	     rz * d * (f->kind == FIREWORKS_KIND_RING ? .90 : .86);
	*light = .66 + .24 * fmax(0.0, vx * (-.25) + vy * (-.25) + vz * .88) +
		 .10 * (.5 + .5 * sin(phi * 2.7 + age * 1.4));
}

static void
draw_particle_ring(FireworksRuntime *runtime,
		   const Firework *f,
		   double age,
		   int layer,
		   int count,
		   AsterColor color)
{
	int lake = fw_scene->city_band_count == 0;
	double life = f->life * (lake ? .96 : 1.28) * (layer ? .88 : 1.0);
	double near = firework_near_shadow(f);
	double far_haze =
		lake ? addon_clamp01((firework_depth(f) - 1500.0) / 6000.0) : 0.0;
	double dim = (1.0 - .14 * near) * (1.0 - .30 * far_haze);

	for (int i = 0; i < count; i++) {
		double x, h, z, tx, th, tz, light, tl;
		int willow = f->kind == FIREWORKS_KIND_WILLOW;
		double trail = (willow ? 1.02 : (lake ? .58 : .72)) +
			       (willow ? (lake ? .24 : .32)
					: (lake ? .20 : .24)) *
				       addon_noise(i, layer + 121);
		double burn = life * (.88 + .20 * addon_noise(i, layer + 137));
		double tail = (lake ? .70 : .72) +
			      (lake ? .24 : .34) * addon_noise(i, layer + 143);
		double start = fmax(0.0, age - trail);
		double fadeout = age > burn * .72
					 ? exp(-(age - burn * .72) / tail)
					 : 1.0;
		double flicker =
			.82 +
			.18 * (.5 + .5 * sin(age * (14 + addon_noise(i, layer + 151) *
								 12) +
					     i * 3.7));
		double heat = addon_clamp01(age / (burn * .24)),
		       cool = addon_clamp01((age / burn - .64) / .36);
		AsterColor c = aster_color_lerp(
			aster_color_lerp(f->hot, color, heat), f->accent, cool * .38);
		if (lake && far_haze > 0.0)
			c = aster_color_lerp(c, C(205, 218, 239), far_haze * .10);
		double alpha = fadeout * flicker *
			       (.82 + .18 * addon_noise(i, layer + 90)) * dim;
		AsterColor ember = aster_color_lerp(
			c, f->hot, .12 + .08 * addon_noise(i, layer + 155));
		ScreenPoint p;

		if (age < 0.0 || age > burn + tail * 1.55)
			continue;
		particle_position(
			runtime, f, i, layer, age, &x, &h, &z, &light);
		particle_position(
			runtime, f, i, layer, start, &tx, &th, &tz, &tl);
		/*
		 * Keep the shell's saturated hue; only the physical light term
		 * shifts the spark slightly toward a hot white core.
		 */
		c = aster_color_lerp(c, f->hot, .10 + .12 * light);
		if (lake)
			c = aster_color_lerp(c,
				f->accent,
				(addon_noise(i, layer + 161) - .5) * .20);
		if (willow) {
			h -= sin(age * 4.1 + i * .7) * age * 4.2;
			th -= sin(start * 4.1 + i * .7) * start * 4.2;
		}

		p = project(runtime, x, h, z, frame_time);
		{
			double close = 1.0 / (1.0 + p.s * .42);
			double sparkle_scale = .56 + .44 * close;
			double lx = tx, lh = th, lz = tz;

			for (int seg = 1; seg <= 6; ++seg) {
				double qtime = start +
					       (age - start) * seg / 6.0,
				       xx, hh, zz, ll,
				       part = seg / 6.0;
				AsterColor tailc = aster_color_lerp(f->accent, c, part);
				ScreenPoint a, b;

				particle_position(runtime,
						  f,
						  i,
						  layer,
						  qtime,
						  &xx,
						  &hh,
						  &zz,
						  &ll);
				if (willow)
					hh -= sin(qtime * 4.1 + i * .7) *
					      qtime * 4.2;
				a = project(runtime, lx, lh, lz, frame_time);
				b = project(runtime, xx, hh, zz, frame_time);
				if (lake) {
					/*
					 * A soft aureole sits under the bright
					 * filament. Sampling along the curved
					 * path avoids the rigid, identical
					 * spokes of the earlier vector-only
					 * burst.
					 */
					if ((seg & 1) == 0) {
						double mx = (a.x + b.x) * .5,
						       my = (a.y + b.y) * .5;
						img_glow(
							aster_vec2(mx, my),
							(1.7 +
							 .8 * addon_noise(i,
								    layer + seg +
									    171)) *
								p.s,
							addon_fade(tailc,
							     alpha * .12 *
								     part * ll *
								     sparkle_scale));
					}
					img_line(
						aster_vec2(a.x, a.y),
						aster_vec2(b.x, b.y),
						addon_fade(tailc,
						     alpha *
							     (.10 +
							      .88 * pow(part,
									1.55)) *
							     ll *
							     sparkle_scale),
						1);
				} else {
					img_line(aster_vec2(a.x, a.y),
						 aster_vec2(b.x, b.y),
						 addon_fade(tailc,
						      alpha *
							      (.20 +
							       .72 * part) *
							      ll *
							      sparkle_scale),
						 p.s > .48 ? 2 : 1);
				}
				lx = xx;
				lh = hh;
				lz = zz;
			}

			if (lake) {
				double head =
					(.66 +
					 1.95 * pow(addon_noise(i, layer + 5), 1.7)) *
					p.s;
				double halo =
					(6.0 + 5.5 * addon_noise(i, layer + 9)) * p.s;
				img_glow(aster_vec2(p.x, p.y),
					 halo,
					 addon_fade(ember,
					      alpha * (.25 + .16 * light)));
				img_fillcircle(addon_fade(c, alpha * .98 * light),
					       aster_vec2(p.x, p.y),
					       fmax(.62, head));
				img_fillcircle(
					addon_fade(f->hot, alpha * .88 * light),
					aster_vec2(p.x, p.y),
					fmax(.34, head * .34));

				/*
				 * A few stars shed tiny side sparks as their
				 * glowing grains cool, rather than ending in
				 * identical round dots.
				 */
				if (i % 9 == 0 && age > .24 &&
				    age < burn * .82) {
					for (int branch = 0; branch < 3;
					     branch++) {
						double angle =
							i * 2.399963 +
							branch * 2.71 +
							age * (branch ? -1.7
								      : 1.3);
						double length =
							(3.0 +
							 6.5 * addon_noise(i + branch,
								     layer + 181)) *
							p.s;
						double ex = p.x +
							    cos(angle) * length;
						double ey =
							p.y + sin(angle) *
								      length *
								      .72;
						AsterColor shard =
							aster_color_lerp(c, f->hot, .32);
						img_line(aster_vec2(p.x, p.y),
							 aster_vec2(ex, ey),
							 addon_fade(shard,
							      alpha * .46 *
								      light),
							 1);
						img_fillcircle(
							addon_fade(shard,
							     alpha * .74 *
								     light),
							aster_vec2(ex, ey),
							.56 * p.s);
					}
				}
			} else {
				img_glow(aster_vec2(p.x, p.y),
					 fmax(0.0, 2.4 * p.s),
					 addon_fade(ember, alpha * .19 * light));
				img_fillcircle(
					addon_fade(c, alpha * .96 * light),
					aster_vec2(p.x, p.y),
					(1.72 + addon_noise(i, layer + 5) * .88) *
						p.s);
				img_fillcircle(
					addon_fade(f->hot, alpha * .92 * light),
					aster_vec2(p.x, p.y),
					.62 * p.s);
			}
			if (i % 11 == 0 && age > .20 && age < burn * .78) {
				double tw = (1.1 + addon_noise(i, layer + 8) * 1.4) *
					    p.s * sparkle_scale;
				double ang = i * 5.11 + age * 7.4;
				img_line(aster_vec2(p.x - cos(ang) * tw,
						    p.y - sin(ang) * tw),
					 aster_vec2(p.x + cos(ang) * tw,
						    p.y + sin(ang) * tw),
					 addon_fade(aster_color_lerp(f->accent, ember, .54),
					      alpha * .11 * light *
						      sparkle_scale),
					 1);
			}
		}
	}
}

static void
draw_crackle(FireworksRuntime *runtime, const Firework *f, double age)
{
	double fade_start =
		f->life * (fw_scene->city_band_count == 0 ? .54 : .66);
	double fadeout =
		age > fade_start ? exp(-(age - fade_start) / 1.15) : 1.0;

	if (age < .30 ||
	    age > f->life * (fw_scene->city_band_count == 0 ? 1.12 : 1.30) +
			    (fw_scene->city_band_count == 0 ? .72 : 1.55))
		return;
	for (int i = 0; i < (fw_scene->city_band_count == 0 ? 46 : 38); i++) {
		double x, h, z, light,
			blink = .5 + .5 * sin(age * 21 + i * 4.4);
		ScreenPoint p;

		particle_position(runtime,
				  f,
				  i,
				  4,
				  age,
				  &x,
				  &h,
				  &z,
				  &light);
		p = project(runtime, x, h, z, frame_time);
		if (blink > .57) {
			img_glow(aster_vec2(p.x, p.y),
				 2.2 * p.s,
				 addon_fade(f->hot, fadeout * blink * light * .42));
			img_fillcircle(addon_fade(f->hot, fadeout * blink * light),
				       aster_vec2(p.x, p.y),
				       (0.9 + blink) * p.s);
			img_line(aster_vec2(p.x - 1.4 * p.s, p.y - .7 * p.s),
				 aster_vec2(p.x + 1.4 * p.s, p.y + .7 * p.s),
				 addon_fade(f->accent, fadeout * blink * .52 * light),
				 1);
		}
	}
}

static ScreenPoint
project_water_reflection(
	FireworksRuntime *runtime, double x, double height, double z, double t)
{
	ScreenPoint water = project(runtime, x, 0.0, z, t);
	ScreenPoint reflected = project(runtime, x, -height, z, t);
	double depth = fmax(0.0, reflected.y - water.y);
	double phase = t * 2.4 + x * .018 + z * .001 + depth * .035;

	reflected.x += sin(phase) * fmin(5.5, .7 + depth * .018);
	reflected.y += .24 * sin(phase * 1.31);
	return reflected;
}

static void
draw_reflected_particle_ring(FireworksRuntime *runtime,
			     const Firework *f,
			     double age,
			     int layer,
			     int count,
			     AsterColor color,
			     double t)
{
	int lake = fw_scene->city_band_count == 0;
	double life = f->life * (lake ? .96 : 1.28) * (layer ? .88 : 1.0);
	double near = firework_near_shadow(f);
	double far_haze =
		lake ? addon_clamp01((firework_depth(f) - 1500.0) / 6000.0) : 0.0;
	double dim = (1.0 - .14 * near) * (1.0 - .30 * far_haze);

	for (int i = 0; i < count; i++) {
		double x, h, z, light;
		int willow = f->kind == FIREWORKS_KIND_WILLOW;
		double trail = (willow ? 1.02 : (lake ? .58 : .72)) +
			       (willow ? (lake ? .24 : .32)
					: (lake ? .20 : .24)) *
				       addon_noise(i, layer + 121);
		double burn = life * (.88 + .20 * addon_noise(i, layer + 137));
		double tail = (lake ? .70 : .72) +
			      (lake ? .24 : .34) * addon_noise(i, layer + 143);
		double start = fmax(0.0, age - trail);
		double fadeout = age > burn * .72
					 ? exp(-(age - burn * .72) / tail)
					 : 1.0;
		double flicker =
			.82 +
			.18 * (.5 + .5 * sin(age * (14 + addon_noise(i, layer + 151) *
								 12) +
					     i * 3.7));
		double heat = addon_clamp01(age / (burn * .24));
		double cool = addon_clamp01((age / burn - .64) / .36);
		double tx, th, tz, tl;
		double depth, alpha;
		AsterColor c = aster_color_lerp(
			aster_color_lerp(f->hot, color, heat), f->accent, cool * .38);
		ScreenPoint p;

		if (age < 0.0 || age > burn + tail * 1.55)
			continue;
		particle_position(
			runtime, f, i, layer, age, &x, &h, &z, &light);
		particle_position(
			runtime, f, i, layer, start, &tx, &th, &tz, &tl);
		if (willow) {
			h -= sin(age * 4.1 + i * .7) * age * 4.2;
			th -= sin(start * 4.1 + i * .7) * start * 4.2;
		}
		if (h <= 0.0)
			continue;

		p = project_water_reflection(runtime, x, h, z, t);
		depth = fmax(0.0, p.y - project(runtime, x, 0.0, z, t).y);
		alpha = fadeout * flicker * (.82 + .18 * addon_noise(i, layer + 90)) *
			dim * .34 * exp(-depth / 900.0);
		if (alpha < .008)
			continue;

		if (lake && far_haze > 0.0)
			c = aster_color_lerp(c, C(205, 218, 239), far_haze * .10);
		c = aster_color_lerp(c, f->hot, .10 + .12 * light);
		if (lake)
			c = aster_color_lerp(c,
				f->accent,
				(addon_noise(i, layer + 161) - .5) * .20);
		c = aster_color_lerp(c, C(78, 116, 169), .22);

		{
			double lx = tx, lh = th, lz = tz;
			double close = 1.0 / (1.0 + p.s * .42);
			double sparkle_scale = .56 + .44 * close;

			for (int seg = 1; seg <= 4; ++seg) {
				double qtime =
					start + (age - start) * seg / 4.0;
				double xx, hh, zz, ll,
					part = seg / 4.0;

				particle_position(runtime,
						  f,
						  i,
						  layer,
						  qtime,
						  &xx,
						  &hh,
						  &zz,
						  &ll);
				if (willow)
					hh -= sin(qtime * 4.1 + i * .7) *
					      qtime * 4.2;
				if (lh > 0.0 && hh > 0.0) {
					ScreenPoint a =
						project_water_reflection(
							runtime, lx, lh, lz, t);
					ScreenPoint b =
						project_water_reflection(
							runtime, xx, hh, zz, t);
					AsterColor tailc =
						aster_color_lerp(f->accent, c, part);
					double segment_alpha =
						alpha *
						(.12 + .76 * pow(part, 1.55)) *
						ll * sparkle_scale;
					img_line(aster_vec2(a.x, a.y),
						 aster_vec2(b.x, b.y),
						 addon_fade(tailc, segment_alpha),
						 1);
				}
				lx = xx;
				lh = hh;
				lz = zz;
			}
		}

		if ((i & 3) == 0) {
			img_glow(aster_vec2(p.x, p.y),
				 1.8 * p.s,
				 addon_fade(c, alpha * .18 * light));
		}
		img_fillcircle(addon_fade(c, alpha * .72 * light),
			       aster_vec2(p.x, p.y),
			       fmax(.45, .76 * p.s));
	}
}

static void
draw_reflected_crackle(FireworksRuntime *runtime,
		       const Firework *f,
		       double age,
		       double t)
{
	bool lake = fw_scene->city_band_count == 0;
	double fade_start = f->life * (lake ? .54 : .66);
	double fadeout =
		age > fade_start ? exp(-(age - fade_start) / 1.15) : 1.0;
	int count = lake ? 46 : 38;

	if (age < .30 ||
	    age > f->life * (lake ? 1.12 : 1.30) + (lake ? .72 : 1.55))
		return;
	for (int i = 0; i < count; i++) {
		double x, h, z, light;
		double blink = .5 + .5 * sin(age * 21 + i * 4.4);
		ScreenPoint p;

		if (blink <= .57)
			continue;
		particle_position(
			runtime, f, i, 4, age, &x, &h, &z, &light);
		if (h <= 0.0)
			continue;
		p = project_water_reflection(runtime, x, h, z, t);
		img_glow(aster_vec2(p.x, p.y),
			 1.7 * p.s,
			 addon_fade(f->hot, fadeout * blink * light * .16));
		img_fillcircle(addon_fade(f->hot, fadeout * blink * light * .30),
			       aster_vec2(p.x, p.y),
			       fmax(.4, .65 * p.s));
	}
}

void
draw_reflected_burst_particles(FireworksRuntime *runtime,
			       const Firework *f,
			       double age,
			       double t)
{
	if (age < 0.0 || age > f->life * 1.55 + 2.45)
		return;

	draw_reflected_particle_ring(runtime, f, age, 0, f->count, f->main, t);
	if (fw_scene->city_band_count == 0) {
		if (f->kind == FIREWORKS_KIND_CHRYSANTHEMUM ||
		    f->kind == FIREWORKS_KIND_PEONY ||
		    f->kind == FIREWORKS_KIND_BROCADE) {
			draw_reflected_particle_ring(
				runtime, f, age, 1, f->count / 3, f->accent, t);
			if (f->kind != FIREWORKS_KIND_PEONY)
				draw_reflected_particle_ring(runtime,
							     f,
							     age,
							     2,
							     f->count / 5,
							     f->hot,
							     t);
		}
		if (f->kind == FIREWORKS_KIND_CHRYSANTHEMUM ||
		    f->kind == FIREWORKS_KIND_WILLOW ||
		    f->kind == FIREWORKS_KIND_BROCADE) {
			draw_reflected_crackle(runtime, f, age, t);
		}
	} else {
		if (f->kind == FIREWORKS_KIND_CHRYSANTHEMUM ||
		    f->kind == FIREWORKS_KIND_PEONY ||
		    f->kind == FIREWORKS_KIND_RING) {
			draw_reflected_particle_ring(
				runtime, f, age, 1, f->count / 2, f->accent, t);
			draw_reflected_particle_ring(
				runtime, f, age, 2, f->count / 4, f->hot, t);
			if (f->kind != FIREWORKS_KIND_RING)
				draw_reflected_particle_ring(runtime,
							     f,
							     age,
							     3,
							     f->count / 8,
							     f->hot,
							     t);
			draw_reflected_particle_ring(
				runtime, f, age, 4, f->count / 5, f->hot, t);
		}
		if (f->kind == FIREWORKS_KIND_WILLOW ||
		    f->kind == FIREWORKS_KIND_CHRYSANTHEMUM ||
		    f->kind == FIREWORKS_KIND_BROCADE) {
			draw_reflected_crackle(runtime, f, age, t);
		}
		if (f->kind == FIREWORKS_KIND_WILLOW)
			draw_reflected_particle_ring(runtime,
						     f,
						     age,
						     4,
						     f->count / 18,
						     f->accent,
						     t);
		if (f->kind == FIREWORKS_KIND_PALM ||
		    f->kind == FIREWORKS_KIND_DAHLIA) {
			draw_reflected_particle_ring(runtime,
						     f,
						     age,
						     4,
						     f->count / 12,
						     f->accent,
						     t);
		}
	}
}

void
draw_burst(FireworksRuntime *runtime, const Firework *f, double t)
{
	double age = t - (f->launch + f->flight), z = firework_depth(f),
	       x = firework_x(runtime, f);
	double h = firework_height(f), flash, near = firework_near_shadow(f);
	ScreenPoint p;

	if (age < 0.0 || age > f->life * 1.55 + 2.45)
		return;
	p = project(runtime, x, h, z, t);
	/* The smoke veil belongs behind the bright shell, not over the sparks.
	 */
	draw_smoke(runtime, f, age);
	if (age <= f->life * 1.10) {
		double bloom = addon_clamp01(1.0 - age / (.18 + f->life * .05));
		AsterColor halo =
			aster_color_lerp(aster_color_lerp(f->main, C(255, 247, 232), .34 + .12 * bloom),
			    C(20, 22, 30),
			    .14 * near);
		img_glow(aster_vec2(p.x, p.y),
			 (fw_scene->city_band_count == 0 ? 40 : 38) * p.s,
			 addon_fade(halo,
			      bloom * (fw_scene->city_band_count == 0 ? .15
								      : .10)));
		img_radial(
			aster_vec2(p.x, p.y),
			(fw_scene->city_band_count == 0 ? 34 : 31) * p.s,
			addon_fade(f->main,
			     bloom * (fw_scene->city_band_count == 0 ? .052
								     : .028)),
			addon_fade(f->main, 0));
	}
	if (age <= f->life) {
		double envelope =
			addon_clamp01(age / .10) * addon_clamp01((f->life - age) / .72);
		if (fw_scene->city_band_count > 0) {
			glow3(runtime,
			      x * .82,
			      220,
			      z + 1500,
			      f->radius * .72,
			      addon_fade(f->main, envelope * .035),
			      t);
		}
		flash = addon_clamp01(1.0 - age / .24);
		if (flash > 0.0) {
			img_glow(aster_vec2(p.x, p.y),
				 (14 + age * 44) * p.s,
				 addon_fade(aster_color_lerp(f->hot, C(10, 12, 18), .14 * near),
				      flash * (.34 - .04 * near)));
			img_radial(aster_vec2(p.x, p.y),
				   (12 + age * 48) * p.s,
				   addon_fade(aster_color_lerp(f->hot, C(18, 20, 26), .16 * near),
					flash * (.22 - .02 * near)),
				   addon_fade(f->main, 0));
			img_fillcircle(addon_fade(aster_color_lerp(C(255, 255, 248),
						C(230, 232, 238),
						.18 * near),
					    flash * (1.0 - .10 * near)),
				       aster_vec2(p.x, p.y),
				       (2.8 + flash * 4.5) * p.s);
		}
		if (fw_scene->city_band_count > 0) {
			double volume = addon_clamp01(age / .12) *
					addon_clamp01((f->life - age) / .85);
			img_radial(aster_vec2(p.x, p.y + f->radius * .06 * p.s),
				   f->radius * .78 * p.s,
				   addon_fade(f->main, volume * .018),
				   addon_fade(f->main, 0));
			img_radial(aster_vec2(p.x - f->radius * .12 * p.s,
					      p.y - f->radius * .08 * p.s),
				   f->radius * .48 * p.s,
				   addon_fade(f->accent, volume * .007),
				   addon_fade(f->accent, 0));
		}
	}
	if (age <= f->life * 1.55 + 2.45) {
		draw_particle_ring(runtime, f, age, 0, f->count, f->main);
		if (f->kind == FIREWORKS_KIND_CROSSETTE && age > .34 &&
		    age < 1.55) {
			for (int i = 0; i < f->count; i += 6) {
				double px, ph, pz, pl,
					a = i * 2.399963 + age * 1.7;
				ScreenPoint q;
				particle_position(runtime,
						  f,
						  i,
						  0,
						  age,
						  &px,
						  &ph,
						  &pz,
						  &pl);
				q = project(runtime, px, ph, pz, t);
				img_glow(aster_vec2(q.x, q.y),
					 4 * q.s,
					 addon_fade(f->hot, .58 * pl));
				img_line(aster_vec2(q.x, q.y),
					 aster_vec2(q.x + cos(a) * 8 * q.s,
						    q.y - sin(a) * 8 * q.s),
					 addon_fade(f->hot, .72 * pl),
					 1);
				img_fillcircle(
					addon_fade(f->hot, .86 * pl),
					aster_vec2(q.x + cos(a) * 8 * q.s,
						   q.y - sin(a) * 8 * q.s),
					1.1 * q.s);
			}
		}
		if (fw_scene->city_band_count == 0) {
			/*
			 * Two offset star clouds fill the shell's core without
			 * producing the perfect nested rings seen in the
			 * previous renderer.
			 */
			if (f->kind == FIREWORKS_KIND_CHRYSANTHEMUM ||
			    f->kind == FIREWORKS_KIND_PEONY ||
			    f->kind == FIREWORKS_KIND_BROCADE) {
				draw_particle_ring(runtime,
						   f,
						   age,
						   1,
						   f->count / 3,
						   f->accent);
				if (f->kind != FIREWORKS_KIND_PEONY)
					draw_particle_ring(runtime,
							   f,
							   age,
							   2,
							   f->count / 5,
							   f->hot);
			}
			if (f->kind == FIREWORKS_KIND_CHRYSANTHEMUM ||
			    f->kind == FIREWORKS_KIND_WILLOW ||
			    f->kind == FIREWORKS_KIND_BROCADE)
				draw_crackle(runtime, f, age);
		} else {
			if (f->kind == FIREWORKS_KIND_CHRYSANTHEMUM ||
			    f->kind == FIREWORKS_KIND_PEONY ||
			    f->kind == FIREWORKS_KIND_RING) {
				draw_particle_ring(runtime,
						   f,
						   age,
						   1,
						   f->count / 2,
						   f->accent);
				draw_particle_ring(runtime,
						   f,
						   age,
						   2,
						   f->count / 4,
						   f->hot);
				if (f->kind != FIREWORKS_KIND_RING)
					draw_particle_ring(runtime,
							   f,
							   age,
							   3,
							   f->count / 8,
							   f->hot);
				draw_particle_ring(runtime,
						   f,
						   age,
						   4,
						   f->count / 5,
						   f->hot);
			}
			if (f->kind == FIREWORKS_KIND_WILLOW ||
			    f->kind == FIREWORKS_KIND_CHRYSANTHEMUM ||
			    f->kind == FIREWORKS_KIND_BROCADE)
				draw_crackle(runtime, f, age);
			if (f->kind == FIREWORKS_KIND_WILLOW)
				draw_particle_ring(runtime,
						   f,
						   age,
						   4,
						   f->count / 18,
						   f->accent);
			if (f->kind == FIREWORKS_KIND_PALM ||
			    f->kind == FIREWORKS_KIND_DAHLIA)
				draw_particle_ring(runtime,
						   f,
						   age,
						   4,
						   f->count / 12,
						   f->accent);
		}
	}
}
