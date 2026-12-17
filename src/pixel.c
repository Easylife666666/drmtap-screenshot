/*
 * drmtap-screenshot
 * SPDX-License-Identifier: MIT
 */

#include "pixel.h"

#include <drm_fourcc.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ds_rgb_indices;

/*
 * The byte positions are memory-order indices for the native little-endian
 * 32-bit DRM formats. The fourcc name describes the register layout, which is
 * why XRGB8888 stores blue first in memory.
 */
static int indices_for_format(uint32_t format, ds_rgb_indices *indices) {
    switch (format) {
        case DRM_FORMAT_XRGB8888:
        case DRM_FORMAT_ARGB8888:
            indices->r = 2;
            indices->g = 1;
            indices->b = 0;
            return 1;

        case DRM_FORMAT_XBGR8888:
        case DRM_FORMAT_ABGR8888:
            indices->r = 0;
            indices->g = 1;
            indices->b = 2;
            return 1;

        case DRM_FORMAT_RGBX8888:
        case DRM_FORMAT_RGBA8888:
            indices->r = 3;
            indices->g = 2;
            indices->b = 1;
            return 1;

        case DRM_FORMAT_BGRX8888:
        case DRM_FORMAT_BGRA8888:
            indices->r = 1;
            indices->g = 2;
            indices->b = 3;
            return 1;

        default:
            return 0;
    }
}

int ds_ppm_format_supported(uint32_t format) {
    ds_rgb_indices indices;
    return indices_for_format(format, &indices);
}

int ds_write_ppm(FILE *out, const uint8_t *pixels, uint32_t width,
                 uint32_t height, uint32_t stride, uint32_t format) {
    ds_rgb_indices indices;

    if (out == NULL || pixels == NULL || width == 0 || height == 0) {
        errno = EINVAL;
        return -1;
    }
    if (!indices_for_format(format, &indices)) {
        errno = ENOTSUP;
        return -1;
    }
#if SIZE_MAX <= UINT32_MAX
    if (width > SIZE_MAX / 3) {
        errno = EOVERFLOW;
        return -1;
    }
#endif
    if ((uint64_t)stride < (uint64_t)width * 4) {
        errno = EINVAL;
        return -1;
    }

    if (fprintf(out, "P6\n%" PRIu32 " %" PRIu32 "\n255\n", width, height) < 0)
        return -1;

    const size_t row_size = (size_t)width * 3;
    uint8_t *row = malloc(row_size);
    if (row == NULL)
        return -1;

    for (uint32_t y = 0; y < height; y++) {
        const uint8_t *src = pixels + (size_t)y * stride;

        for (uint32_t x = 0; x < width; x++) {
            const uint8_t *pixel = src + (size_t)x * 4;
            row[(size_t)x * 3 + 0] = pixel[indices.r];
            row[(size_t)x * 3 + 1] = pixel[indices.g];
            row[(size_t)x * 3 + 2] = pixel[indices.b];
        }

        if (fwrite(row, 1, row_size, out) != row_size) {
            const int saved_errno = errno;
            free(row);
            errno = saved_errno;
            return -1;
        }
    }

    free(row);
    return 0;
}
