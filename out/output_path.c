#include "out_internal.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define aster_mkdir(path) _mkdir(path)
#define aster_is_separator(ch) ((ch) == '/' || (ch) == '\\')
#else
#include <sys/stat.h>
#include <sys/types.h>
#define aster_mkdir(path) mkdir((path), 0755)
#define aster_is_separator(ch) ((ch) == '/')
#endif

AsterResult
aster_output_ensure_directory(const char *path)
{
	char *buffer;
	size_t length;

	if (path == NULL || path[0] == '\0')
		return ASTER_ERROR_ARGUMENT;

	length = strlen(path);

	buffer = (char *)malloc(length + 1u);
	if (buffer == NULL)
		return ASTER_ERROR_MEMORY;
	memcpy(buffer, path, length + 1u);

	for (size_t i = 1u; i < length; ++i) {
		if (aster_is_separator(buffer[i])) {
			char saved = buffer[i];

			/* Do not try to create a Windows drive root such as
			 * "C:". */
			if (i == 2u && buffer[1] == ':')
				continue;

			buffer[i] = '\0';
			if (buffer[0] != '\0' && aster_mkdir(buffer) != 0 &&
			    errno != EEXIST) {
				free(buffer);
				return ASTER_ERROR_IO;
			}
			buffer[i] = saved;
		}
	}

	free(buffer);
	return ASTER_OK;
}

AsterResult
aster_output_format_frame_path_ex(const char *pattern,
				  unsigned index,
				  char **out_path)
{
	size_t output_length = 0u;
	size_t i = 0u;
	char *output;
	size_t out = 0u;

	if (out_path == NULL)
		return ASTER_ERROR_ARGUMENT;
	*out_path = NULL;
	if (pattern == NULL)
		return ASTER_ERROR_ARGUMENT;

	/* First pass: validate the pattern and calculate the exact output size.
	 */
	while (pattern[i] != '\0') {
		size_t replacement_length = 1u;

		if (pattern[i] != '%') {
			++i;
		} else {
			size_t width = 0u;
			size_t digits = 1u;
			unsigned value = index;

			++i;
			if (pattern[i] == '%') {
				++i;
			} else {
				if (pattern[i] == '0')
					++i;
				while (pattern[i] >= '0' && pattern[i] <= '9') {
					if (width < 64u) {
						width = width * 10u +
							(size_t)(pattern[i] -
								 '0');
						if (width > 64u)
							width = 64u;
					}
					++i;
				}
				if (pattern[i] != 'u' && pattern[i] != 'd')
					return ASTER_ERROR_ARGUMENT;
				++i;
				while (value >= 10u) {
					value /= 10u;
					++digits;
				}
				replacement_length =
					width > digits ? width : digits;
			}
		}

		if (output_length > SIZE_MAX - replacement_length)
			return ASTER_ERROR_LIMIT;
		output_length += replacement_length;
	}

	if (output_length == SIZE_MAX)
		return ASTER_ERROR_LIMIT;
	output = (char *)malloc(output_length + 1u);
	if (output == NULL)
		return ASTER_ERROR_MEMORY;

	/* Second pass: write the already-validated pattern. */
	i = 0u;
	while (pattern[i] != '\0') {
		if (pattern[i] != '%') {
			output[out++] = pattern[i++];
		} else {
			char pad = ' ';
			size_t width = 0u;
			char digits[sizeof(unsigned) * CHAR_BIT];
			size_t digit_count = 0u;
			unsigned value = index;

			++i;
			if (pattern[i] == '%') {
				output[out++] = '%';
				++i;
				continue;
			}
			if (pattern[i] == '0') {
				pad = '0';
				++i;
			}
			while (pattern[i] >= '0' && pattern[i] <= '9') {
				if (width < 64u) {
					width = width * 10u +
						(size_t)(pattern[i] - '0');
					if (width > 64u)
						width = 64u;
				}
				++i;
			}
			++i; /* Skip the validated u/d conversion. */

			do {
				digits[digit_count++] =
					(char)('0' + (value % 10u));
				value /= 10u;
			} while (value != 0u);

			while (width > digit_count) {
				output[out++] = pad;
				--width;
			}
			while (digit_count > 0u) {
				output[out++] = digits[--digit_count];
			}
		}
	}
	output[out] = '\0';
	*out_path = output;
	return ASTER_OK;
}

