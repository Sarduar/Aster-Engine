#ifndef ASTER_OUT_INTERNAL_H
#define ASTER_OUT_INTERNAL_H

#include "aster_out.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define ASTER_GIF_HISTOGRAM_SIZE 32768u

struct AsterOutput {
	AsterOutputFormat format;
	char *path;
	int fps;
	size_t width;
	size_t height;
	FILE *gif_fp;
	bool gif_started;
	bool finished;
	AsterResult failure;
	const unsigned char
		*rgb_buffer; /* Borrowed for the duration of one write call. */
	unsigned char gif_palette[256][3];
	uint32_t lzw_keys[8192];
	uint16_t lzw_codes[8192];
	void *gif_workspace;
	uint32_t *gif_histogram;
	unsigned char *gif_lookup;
};

AsterResult aster_output_ensure_directory(const char *path);
AsterResult aster_output_format_frame_path_ex(const char *pattern,
					      unsigned index,
					      char **out_path);
AsterResult
aster_ppm_write_frame(const AsterOutput *, size_t, size_t, unsigned);
AsterResult aster_gif_write_frame(AsterOutput *, size_t, size_t);

#endif
