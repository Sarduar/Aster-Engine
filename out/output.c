#include "out_internal.h"
#include <stdlib.h>
#include <string.h>

static bool
valid_format(AsterOutputFormat format)
{
	return format == ASTER_OUTPUT_PPM || format == ASTER_OUTPUT_GIF;
}

static AsterResult
copy_output_path(AsterOutput *output, const char *path)
{
	size_t length;

	if (path == NULL || path[0] == '\0')
		return ASTER_OK;

	length = strlen(path);

	output->path = (char *)malloc(length + 1u);
	if (output->path == NULL)
		return ASTER_ERROR_MEMORY;

	memcpy(output->path, path, length + 1u);
	return ASTER_OK;
}

static AsterResult
init_gif_workspace(AsterOutput *output)
{
	const size_t histogram_bytes =
		ASTER_GIF_HISTOGRAM_SIZE * sizeof(*output->gif_histogram);
	const size_t lookup_bytes =
		ASTER_GIF_HISTOGRAM_SIZE * sizeof(*output->gif_lookup);
	size_t workspace_bytes;

	if (histogram_bytes > SIZE_MAX - lookup_bytes)
		return ASTER_ERROR_LIMIT;

	workspace_bytes = histogram_bytes + lookup_bytes;
	output->gif_workspace = malloc(workspace_bytes);
	if (output->gif_workspace == NULL)
		return ASTER_ERROR_MEMORY;

	output->gif_histogram = (uint32_t *)output->gif_workspace;
	output->gif_lookup =
		(unsigned char *)output->gif_workspace + histogram_bytes;
	return ASTER_OK;
}

static void
release_output(AsterOutput *output)
{
	if (output == NULL)
		return;
	free(output->gif_workspace);
	free(output->path);
	free(output);
}

AsterOutputConfig
aster_output_config_make(AsterOutputFormat format, const char *path, int fps)
{
	AsterOutputConfig config;
	config.format = format;
	config.path = path;
	config.fps = fps > 0 ? fps : 25;
	return config;
}

AsterResult
aster_output_create_ex(const AsterOutputConfig *config,
		       size_t width,
		       size_t height,
		       AsterOutput **out_output)
{
	AsterOutput *output;
	size_t pixel_count;
	AsterResult result;

	if (out_output == NULL)
		return ASTER_ERROR_ARGUMENT;
	*out_output = NULL;

	if (config == NULL || !valid_format(config->format) || width == 0u ||
	    height == 0u) {
		return ASTER_ERROR_ARGUMENT;
	}
	if (width > SIZE_MAX / height || width > SIZE_MAX / 3u)
		return ASTER_ERROR_LIMIT;

	pixel_count = width * height;
	if (config->format == ASTER_OUTPUT_PPM &&
	    pixel_count > SIZE_MAX / 3u)
		return ASTER_ERROR_LIMIT;
	if (config->format == ASTER_OUTPUT_GIF &&
	    (width > 65535u || height > 65535u)) {
		return ASTER_ERROR_LIMIT;
	}

	output = (AsterOutput *)calloc(1u, sizeof(*output));
	if (output == NULL)
		return ASTER_ERROR_MEMORY;

	output->format = config->format;
	output->fps = config->fps > 0 ? config->fps : 25;
	output->width = width;
	output->height = height;
	output->failure = ASTER_OK;

	result = copy_output_path(output, config->path);
	if (result == ASTER_OK && config->format == ASTER_OUTPUT_GIF) {
		result = init_gif_workspace(output);
	}
	if (result != ASTER_OK) {
		release_output(output);
		return result;
	}

	*out_output = output;
	return ASTER_OK;
}

AsterResult
aster_output_write(AsterOutput *output, const AsterImageView *image)
{
	size_t packed_stride;
	AsterResult result;

	if (output == NULL || image == NULL || image->pixels == NULL) {
		return ASTER_ERROR_ARGUMENT;
	}
	if (output->finished)
		return ASTER_ERROR_STATE;
	if (output->failure != ASTER_OK)
		return output->failure;
	if (image->width != output->width || image->height != output->height) {
		return ASTER_ERROR_ARGUMENT;
	}
	packed_stride = image->width * 3u;
	if (image->stride != packed_stride)
		return ASTER_ERROR_ARGUMENT;

	output->rgb_buffer = image->pixels;
	if (output->format == ASTER_OUTPUT_GIF) {
		result = aster_gif_write_frame(
			output, image->width, image->height);
	} else {
		result = aster_ppm_write_frame(output,
					       image->width,
					       image->height,
					       image->frame_number);
	}
	output->rgb_buffer = NULL;
	if (result != ASTER_OK)
		output->failure = result;
	return result;
}

AsterResult
aster_output_finish(AsterOutput *output)
{
	if (output == NULL)
		return ASTER_ERROR_ARGUMENT;
	if (output->finished)
		return output->failure;

	if (output->gif_fp != NULL) {
		if (output->failure == ASTER_OK && output->gif_started &&
		    fputc(0x3B, output->gif_fp) == EOF) {
			output->failure = ASTER_ERROR_IO;
		}
		if (fclose(output->gif_fp) != 0 &&
		    output->failure == ASTER_OK) {
			output->failure = ASTER_ERROR_IO;
		}
		output->gif_fp = NULL;
	}

	output->finished = true;
	return output->failure;
}

void
aster_output_destroy(AsterOutput *output)
{
	if (output == NULL)
		return;
	(void)aster_output_finish(output);
	release_output(output);
}

AsterResult
aster_output_frame_callback(const AsterImageView *image, void *userdata)
{
	return aster_output_write((AsterOutput *)userdata, image);
}
