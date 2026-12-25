# BenchScope

A dedicated, low-latency viewer for inexpensive USB microscopes, built for the
electronics repair bench.

Most cheap "digital microscopes" are plain UVC webcams with a lens on the front.
They work with `ffplay`, `mpv` or VLC, but juggling terminal commands, buffering
lag and missing tools gets old fast. BenchScope is one application that opens
the scope, shows the image with as little delay as the hardware allows, and puts
the tools you actually use while soldering and inspecting boards one click away.

> **Status: early development (pre-alpha).** The application is being written
> from scratch: the live view works, most tools are still missing. Features below
> describe the goal for the first beta (0.1.0); see [CHANGELOG.md](CHANGELOG.md)
> for what has landed.

## Usage

```sh
benchscope                        # start the viewer
benchscope --device /dev/video2   # open a particular camera
benchscope --test-pattern         # look around without a microscope
benchscope --list-devices         # list capture devices with their formats, sizes and frame rates
```

## Planned features

**Viewing**
- Low-latency live feed (direct V4L2, MJPEG/YUYV, GPU rendering, no buffering)
- Native Wayland support, follows your Plasma/Qt theme
- Digital zoom and pan, rotate, mirror, freeze frame, full screen
- Crosshair and grid overlays

**Capture**
- Still images (PNG/JPEG) with optional burned-in annotations
- Video recording: lossless MJPEG passthrough or hardware-accelerated H.264
- Timelapse capture
- Per-job folders and filename templates, copy to clipboard
- Configurable shortcuts and USB foot-pedal support for hands-free capture

**Image adjustments**
- The camera's own controls (exposure, white balance, gain, sharpness, …),
  detected automatically per device and saved per device
- Real-time software adjustments: brightness, contrast, gamma, saturation,
  white balance, sharpen, invert, grayscale and false color, with presets

**Annotation and measurement**
- Draw on the live or frozen image: pen, line, arrow, rectangle, ellipse,
  text and numbered markers, with undo/redo
- Calibrated measurement (distance, angle, diameter, area) and scale bar
- Reference image overlay for comparing against a known-good board

**Focus aids**
- Focus peaking and a sharpness meter for manual-focus scopes
- Focus stacking: merge a series of shots into one all-in-focus image

## Requirements

- Linux with a V4L2/UVC camera (any USB microscope that shows up as `/dev/video*`)
- Qt ≥ 6.8, KDE Frameworks 6 (Kirigami, qqc2-desktop-style)
- libjpeg-turbo ≥ 3.0
- To build: CMake ≥ 3.25, a C++20 compiler, extra-cmake-modules, Qt Shader Tools

Your user must be able to open the camera device. On most distributions this is
handled automatically for the logged-in user; otherwise add yourself to the
`video` group.

## Installing

### Arch Linux

From the AUR (once published):

```sh
yay -S benchscope-git   # latest development version
yay -S benchscope       # tagged releases, from 0.1.0
```

From a checkout:

```sh
git clone https://github.com/hydranix/benchscope.git
cd benchscope/packaging/arch
makepkg -si   # builds the local checkout
```

### Building from source

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
sudo cmake --install build
```

## Contributing

Bug reports and feature requests are welcome in the
[issue tracker](https://github.com/hydranix/benchscope/issues). When reporting a
camera problem, please include the output of `v4l2-ctl --all -d /dev/videoN`
and `v4l2-ctl --list-formats-ext -d /dev/videoN`.

## License

BenchScope is free software, released under the
[GNU General Public License v3.0 or later](LICENSE).
