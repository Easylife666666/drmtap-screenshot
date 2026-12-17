# drmtap-screenshot

[English](README.md)

一个很小的命令行工具：通过 [libdrmtap](https://github.com/fxd0h/libdrmtap)
抓取当前活动显示的一帧，并把二进制 PPM（P6）输出到标准输出。

它面向脚本，以及配套的
[DSH Wayland 桌面操作](https://github.com/Easylife666666/dsh-wayland-desktop-use)
插件，作为后者的截图后端。PPM 可以交给 FFmpeg 转成 PNG、裁剪或叠加预览标记。

这个 CLI 本身不包含 libdrmtap，不配置 libdrmtap helper，不做区域裁剪、
十字准星、PNG 编码，也不注入任何输入。

## 依赖

### 运行时

- libdrmtap 0.6.x 已安装到系统的 `/usr` 下（已用 0.6.4 测试）：
  - 共享库和公开头文件
  - 供 pkg-config 使用的 `libdrmtap.pc`
  - helper：`/usr/libexec/drmtap-helper`
  - helper 的属主、权限、组和 capability 已配置
- 调用者必须是 `drmtap-capture` 组成员，或通过其他方式有权执行 helper
- 存在活动的 DRM/KMS 显示输出

`drmtap-screenshot` 日常运行时不需要 root。调用进程缺少
`CAP_SYS_ADMIN` 时，libdrmtap 会通过 helper 完成抓取。

### 构建

- CMake 3.20 或更新版本
- C11 编译器
- pkg-config
- libdrmtap 开发文件和一个可用的 `libdrmtap.pc`

在 Debian 上例如：

```bash
sudo apt install build-essential cmake pkg-config
```

### FFmpeg

FFmpeg **不是** `drmtap-screenshot` 自身的构建或运行依赖。它由配套的
[DSH Wayland 桌面操作](https://github.com/Easylife666666/dsh-wayland-desktop-use)
插件使用，用来做 PNG 转换、裁剪和预览合成；手动把 PPM 转成 PNG 也推荐用它：

```bash
ffmpeg -hide_banner -loglevel error -i shot.ppm shot.png
```

因此，上层 DSH 插件和常规桌面环境需要另外安装 FFmpeg。

## 先安装 libdrmtap

构建本 CLI 前，先把 libdrmtap 安装到 `/usr`。libdrmtap 上游 README 中
Meson 默认前缀是 `/usr/local`；本项目因为上层 DSH 插件希望系统组件
位于 `/usr`，所以文档中使用 `/usr`。libdrmtap 和本 CLI 请使用同一个
前缀。

Debian 上 libdrmtap 的构建依赖：

```bash
sudo apt install meson gcc libdrm-dev pkg-config \
  libegl-dev libgles2-mesa-dev libseccomp-dev libcap-dev libcap2-bin
```

构建并安装 libdrmtap：

```bash
git clone https://github.com/fxd0h/libdrmtap.git
cd libdrmtap
meson setup build --prefix=/usr -Degl=enabled -Dhelper=enabled
meson compile -C build
sudo meson install -C build
```

配置 helper。顺序很重要：先限制可执行者，最后再设置 capability。

```bash
sudo groupadd -f drmtap-capture
sudo chown root:drmtap-capture /usr/libexec/drmtap-helper
sudo chmod 0750 /usr/libexec/drmtap-helper
sudo setcap cap_sys_admin+ep /usr/libexec/drmtap-helper

sudo usermod -aG drmtap-capture "$USER"
```

加入组后需要完整注销并重新登录。之后验证：

```bash
getcap /usr/libexec/drmtap-helper
ls -l /usr/libexec/drmtap-helper
```

预期属主和权限是 `root:drmtap-capture`、模式 `0750`。不要让 helper
对所有用户可执行；`cap_sys_admin` 对每一个能执行该文件的用户都生效。

如果 `/usr/local` 下还留着旧版 libdrmtap，不要让两套安装同时被
pkg-config 或链接路径选中。安装本 CLI 前先移除或废弃旧前缀。

## 构建并安装本 CLI

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

默认安装前缀是 `/usr`，可以用 `-DCMAKE_INSTALL_PREFIX=/some/prefix`
覆盖。安装内容：

```text
/usr/bin/drmtap-screenshot
/usr/share/man/man1/drmtap-screenshot.1
/usr/share/doc/drmtap-screenshot/
```

## 用法

```text
Usage: drmtap-screenshot [OPTIONS] [DEVICE]

  -h, --help      Show this help and exit
  -V, --version   Show version information and exit
  -v, --verbose   Enable libdrmtap debug output on standard error
```

示例：

```bash
# 抓取活动显示
drmtap-screenshot > shot.ppm

# 指定 DRM 设备
drmtap-screenshot /dev/dri/card0 > shot.ppm

# 用 FFmpeg 转成 PNG
ffmpeg -hide_banner -loglevel error -i shot.ppm shot.png
```

`DEVICE` 可选；不传时 libdrmtap 会自动选择第一个有活动显示的设备。
最多只能指定一个 DEVICE。如果设备路径以 `-` 开头，在它前面加 `--`。

## 输出约定

- 成功时，标准输出**只**包含 PPM P6 图像。
- 错误、诊断和可选的库调试输出都走标准错误。
- 图像使用帧的真实宽高，PPM 头中包含这两个值。
- 支持的 32 位帧格式：`XRGB8888`、`ARGB8888`、`XBGR8888`、
  `ABGR8888`、`RGBX8888`、`BGRX8888`、`RGBA8888`、`BGRA8888`。
- 不支持的格式会报错并且不输出 PPM，不会写出颜色错误的图像。
- 退出码：`0` 成功，`1` 抓取/输出失败，`2` 命令行参数错误。

本 CLI 是一次性抓取工具：写一帧后退出，不启动 daemon。

## 注意事项

- 当前只抓取第一个活动显示。此版本不支持选择多显示器。
- 如果合成器把鼠标指针画进了扫描输出，截图中可能包含鼠标指针。
- VMware/vmwgfx 虚拟机开启 3D 加速时可能出现全黑帧；出现这种情况时
  可以在虚拟机设置中关闭 3D 加速。
- 如果捕获时报权限或 helper 错误，检查 helper 路径、用户组、权限和
  capability；修改用户组后必须重新登录。

## 相关组件

配套的
[DSH Wayland 桌面操作](https://github.com/Easylife666666/dsh-wayland-desktop-use)
插件使用本命令做截图和预览。其 README 说明了插件需要的其他运行时工具和
配置。

## 许可证

本仓库使用 MIT 许可证，见 [LICENSE](LICENSE)。

第三方组件单独安装，本仓库不内嵌其源码；libdrmtap、FFmpeg 的许可证说明
见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
