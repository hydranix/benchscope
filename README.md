# BenchScope

A low-latency viewer for inexpensive USB microscopes, built for the electronics
repair bench.

Most cheap digital microscopes are plain USB webcams with a lens on the front.
BenchScope opens the microscope as soon as it is plugged in, shows its picture with as
little delay as the hardware allows, and keeps the tools you need while soldering and
inspecting boards one click or key press away.

![Drawing and measuring on the live view](docs/screenshots/measure.png)

> **Status: beta.** Everything listed here is in place. So far it has been tried on one
> real microscope, a Genesys Logic "Digital Microscope" (`05e3:f12b`). Reports about other
> models are welcome in the [issue tracker](https://github.com/hydranix/benchscope/issues).

## Features

**Live view**
- Direct V4L2 capture that always shows the newest frame and never queues old ones
- Drawn on the GPU, native on Wayland, follows the desktop theme
- Zoom, pan, rotate, mirror, freeze and full screen
- Reconnects by itself when the microscope is plugged in again

**Image**
- Brightness, contrast, gamma, saturation, hue, white balance, sharpening, false color
  and negative, with presets. These work with every microscope, including the many that
  have no settings of their own.
- One-click contrast and white balance, live histogram
- Every setting the camera's driver does offer, remembered per camera

**Drawing and measuring**
- Freehand, arrows, shapes, text and numbered markers that stick to the board while you
  zoom and pan
- Distance, diameter, angle and area in mm, µm, mil or inch, after calibrating with
  anything of known size
- Scale bar, grid and crosshair

**Focus**
- Highlighted sharp edges and a focus meter for manual focus rings
- Focus stacking: merges several pictures into one that is sharp from the board to the
  top of a tall part

**Comparing**
- Lays a picture of a good board over the live view as overlay, difference, split or
  blinking, and aligns it automatically

**Capture**
- Pictures as PNG or JPEG with drawings and scale bar, or untouched from the camera
- Video without re-encoding, so recording costs neither quality nor processor time
- Time lapse, a folder per job, copy to the clipboard
- Every action can be put on a key or a USB foot pedal

| Image adjustments | Focus aids |
| --- | --- |
| ![Image adjustments with histogram](docs/screenshots/adjust.png) | ![Highlighted sharp edges and focus meter](docs/screenshots/focus.png) |

## Installing

### Requirements

- Linux and a microscope that shows up as `/dev/video*` (UVC)
- Qt 6.8 or newer, KDE Frameworks 6 (Kirigami, qqc2-desktop-style), libjpeg-turbo 3
- To build: CMake 3.25, a C++20 compiler, extra-cmake-modules, Qt Shader Tools

### Arch Linux

```sh
git clone https://github.com/hydranix/benchscope.git
cd benchscope/packaging/arch
makepkg -si
```

### Other distributions

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
sudo cmake --install build
```

Your user must be allowed to open the camera. Most distributions take care of this for
the logged-in user; otherwise add yourself to the `video` group.

## Using it

```sh
benchscope                        # open the last or the first external camera
benchscope --device /dev/video2   # open a particular camera
benchscope --test-pattern         # look around without a microscope
benchscope --list-devices         # list cameras with their formats, sizes and rates
```

A camera built into the computer never opens by itself. Choose it once in the toolbar if
you want to use it.

| Key | Action | Key | Action |
| --- | --- | --- | --- |
| `Space` | Take a picture | `D` | Drawing tools |
| `R` | Start or stop recording | `M` | Measure a distance |
| `F` | Freeze | `P` | Highlight sharp edges |
| `+` `-` `0` `1` | Zoom in, out, fit, actual pixels | `N` | Focus meter |
| `[` `]` | Rotate | `S` | Add to the focus stack |
| `H` `V` | Mirror | `B` `G` `C` | Scale bar, grid, crosshair |
| `F11` | Full screen | `F9` | Side panel |

All keys can be changed in the settings.

**Foot pedals.** Most USB pedals act as a keyboard. Click a key in the settings and press
the pedal to assign it. To make a pedal work while another window has the focus, bind it
to `benchscope --trigger picture` in the shortcut settings of your desktop. `record`,
`freeze`, `timelapse` and `addToStack` work the same way.

**Measuring.** Draw a distance over something of known size, such as two pins of a
2.54 mm header, enter its length in the Measure panel and choose *Set Scale*. The
microscope cannot report its zoom, so add one scale for every ring position you use.

**Slow or lagging picture.** Many cameras lower their frame rate in dim light. Add light,
or turn off *Exposure, Dynamic Framerate* in the Camera panel if the camera has it.

## Reporting problems

Please include the output of `benchscope --list-devices` and, for problems with the
picture, of `v4l2-ctl --all -d /dev/videoN`.

## License

BenchScope is free software under the
[GNU General Public License, version 3 or later](LICENSE).
