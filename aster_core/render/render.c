#include "context/context_internal.h"
#include "render/render_config_internal.h"
#include "render/render_internal.h"
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Frame orchestration and callback delivery. */

size_t
aster_context_width(const AsterContext *context)
{
	return aster_render_width(context);
}
size_t
aster_context_height(const AsterContext *context)
{
	return aster_render_height(context);
}
AsterResult
aster_frame_get_info(const AsterFrame *frame, AsterFrameInfo *out_info)
{
	if (frame == NULL || out_info == NULL)
		return ASTER_ERROR_ARGUMENT;
	*out_info = (AsterFrameInfo){
		.time = frame->time,
		.duration = frame->duration,
		.progress = frame->total_frames > 1u
				    ? (double)frame->frame_index /
					      (double)(frame->total_frames - 1u)
				    : 0.0,
		.index = frame->frame_index,
		.count = frame->total_frames};
	return ASTER_OK;
}

static AsterResult
validate_config(const AsterConfig *config, size_t *out_total_frames)
{
	size_t total;
	if (config->fps < 1 || !isfinite(config->focal) ||
	    config->focal <= 0.0 || !isfinite(config->camera_x) ||
	    !isfinite(config->camera_y) || config->width == 0u ||
	    config->height == 0u) {
		return ASTER_ERROR_CONFIG;
	}
	if (config->duration_seconds < 0.0 ||
	    !isfinite(config->duration_seconds)) {
		return ASTER_ERROR_CONFIG;
	}
	total = config->duration_seconds > 0.0
		? (size_t)aster_frames_from_duration(config->duration_seconds,
							 config->fps)
		: config->frame_count > 0 ? (size_t)config->frame_count : 0u;
	if (total == 0u ||
	    total - 1u > (size_t)(UINT_MAX - config->start_frame)) {
		return ASTER_ERROR_CONFIG;
	}
	if (config->width > SIZE_MAX / ASTER_RENDER_SCALE ||
	    config->height > SIZE_MAX / ASTER_RENDER_SCALE ||
	    config->width > (size_t)INT_MAX / ASTER_RENDER_SCALE ||
	    config->height > (size_t)INT_MAX / ASTER_RENDER_SCALE) {
		return ASTER_ERROR_LIMIT;
	}
	*out_total_frames = total;
	return ASTER_OK;
}

static AsterResult
callback_result(AsterResult result)
{
	return result >= ASTER_ERROR_STATE && result <= ASTER_OK
		       ? result
		       : ASTER_ERROR_CALLBACK;
}

static AsterResult
render_step(AsterContext *context,
	    const AsterConfig *config,
	    AsterFrame *frame,
	    AsterCalculateFn calculate,
	    void *userdata,
	    size_t step,
	    unsigned frame_number,
	    AsterFrameCallback frame_callback,
	    void *frame_userdata)
{
	AsterResult result;

	frame->count = 0u;
	frame->status = ASTER_OK;
	frame->frame_index = step;
	frame->time = (double)frame_number / (double)config->fps;

	img_clear(context, config->clear);
	result = calculate(context, frame, frame->time, userdata);
	if (frame->status != ASTER_OK)
		return frame->status;
	if (result != ASTER_OK)
		return callback_result(result);

	result = aster_render_particles(context, config, frame);
	if (result != ASTER_OK)
		return result;
	if (frame_callback != NULL) {
		AsterImageView view;
		result = image_resolve(context, &view);
		if (result != ASTER_OK)
			return result;
		view.frame_index = step;
		view.frame_count = frame->total_frames;
		view.frame_number = frame_number;
		view.time = frame->time;
		view.duration = frame->duration;
		result = frame_callback(&view, frame_userdata);
		if (result != ASTER_OK)
			return callback_result(result);
	}
	return ASTER_OK;
}

AsterResult
aster_render_frames(const AsterConfig *config,
		    AsterCalculateFn calculate,
		    void *userdata,
		    AsterFrameCallback frame_callback,
		    void *frame_userdata)
{
	AsterConfig defaults;
	AsterFrame frame;
	AsterContext context;
	AsterResult result;
	size_t total_frames = 0u;

	if (calculate == NULL)
		return ASTER_ERROR_ARGUMENT;
	if (config == NULL) {
		defaults = aster_default_config();
		config = &defaults;
	}

	result = validate_config(config, &total_frames);
	if (result != ASTER_OK)
		return result;

	aster_context_init(&context, NULL);

	context.render_width = config->width;
	context.render_height = config->height;

	memset(&frame, 0, sizeof(frame));
	frame.capacity = ASTER_INITIAL_PARTICLE_CAPACITY;
	frame.particles = (AsterParticle *)malloc(frame.capacity *
						  sizeof(*frame.particles));
	if (frame.particles == NULL) {
		result = ASTER_ERROR_MEMORY;
		goto cleanup;
	}
	frame.total_frames = total_frames;
	frame.duration = (double)total_frames / (double)config->fps;
	frame.status = ASTER_OK;

	result = surface_init(&context);
	if (result != ASTER_OK)
		goto cleanup;

	if (frame_callback != NULL) {
		result = image_init(&context);
		if (result != ASTER_OK)
			goto cleanup;
	}

	for (size_t step = 0u; step < total_frames; ++step) {
		unsigned frame_number = config->start_frame + (unsigned)step;
		result = render_step(&context,
				     config,
				     &frame,
				     calculate,
				     userdata,
				     step,
				     frame_number,
				     frame_callback,
				     frame_userdata);
		if (result != ASTER_OK)
			break;
	}

cleanup:
	free(frame.particles);
	aster_context_cleanup(&context);
	return result;
}

AsterResult
aster_render(const AsterConfig *config,
	     AsterCalculateFn calculate,
	     void *userdata)
{
	return aster_render_frames(config, calculate, userdata, NULL, NULL);
}

const char *
aster_result_string(AsterResult result)
{
	switch (result) {
	case ASTER_OK:
		return "success";
	case ASTER_ERROR_ARGUMENT:
		return "invalid argument";
	case ASTER_ERROR_CONFIG:
		return "invalid render configuration";
	case ASTER_ERROR_MEMORY:
		return "memory allocation failed";
	case ASTER_ERROR_LIMIT:
		return "configured or requested limit exceeded";
	case ASTER_ERROR_IO:
		return "image output failed";
	case ASTER_ERROR_CALLBACK:
		return "callback returned an invalid status";
	case ASTER_ERROR_STATE:
		return "operation is invalid in the current state";
	default:
		return "unknown error";
	}
}
