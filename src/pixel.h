/*
 * drmtap-screenshot
 * SPDX-License-Identifier: MIT
 */

#ifndef DRMTAP_SCREENSHOT_PIXEL_H
#define DRMTAP_SCREENSHOT_PIXEL_H

#include <stdint.h>
#include <stdio.h>

/*
 * Return 1 when ds_write_ppm() can convert the DRM fourcc, 0 otherwise.
 */
int ds_ppm_format_supported(uint32_t format);

/*
 * Write a binary PPM (P6) image to out.
 *
 * pixels points at the first byte of the frame and stride is the frame stride
 * in bytes. The rows are converted from the DRM 32-bit RGB format to packed
 * 8-bit RGB. Returns 0 on success, or -1 with errno set on failure.
 */
int ds_write_ppm(FILE *out, const uint8_t *pixels, uint32_t width,
                 uint32_t height, uint32_t stride, uint32_t format);

#endif
