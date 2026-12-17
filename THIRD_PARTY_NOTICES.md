# Third-Party Notices

This repository's own source code is licensed under the MIT License; see
[LICENSE](LICENSE). This repository does not vendor third-party source code.
The components below are external programs or libraries that are installed
separately.

This file is a practical summary, not legal advice. Check the upstream license
files and the license of the exact distribution build you use before
redistributing binaries.

## libdrmtap

- Project: <https://github.com/fxd0h/libdrmtap>
- License: MIT
- Role: runtime shared library used through its public C API to capture one
  frame. The library and its helper are not included in this repository.
- Upstream copyright: `Copyright (c) 2026 Mariano Abad` and libdrmtap
  contributors.

The upstream MIT license permits use, linking, modification and redistribution
provided that its copyright and permission notice are preserved in copies or
substantial portions of the software. If you redistribute a binary that
contains libdrmtap, or copy code from it, include the upstream notice as
required by that license.

## FFmpeg

- Project: <https://ffmpeg.org/>
- License: LGPL-2.1-or-later by default; builds configured with `--enable-gpl`,
  including some distribution builds, are GPL-2.0-or-later. Check the exact
  build and its `ffmpeg -L` or package license information.
- Role: not required to build or run `drmtap-screenshot`. It is intended for
  the companion DSH Wayland desktop-use plugin (PNG conversion, cropping and
  preview composition) and is the recommended way to convert the PPM output to
  PNG.

This repository invokes ffmpeg as a separate program when the user or a
companion plugin chooses to do so. It does not link against or include FFmpeg.

## ydotool

- Project: <https://github.com/ReimuNotMoe/ydotool>
- License: AGPL-3.0
- Role: not used by `drmtap-screenshot`. The planned DSH Wayland desktop-use
  plugin uses a separately installed ydotool for keyboard and mouse input.

ydotool is not included or modified by this repository. If you modify and
distribute ydotool, or distribute a combined work in a way that the AGPL
covers, review its license and source-availability obligations.
