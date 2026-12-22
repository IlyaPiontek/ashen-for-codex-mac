# ASHEN for Apple Silicon

[![ASTRA in the workshop](Examples/ASTRA.jpg)](https://github.com/IlyaPiontek/ashen-engine/releases/download/v1.1-mac/ASTRA.mp4)

[Download ASTRA · 30 seconds](https://github.com/IlyaPiontek/ashen-engine/releases/download/v1.1-mac/ASTRA.mp4)  ·  [Download Gyroscope · 4 seconds](https://github.com/IlyaPiontek/ashen-engine/releases/download/v1.1-mac/Gyroscope.mp4)

This Mac fork of [Nick’s Ashen Engine](https://github.com/nkieswetter/ashen-engine) includes the native renderer, editable scenes, procedural models, texture atlases and two finished silent films. ASTRA’s video stream is preserved from Opening 03. The reference soundtrack is omitted.

## First render

Use a native Apple Silicon terminal in a signed-in Mac desktop session. Tested with Apple M5, Xcode Command Line Tools, system Python 3.9.6 and Homebrew FFmpeg with VideoToolbox. Install missing tools with `xcode-select --install` and `brew install ffmpeg` as needed.

```sh
git clone https://github.com/IlyaPiontek/ashen-engine.git
cd ashen-engine
./setup-mac.sh
./ashen proof ASTRA 330
./ashen preview ASTRA --start 330 --end 390
```

Setup installs pinned Python wheels into .venv and checks the GPU and encoder. Rendering works offline after setup. Run trusted scenes only. The renderer compiles and executes local C++.

For the full 12-shot opening run `./ashen render ASTRA`. Look in `Films/ASTRA/Renders` for timestamped output, settings, report.json and Breakdown.md. To build the starter film instead, run

```sh
./ashen new Gyroscope --seconds 4 --fps 24
./ashen render Gyroscope
```

## Inside the fork

- [ASTRA](Films/ASTRA/Scene) includes the workshop, coachwork, wheels, cabin, driver animation and camera cuts. [Artwork](Films/ASTRA/Assets) includes the instrument graphics generator, plate and material maps.
- [Gyroscope](Templates/Starter/Scene/scene.h) shows nested transforms, brass rings and studio lighting. The [shared atlas](Engine/Materials/atlas.png) supplies default materials.
- [Renderer guide](Engine/README.md) covers scene authoring, camera controls and quality settings. C++17 builds geometry. GLSL shades it through Apple’s Metal-backed OpenGL driver. Python coordinates FFmpeg H.264 VideoToolbox output with software fallback disabled.
- Version 1.1 enables the native build cache for ordinary scenes. It hashes preprocessed source, compiler version, platform and flags. Repeat builds verify the cached library and load fresh scene state. Per-job reports include native_build.cache_hit and timing. Delete a film’s .build folder to clear its cache while idle.
- [Production options](docs/3d-production.md) and [two-Mac rendering](docs/team.md) are optional. Supply your own pairing certificates. For synthetic actor tests install Node and run `npm ci --prefix Engine/Viewport` followed by `./ashen human test`. No private actors are included.

## Verification and credits

Run `.venv/bin/python3 -B -m unittest discover -s Engine/Tests -p '*_test.py'` and `.venv/bin/python3 -B Engine/Tests/surface_options.py` after setup. See [example timing](Examples/Breakdown.md).

Ashen Engine was created and directed by Nick, with AI-assisted development. Copyright 2026 Nick. This fork adapts the engine, setup, examples and tests for Mac. See the [original Windows guide](Upstream/README.md), [upstream notice](Upstream/NOTICE) and [licensing scope](Upstream/NOTICES.md). The upstream notices describe the named upstream materials. No additional license is granted here for the Mac film assets.
