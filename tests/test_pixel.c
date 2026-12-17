/*
 * drmtap-screenshot
 * SPDX-License-Identifier: MIT
 */

#include <drm_fourcc.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "pixel.h"

struct format_case {
    const char *name;
    uint32_t format;
    uint8_t mixed_colour[4];
};

static const struct format_case format_cases[] = {
    {"XRGB8888", DRM_FORMAT_XRGB8888, {0x33, 0x22, 0x11, 0x44}},
    {"ARGB8888", DRM_FORMAT_ARGB8888, {0x33, 0x22, 0x11, 0x44}},
    {"XBGR8888", DRM_FORMAT_XBGR8888, {0x11, 0x22, 0x33, 0x44}},
    {"ABGR8888", DRM_FORMAT_ABGR8888, {0x11, 0x22, 0x33, 0x44}},
    {"RGBX8888", DRM_FORMAT_RGBX8888, {0x44, 0x33, 0x22, 0x11}},
    {"RGBA8888", DRM_FORMAT_RGBA8888, {0x44, 0x33, 0x22, 0x11}},
    {"BGRX8888", DRM_FORMAT_BGRX8888, {0x44, 0x11, 0x22, 0x33}},
    {"BGRA8888", DRM_FORMAT_BGRA8888, {0x44, 0x11, 0x22, 0x33}},
};

static int file_contents_equal(FILE *fp, const uint8_t *expected,
                               size_t expected_size) {
    uint8_t actual[128];
    size_t actual_size;

    if (fflush(fp) != 0) {
        perror("fflush");
        return 0;
    }
    rewind(fp);

    actual_size = fread(actual, 1, sizeof(actual), fp);
    if (ferror(fp)) {
        perror("fread");
        return 0;
    }
    if (actual_size != expected_size ||
        memcmp(actual, expected, expected_size) != 0) {
        fprintf(stderr, "PPM contents differ (got %zu bytes, expected %zu)\n",
                actual_size, expected_size);
        return 0;
    }
    return 1;
}

static int test_format(const struct format_case *test) {
    static const uint8_t header[] = "P6\n1 1\n255\n";
    static const uint8_t rgb[] = {0x11, 0x22, 0x33};
    uint8_t expected[sizeof(header) - 1 + sizeof(rgb)];
    FILE *fp = tmpfile();

    if (fp == NULL) {
        perror("tmpfile");
        return 0;
    }

    memcpy(expected, header, sizeof(header) - 1);
    memcpy(expected + sizeof(header) - 1, rgb, sizeof(rgb));

    errno = 0;
    if (ds_write_ppm(fp, test->mixed_colour, 1, 1, sizeof(test->mixed_colour),
                     test->format) != 0) {
        fprintf(stderr, "%s: ds_write_ppm failed: %s\n", test->name,
                strerror(errno));
        fclose(fp);
        return 0;
    }

    if (!file_contents_equal(fp, expected, sizeof(expected))) {
        fprintf(stderr, "%s: unexpected PPM output\n", test->name);
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return 1;
}

static int test_stride_padding(void) {
    static const uint8_t header[] = "P6\n2 1\n255\n";
    static const uint8_t expected[] = {
        0x11, 0x22, 0x33, 0x11, 0x22, 0x33,
    };
    const uint8_t source[12] = {
        0x33, 0x22, 0x11, 0x44,
        0x33, 0x22, 0x11, 0x44,
        0xaa, 0xbb, 0xcc, 0xdd,
    };
    uint8_t expected_file[sizeof(header) - 1 + sizeof(expected)];
    FILE *fp = tmpfile();

    if (fp == NULL) {
        perror("tmpfile");
        return 0;
    }

    memcpy(expected_file, header, sizeof(header) - 1);
    memcpy(expected_file + sizeof(header) - 1, expected, sizeof(expected));

    errno = 0;
    if (ds_write_ppm(fp, source, 2, 1, 12, DRM_FORMAT_XRGB8888) != 0) {
        fprintf(stderr, "stride test: ds_write_ppm failed: %s\n", strerror(errno));
        fclose(fp);
        return 0;
    }
    if (!file_contents_equal(fp, expected_file, sizeof(expected_file))) {
        fprintf(stderr, "stride test: unexpected PPM output\n");
        fclose(fp);
        return 0;
    }

    fclose(fp);
    return 1;
}

static int test_failures(void) {
    uint8_t pixel[4] = {0, 0, 0, 0};
    FILE *fp = tmpfile();

    if (fp == NULL) {
        perror("tmpfile");
        return 0;
    }

    errno = 0;
    if (ds_write_ppm(fp, pixel, 1, 1, 4, 0xdeadbeefu) != -1 || errno != ENOTSUP) {
        fprintf(stderr, "unsupported format was not rejected with ENOTSUP\n");
        fclose(fp);
        return 0;
    }

    errno = 0;
    if (ds_write_ppm(fp, pixel, 1, 1, 3, DRM_FORMAT_XRGB8888) != -1 ||
        errno != EINVAL) {
        fprintf(stderr, "short stride was not rejected with EINVAL\n");
        fclose(fp);
        return 0;
    }

    errno = 0;
    if (ds_write_ppm(fp, pixel, 0, 1, 4, DRM_FORMAT_XRGB8888) != -1 ||
        errno != EINVAL) {
        fprintf(stderr, "zero width was not rejected with EINVAL\n");
        fclose(fp);
        return 0;
    }

    for (size_t i = 0; i < sizeof(format_cases) / sizeof(format_cases[0]); i++) {
        if (!ds_ppm_format_supported(format_cases[i].format)) {
            fprintf(stderr, "%s was reported unsupported\n", format_cases[i].name);
            fclose(fp);
            return 0;
        }
    }

    fclose(fp);
    return 1;
}

int main(void) {
    int ok = 1;

    for (size_t i = 0; i < sizeof(format_cases) / sizeof(format_cases[0]); i++) {
        if (!test_format(&format_cases[i]))
            ok = 0;
    }
    if (!test_stride_padding())
        ok = 0;
    if (!test_failures())
        ok = 0;

    if (!ok)
        return 1;

    printf("pixel tests passed\n");
    return 0;
}
