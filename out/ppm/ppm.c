#include "out_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

AsterResult
aster_ppm_write_frame(const AsterOutput *rt,
		      size_t width,
		      size_t height,
		      unsigned index)
{
	char default_path[64];
	char *formatted_path = NULL;
	const char *target = default_path;
	FILE *fp;
	size_t frame_bytes = width * height * 3u;
	int header_len;
	AsterResult result;

	if (rt->path != NULL && rt->path[0] != '\0') {
		if (strchr(rt->path, '%') != NULL) {
			result = aster_output_format_frame_path_ex(
				rt->path, index, &formatted_path);
			if (result != ASTER_OK)
				return result;
			target = formatted_path;
		} else {
			target = rt->path;
		}
	} else {
		(void)snprintf(default_path,
			       sizeof(default_path),
			       "build/output/frame%04u.ppm",
			       index);
	}

	result = aster_output_ensure_directory(target);
	if (result != ASTER_OK) {
		free(formatted_path);
		return result;
	}
	fp = fopen(target, "wb");
	free(formatted_path);
	if (fp == NULL)
		return ASTER_ERROR_IO;

	header_len = fprintf(fp, "P6\n%zu %zu\n255\n", width, height);
	if (header_len < 0 ||
	    fwrite(rt->rgb_buffer, 1u, frame_bytes, fp) != frame_bytes) {
		(void)fclose(fp);
		return ASTER_ERROR_IO;
	}
	return fclose(fp) == 0 ? ASTER_OK : ASTER_ERROR_IO;
}
