#include "aster.h"
#include "aster_out.h"
#include "out_internal.h"
#include "test_assert.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static AsterResult
draw_test_frame(AsterContext *context,
		AsterFrame *frame,
		double time_seconds,
		void *userdata)
{
	(void)frame;
	(void)time_seconds;
	(void)userdata;
	img_gradient(
		context, 0, 24, aster_rgb(2, 4, 12), aster_rgb(30, 50, 120));
	img_glow(
		context, aster_vec2(16.0, 12.0), 8.0, aster_rgb(100, 150, 255));
	return ASTER_OK;
}

static void
read_header(const char *path, unsigned char *header, size_t size)
{
	FILE *fp = fopen(path, "rb");
	assert(fp != NULL);
	assert(fread(header, 1u, size, fp) == size);
	assert(fclose(fp) == 0);
}

static void
render_to_file(AsterOutputFormat format, const char *path)
{
	AsterConfig render_config = aster_config_make(32u, 24u, 25, 0.04);
	AsterOutputConfig output_config =
		aster_output_config_make(format, path, 25);
	AsterOutput *output = NULL;

	assert(aster_output_create_ex(&output_config, 32u, 24u, &output) ==
	       ASTER_OK);
	assert(aster_render_frames(&render_config,
				   draw_test_frame,
				   NULL,
				   aster_output_frame_callback,
				   output) == ASTER_OK);
	assert(aster_output_finish(output) == ASTER_OK);
	aster_output_destroy(output);
}

static void
test_path_pattern(void)
{
	char *path = NULL;
	char *invalid_path = NULL;

	assert(aster_output_format_frame_path_ex(
		       "out/frame%04u_%%_%u.ppm", 27u, &path) == ASTER_OK);
	assert(path != NULL);
	assert(strcmp(path, "out/frame0027_%_27.ppm") == 0);
	free(path);
	assert(aster_output_format_frame_path_ex(
		       "out/frame%q.ppm", 1u, &invalid_path) ==
	       ASTER_ERROR_ARGUMENT);
	assert(invalid_path == NULL);
}

static void
test_output_creation_errors(void)
{
	AsterOutputConfig config =
		aster_output_config_make(ASTER_OUTPUT_PPM, NULL, 25);
	AsterOutput *output = NULL;

	assert(aster_output_create_ex(NULL, 32u, 24u, &output) ==
	       ASTER_ERROR_ARGUMENT);
	assert(output == NULL);
	assert(aster_output_create_ex(&config, 32u, 24u, NULL) ==
	       ASTER_ERROR_ARGUMENT);
	assert(aster_output_create_ex(&config, 0u, 24u, &output) ==
	       ASTER_ERROR_ARGUMENT);
	assert(output == NULL);
	config.format = (AsterOutputFormat)2;
	assert(aster_output_create_ex(&config, 32u, 24u, &output) ==
	       ASTER_ERROR_ARGUMENT);
	assert(output == NULL);
	config.format = ASTER_OUTPUT_PPM;
	assert(aster_output_create_ex(&config, SIZE_MAX, 2u, &output) ==
	       ASTER_ERROR_LIMIT);
	assert(output == NULL);

	config.format = ASTER_OUTPUT_GIF;
	assert(aster_output_create_ex(&config, 65536u, 1u, &output) ==
	       ASTER_ERROR_LIMIT);
	assert(output == NULL);
	config.format = ASTER_OUTPUT_PPM;
	assert(aster_output_create_ex(&config, SIZE_MAX / 6u + 1u, 2u,
			       &output) == ASTER_ERROR_LIMIT);
	assert(output == NULL);
}

static void
test_gif_write_error(void)
{
	static unsigned char pixels[128u * 128u * 3u];
	struct stat device_status;
	AsterOutputConfig config =
		aster_output_config_make(ASTER_OUTPUT_GIF, "/dev/full", 25);
	AsterOutput *output = NULL;
	AsterImageView image = {.width = 128u,
				.height = 128u,
				.stride = 128u * 3u};
	AsterResult result;

	/* Skip this test when the optional /dev/full device is absent. */
	if (stat("/dev/full", &device_status) != 0 ||
	    !S_ISCHR(device_status.st_mode))
		return;
	for (size_t i = 0u; i < sizeof(pixels); ++i)
		pixels[i] = (unsigned char)(((uint32_t)i * 1664525u +
					     1013904223u) >> 24);

	assert(aster_output_create_ex(&config, 128u, 128u, &output) ==
	       ASTER_OK);
	image.pixels = pixels;
	result = aster_output_write(output, &image);
	assert(result == ASTER_OK || result == ASTER_ERROR_IO);
	assert(aster_output_finish(output) == ASTER_ERROR_IO);
	aster_output_destroy(output);
}

static void
test_output_lifecycle(void)
{
	const unsigned char pixels[32u * 24u * 3u] = {0u};
	AsterImageView image = {.pixels = pixels,
				.width = 32u,
				.height = 24u,
				.stride = 32u * 3u};
	AsterOutputConfig config =
		aster_output_config_make(ASTER_OUTPUT_PPM, NULL, 25);
	AsterOutput *output = NULL;

	assert(aster_output_create_ex(&config, 32u, 24u, &output) == ASTER_OK);
	assert(aster_output_finish(output) == ASTER_OK);
	assert(aster_output_finish(output) == ASTER_OK);
	assert(aster_output_write(output, NULL) == ASTER_ERROR_ARGUMENT);
	assert(aster_output_write(output, &image) == ASTER_ERROR_STATE);
	aster_output_destroy(output);
}

int
main(void)
{
	static const char ppm_header[] = "P6\n32 24\n255\n";
	unsigned char header[13];

	test_path_pattern();
	test_output_creation_errors();
	test_gif_write_error();
	test_output_lifecycle();
	render_to_file(ASTER_OUTPUT_PPM, "out/test_%04u.ppm");
	render_to_file(ASTER_OUTPUT_GIF, "out/test.gif");
	read_header("out/test_0000.ppm", header, sizeof(ppm_header) - 1u);
	assert(memcmp(header, ppm_header, sizeof(ppm_header) - 1u) == 0);
	read_header("out/test.gif", header, sizeof(header));
	assert(memcmp(header, "GIF89a", 6u) == 0);
	assert(header[6] == 32u && header[7] == 0u);
	assert(header[8] == 24u && header[9] == 0u);
	(void)remove("out/test_0000.ppm");
	(void)remove("out/test.gif");
	return 0;
}
