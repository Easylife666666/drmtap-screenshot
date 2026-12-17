# drmtap-screenshot

[中文](README.zh.md)

A small command-line utility that captures one frame of the active display
through [libdrmtap](https://github.com/fxd0h/libdrmtap) and writes it as a
binary PPM (P6) image to standard output.

It is intended for scripts and as the screen-capture backend for the companion
[DSH Wayland desktop-use](https://github.com/Easylife666666/dsh-wayland-desktop-use)
plugin. The PPM output can be converted to PNG, cropped, or annotated by FFmpeg
on the consuming side.

The CLI does not include libdrmtap, configure the libdrmtap helper, capture a
region, draw preview crosshairs, encode PNG, or inject input.

## Requirements

### Runtime

- libdrmtap 0.6.x installed system-wide under `/usr` (tested with 0.6.4):
  - shared library and public headers
  - `libdrmtap.pc` for pkg-config
  - the helper at `/usr/libexec/drmtap-helper`
  - the helper's group, ownership, permissions, and capability configured
- the calling user must be allowed to execute the helper (member of
  `drmtap-capture`)
- an active DRM/KMS display

`drmtap-screenshot` itself does not need root at runtime. It uses the
libdrmtap helper when the calling process lacks `CAP_SYS_ADMIN`.

### Build

- CMake 3.20 or newer
- a C11 compiler
- pkg-config
- libdrmtap development files with a working `libdrmtap.pc`

On Debian, for example:

```bash
sudo apt install build-essential cmake pkg-config
```

### FFmpeg

FFmpeg is **not** a build or runtime dependency of `drmtap-screenshot` itself.
It is required by the companion
[DSH Wayland desktop-use](https://github.com/Easylife666666/dsh-wayland-desktop-use)
plugin for PNG conversion, crops, and preview composition, and it is also the
recommended way to use the PPM output by hand:

```bash
ffmpeg -hide_banner -loglevel error -i shot.ppm shot.png
```

The companion plugin and a normal desktop setup therefore need FFmpeg
installed as well.

## Install libdrmtap first

Install libdrmtap under `/usr` before building this CLI. The upstream
README's default Meson prefix is `/usr/local`; this project documents a
`/usr` installation because the companion DSH plugin expects system
components under `/usr`. Use the same prefix for libdrmtap and this CLI.

On Debian, the libdrmtap build dependencies are:

```bash
sudo apt install meson gcc libdrm-dev pkg-config \
  libegl-dev libgles2-mesa-dev libseccomp-dev libcap-dev libcap2-bin
```

Build and install libdrmtap:

```bash
git clone https://github.com/fxd0h/libdrmtap.git
cd libdrmtap
meson setup build --prefix=/usr -Degl=enabled -Dhelper=enabled
meson compile -C build
sudo meson install -C build
```

Configure the helper. The order matters: restrict execution first, apply the
capability last.

```bash
sudo groupadd -f drmtap-capture
sudo chown root:drmtap-capture /usr/libexec/drmtap-helper
sudo chmod 0750 /usr/libexec/drmtap-helper
sudo setcap cap_sys_admin+ep /usr/libexec/drmtap-helper

sudo usermod -aG drmtap-capture "$USER"
```

Log out and log back in after adding the group, then verify:

```bash
getcap /usr/libexec/drmtap-helper
ls -l /usr/libexec/drmtap-helper
```

Expected ownership and permissions are `root:drmtap-capture` with mode
`0750`. Do not make the helper world-executable; `cap_sys_admin` applies to
every user that can execute the binary.

If an older libdrmtap copy exists under `/usr/local`, avoid keeping two
installations selected by pkg-config/link paths at the same time. Remove or
retire the old prefix before installing the CLI.

## Build and install this CLI

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

The default install prefix is `/usr`; override it with
`-DCMAKE_INSTALL_PREFIX=/some/prefix`. The install contains:

```text
/usr/bin/drmtap-screenshot
/usr/share/man/man1/drmtap-screenshot.1
/usr/share/doc/drmtap-screenshot/
```

## Usage

```text
Usage: drmtap-screenshot [OPTIONS] [DEVICE]

  -h, --help      Show this help and exit
  -V, --version   Show version information and exit
  -v, --verbose   Enable libdrmtap debug output on standard error
```

Examples:

```bash
# Capture the active display
drmtap-screenshot > shot.ppm

# Capture a specific DRM device
drmtap-screenshot /dev/dri/card0 > shot.ppm

# Convert to PNG with FFmpeg
ffmpeg -hide_banner -loglevel error -i shot.ppm shot.png
```

`DEVICE` is optional. Without it, libdrmtap selects the first device with an
active display. At most one DEVICE argument is accepted. To pass a device
path that starts with `-`, use `--` before it.

## Output contract

- Standard output contains **only** the PPM P6 image on success.
- Standard error receives errors, diagnostics, and optional library debug
  output.
- The image uses the frame's actual width and height; the PPM header carries
  both values.
- Supported 32-bit frame formats: `XRGB8888`, `ARGB8888`, `XBGR8888`,
  `ABGR8888`, `RGBX8888`, `BGRX8888`, `RGBA8888`, `BGRA8888`.
- Unsupported formats produce an error and no PPM output, rather than an
  image with incorrect colours.
- Exit status: `0` success, `1` capture/output failure, `2` invalid command
  line.

The CLI is a one-shot capture tool. It writes one frame and exits; it does not
start a daemon.

## Notes

- Only the first active display is captured. Multi-monitor selection is not
  implemented in this version.
- The image may contain the mouse pointer if the compositor includes it in the
  scanout.
- On a VMware/vmwgfx guest with 3D acceleration enabled, capture can return a
  black frame. Disable 3D acceleration in the VM settings when this happens.
- If capture reports a permission or helper error, check the helper path,
  group membership, mode, and capability, and remember that a new login is
  needed after changing group membership.

## Related components

The companion
[DSH Wayland desktop-use](https://github.com/Easylife666666/dsh-wayland-desktop-use)
plugin uses this command for screenshots and previews. Its README covers the
plugin's additional runtime tools and setup.

## License

This repository is MIT-licensed. See [LICENSE](LICENSE).

Third-party components are installed separately and are not vendored here;
see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for libdrmtap and FFmpeg
licensing notes.
