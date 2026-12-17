/*
 * drmtap-screenshot
 * SPDX-License-Identifier: MIT
 */

#define _GNU_SOURCE

#include <drm_fourcc.h>
#include <errno.h>
#include <getopt.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "drmtap.h"
#include "pixel.h"

#ifndef DRMTAP_SCREENSHOT_VERSION
#define DRMTAP_SCREENSHOT_VERSION "dev"
#endif

static void print_usage(FILE *out) {
    fprintf(out,
            "Usage: drmtap-screenshot [OPTIONS] [DEVICE]\n"
            "\n"
            "Capture one frame of the active display with libdrmtap and write a\n"
            "binary PPM (P6) image to standard output.\n"
            "\n"
            "Options:\n"
            "  -h, --help      Show this help and exit\n"
            "  -V, --version   Show version information and exit\n"
            "  -v, --verbose   Enable libdrmtap debug output on standard error\n"
            "\n"
            "DEVICE is an optional DRM device path such as /dev/dri/card0.\n"
            "Without it, libdrmtap selects the first device with an active display.\n"
            "\n"
            "The image is written only to standard output; diagnostics go to\n"
            "standard error. Supported frame formats are 32-bit XRGB/ARGB/XBGR/\n"
            "ABGR/RGBX/BGRX/RGBA/BGRA 8888. Other formats are rejected rather than\n"
            "written with incorrect colours.\n");
}

static void print_version(void) {
    const int version = drmtap_version();
    printf("drmtap-screenshot %s (libdrmtap %d.%d.%d)\n",
           DRMTAP_SCREENSHOT_VERSION,
           (version >> 16) & 0xff,
           (version >> 8) & 0xff,
           version & 0xff);
}

static void fourcc_text(uint32_t format, char out[5]) {
    out[0] = (char)(format & 0xff);
    out[1] = (char)((format >> 8) & 0xff);
    out[2] = (char)((format >> 16) & 0xff);
    out[3] = (char)((format >> 24) & 0xff);
    out[4] = '\0';
}

int main(int argc, char **argv) {
    int verbose = 0;
    int option;

    static const struct option long_options[] = {
        {"help", no_argument, NULL, 'h'},
        {"version", no_argument, NULL, 'V'},
        {"verbose", no_argument, NULL, 'v'},
        {NULL, 0, NULL, 0},
    };

    while ((option = getopt_long(argc, argv, "hVv", long_options, NULL)) != -1) {
        switch (option) {
            case 'h':
                print_usage(stdout);
                return 0;
            case 'V':
                print_version();
                return 0;
            case 'v':
                verbose = 1;
                break;
            default:
                print_usage(stderr);
                return 2;
        }
    }

    const char *device = NULL;
    if (optind < argc) {
        device = argv[optind++];
        if (optind < argc) {
            fprintf(stderr, "drmtap-screenshot: only one DEVICE argument is allowed\n");
            print_usage(stderr);
            return 2;
        }
    }

    drmtap_config config = {0};
    config.device_path = device;
    config.debug = verbose ? 1 : 0;

    drmtap_ctx *ctx = drmtap_open(&config);
    if (ctx == NULL) {
        const char *error = drmtap_error(NULL);
        fprintf(stderr, "drmtap-screenshot: failed to open a capture context: %s\n",
                error != NULL ? error : "unknown error");
        return 1;
    }

    drmtap_frame_info frame = {0};
    int result = 1;

    const int grab_result = drmtap_grab_mapped(ctx, &frame);
    if (grab_result < 0) {
        const char *error = drmtap_error(ctx);
        fprintf(stderr, "drmtap-screenshot: capture failed: %s\n",
                error != NULL ? error : "unknown error");
        goto out;
    }

    if (frame.data == NULL) {
        fprintf(stderr, "drmtap-screenshot: capture returned no pixel data\n");
        goto out;
    }

    if (!ds_ppm_format_supported(frame.format)) {
        char format_name[5];
        fourcc_text(frame.format, format_name);
        fprintf(stderr,
                "drmtap-screenshot: unsupported frame format '%s' (0x%08" PRIx32
                "); no PPM was written\n",
                format_name, frame.format);
        goto out;
    }

    if (ds_write_ppm(stdout, (const uint8_t *)frame.data, frame.width,
                     frame.height, frame.stride, frame.format) != 0) {
        const int saved_errno = errno;
        fprintf(stderr, "drmtap-screenshot: failed to write PPM to stdout: %s\n",
                strerror(saved_errno));
        goto out;
    }

    if (fflush(stdout) != 0) {
        const int saved_errno = errno;
        fprintf(stderr, "drmtap-screenshot: failed to flush stdout: %s\n",
                strerror(saved_errno));
        goto out;
    }

    result = 0;

out:
    drmtap_frame_release(ctx, &frame);
    drmtap_close(ctx);
    return result;
}
