# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the
project uses [Semantic Versioning](https://semver.org/).

## [Unreleased]

## [0.1.0] - 2026-12-25

First beta.

### Fixed
- The computer no longer goes to sleep during a recording or time lapse, even when the screen may turn off
- `--device` waits for a camera that is not plugged in yet instead of calling it unusable
- Try Again works after BenchScope was started with an unusable camera

## [0.0.10] - 2026-12-25

### Fixed
- Automatic contrast now says when the picture is too dark or even to adjust, instead of doing nothing

## [0.0.9] - 2026-12-25

### Fixed
- The tests pass without a display, so packages also build over SSH and in clean build environments

## [0.0.8] - 2026-12-25

### Added
- Settings page: capture folder, file names, JPEG quality and a key for every action, including USB foot pedals
- `--trigger` runs an action in the open window, for desktop-wide shortcuts
- One-click automatic contrast for cameras without settings of their own
- The screen stays on while the camera runs
- Readable names for cameras that report cut-off ones
- Manual page, screenshots and desktop actions

## [0.0.7] - 2026-12-25

### Added
- Focus peaking and a focus meter that remembers the sharpest position
- Focus stacking: aligns and merges a series of pictures into one that is sharp everywhere
- Compare with a reference picture as overlay, difference, split or blinking, with automatic alignment

## [0.0.6] - 2026-12-25

### Added
- Pictures as PNG, JPEG or the untouched camera original, with drawings, scale bar and physical resolution
- Video recording that stores the camera's own pictures without re-encoding, or the picture as shown
- Time lapse as video or as single pictures
- A folder per job, file name templates, gallery with thumbnails, copy to clipboard

## [0.0.5] - 2026-12-25

### Added
- Drawing tools: freehand, arrow, line, rectangle, ellipse, text and numbered markers, with undo and redo
- Measurements: distance, diameter, angle and area in mm, µm, mil or inch
- Calibration from any object of known size, with one named scale per zoom position
- Scale bar, grid and crosshair

## [0.0.4] - 2026-12-25

### Added
- Camera panel with every setting the driver offers, saved per device and restored on connect
- Image panel: brightness, contrast, gamma, saturation, hue, warmth, tint, sharpening, false color and negative
- Pick a white point in the picture, compare with the original, save own presets
- Live red, green and blue histogram

## [0.0.3] - 2026-12-25

### Added
- Low-latency live view: memory-mapped V4L2 capture that always shows the newest frame, drawn on the GPU
- MJPEG, YUYV, UYVY, NV12, I420 and greyscale cameras
- Camera and picture mode selection, remembered per device, with automatic reconnect
- Zoom, pan, rotate, mirror, freeze frame and full screen
- Status bar with frame rate and capture-to-screen latency
- `--device`, `--test-pattern` and `--fullscreen` command-line options

### Fixed
- Devices are listed in natural order (video2 before video10) regardless of the system locale.

## [0.0.2] - 2026-12-19

### Added

- V4L2 device discovery: capture nodes, formats, frame sizes and frame rates (metadata and codec nodes are filtered out)
- Hotplug monitoring through udev, exposed as a device list model
- `--list-devices` command-line option prints every camera with its formats, sizes and frame rates
- QML lint test and continuous integration on Arch Linux

## [0.0.1] - 2026-12-16

### Added
- Project skeleton: CMake build, Qt 6 / Kirigami application shell, desktop entry,
  AppStream metadata, icon, Arch Linux PKGBUILDs.
