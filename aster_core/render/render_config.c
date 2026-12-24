#include "aster.h"
#include "render_config_internal.h"
#include <limits.h>
#include <math.h>

/* Colour conversion and render-configuration helpers. */

int
aster_frames_from_duration(double seconds, int fps)
{
	double frame_value;

	frame_value = seconds * (double)fps;
	if (frame_value >= (double)INT_MAX - 0.5)
		return INT_MAX;
	if (frame_value < 0.5)
		return 1;
	return (int)floor(frame_value + 0.5);
}

/* Colour and timeline configuration API. */

static int
clamp_colour_channel(int value)
{
	return value < 0 ? 0 : value > 255 ? 255 : value;
}

AsterColor
aster_rgb(int r, int g, int b)
{
	return (AsterColor){(unsigned char)clamp_colour_channel(r),
			    (unsigned char)clamp_colour_channel(g),
			    (unsigned char)clamp_colour_channel(b),
			    255};
}

AsterColor
aster_rgba(int r, int g, int b, int a)
{
	AsterColor c = aster_rgb(r, g, b);
	c.a = (unsigned char)clamp_colour_channel(a);
	return c;
}

AsterConfig
aster_default_config(void)
{
	return (AsterConfig){.fps = 25,
			     .frame_count = 400,
			     .start_frame = 0u,
			     .focal = 720.0,
			     .camera_x = 0.0,
			     .camera_y = 0.0,
			     .clear = {2u, 4u, 12u, 255u},
			     .width = 1280u,
			     .height = 720u,
			     .duration_seconds = 0.0};
}

AsterConfig
aster_config_make(size_t width, size_t height, int fps, double duration_seconds)
{
	AsterConfig cfg = aster_default_config();
	aster_config_set_resolution(&cfg, width, height);
	aster_config_set_fps(&cfg, fps);
	aster_config_set_duration(&cfg, duration_seconds);
	return cfg;
}

void
aster_config_set_resolution(AsterConfig *config, size_t width, size_t height)
{
	if (config == NULL)
		return;
	if (width > 0u)
		config->width = width;
	if (height > 0u)
		config->height = height;
}

void
aster_config_set_fps(AsterConfig *config, int fps)
{
	if (config == NULL || fps < 1)
		return;
	config->fps = fps;
	if (config->duration_seconds > 0.0 &&
	    isfinite(config->duration_seconds)) {
		config->frame_count = aster_frames_from_duration(
			config->duration_seconds, fps);
	}
}

void
aster_config_set_duration(AsterConfig *config, double seconds)
{
	if (config == NULL || !isfinite(seconds) || seconds <= 0.0)
		return;
	config->duration_seconds = seconds;
	if (config->fps >= 1) {
		config->frame_count =
			aster_frames_from_duration(seconds, config->fps);
	}
}
