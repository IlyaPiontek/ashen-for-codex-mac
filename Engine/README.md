# Ashen for Apple Silicon

**1.1-mac** is the local version label for the shared renderer extracted from the second production build of IGNITION. The launcher, engine and starter template can create a film in a fresh workspace without any existing production. See [Start Here](../README.md) for a reusable film prompt.

## Run

From the workspace root, use `./ashen` to see the available commands. The launcher resolves paths relative to itself, so moving the workspace does not change the setup.

| Command | Result |
| --- | --- |
| `./ashen check` | Check the Mac graphics context, compiler and FFmpeg tools |
| `./ashen list` | Show active projects and historical films |
| `./ashen new "Evening Tide" --seconds 12 --fps 24` | Create a self-contained scene in Films with 288 frames |
| `./ashen proof "Evening Tide" 0 143 287` | Render full-quality PNGs for selected frames |
| `./ashen preview "Evening Tide" --start 24 --end 72` | Review two seconds of video and matching audio |
| `./ashen render "Evening Tide"` | Produce an MP4 at the project's master quality and save selected stills |

Number frames from zero. The end frame is exclusive. For shorter tests, override quality with `--width 960 --scale 1 --samples 1`. Widths are multiples of 32 at 16∶9. Scale sets the spatial resolution multiplier and samples sets the number of shutter samples. Preview and render accept `--silent`. Use `--mode` for production-specific versions and camera overrides. Positive integers are available except 6, which is reserved for reflections.

The launcher refuses duplicate project names. Jobs write to separate timestamped directories in the film's **Renders** folder. Each successful job includes a settings snapshot and a report with GPU, render time and total time. Movies are checked for frame count, dimensions, video duration and track presence before receiving their final name.

## Clip breakdowns

Each proof, preview and render writes **Breakdown.md** and a structured **breakdown** in **report.json**. Construction starts with `./ashen new`. Run `./ashen begin "Title"` before work on a new clip or revision within an existing project. This updates only the current clock in Production. The end is the latest saved change in Scene, Look, Assets, Tools or film.json. This elapsed interval includes iteration and any pauses. Repeating a render without edits keeps it stable. Projects without clocks show a file-based estimate for short intervals or an untracked value.

The report counts full scene triangles at each shutter sample, including geometry outside the view. Each group of three vertices counts once. Additional shadow, reflection and post passes do not multiply this count. Shots and frame counts use the actual job range.

## Build a film

1. Edit [film.json](../Templates/Starter/film.json) in the newly created project. Set title, total frames, integer frame rate, cut points, proof frames and master settings. The first cut is always zero. For 10 seconds at 30 fps, two equal shots use 300 frames and `"cuts": [0, 150]`. Leave the end frame out of the list.
2. Replace the sample in [Scene/scene.h](../Templates/Starter/Scene/scene.h). The entry point is `void compose(int mode)`. Build the environment first and return early for mode 6, which captures six views of the reflection environment. For other modes draw the action and set a camera. Add local headers in Scene as needed.
3. Put textures and sound under **Assets**. Set `"audio": "Assets/mix.m4a"` to include a soundtrack. A full-length AAC stream within 50 ms of picture length is copied without re-encoding. Excerpts and other sound formats are encoded to AAC. Supply a mix covering the full edit. Without an audio entry, output is silent. Optional `"audio_by_mode": {"2": "Assets/alt.wav"}` selects a different full-length soundtrack for `--mode 2`. Other modes retain the default track.
4. Use **Look** for local shader changes. Use **Reference** for briefs and source media. Keep render-time paths inside the film. The engine includes a default 4 × 4 material texture atlas. A film can provide its own `atlas` and `decal` paths.
5. Check stills, play the preview and refine the project before rendering the master. For reuse, keep the launcher, Engine and Templates together. Copy a film's film.json, Scene, Assets and Look alongside them to transfer an existing production.

### Scene helpers

The [native geometry library](Native/ashen.h) uses Z up. Camera focal length is in millimetres. Use `camera(eye,target,lens,aperture,focus)` with a positive aperture and a target away from the vertical camera axis. Focus defaults to the target distance. A scoped `Place` transforms everything inside that scope. Helpers include box, ball, ring, disc, cyl, cable, rod, label and quad.

| Value | Meaning |
| --- | --- |
| `S` | Shot number starting at 1 |
| `T` | Time in seconds from film start |
| `t`, `dur`, `u` | Seconds into the shot, shot length, normalized progress |
| `E(a,b)`, `U(a,b)` | Smooth interpolation over shot seconds or normalized progress |
| `mode` | 0 for normal shots, 6 for the reflection probe, other positive integers for alternate views or versions |

For floor reflections, place material FLOOR at Z = 0 and list the relevant shot numbers in `floor_shots`. An empty list turns off the reflection pass. Omitting the field enables it for every shot. Optional settings include `probe_frame`, `shutter_locks` and `title_card` with start, fade_in, fade_out, black and subtitle fields measured in frames except the subtitle.

### Human movement

Include [human_form.h](Native/human_form.h) after the native geometry library to use the optional, stateless `skeleton::form` helpers. Keep angles in radians. Use the same length unit throughout a chain. A pelvis takes half the hip spacing, then `support` limits its height against both ankles. Use `clavicle` for shoulder rotation, `reach` for a free arm and `supportArm` to transfer weight to a planted hand. Pass its root displacement to `yoke` for the shirt. For a flexing sleeve or trouser leg, sweep a section along `JointArc::at` with signed distance from the joint, negative on the first limb. Choose a bend radius greater than the thickness of the cloth section and use a consistent lateral hint. Film code owns proportions, reach limits, prop contact, timing and styling. Existing films opt in individually.

Run `bash Engine/Tests/human_form.sh` from the workspace for a desktop-free test. To add an independent body size, pass a local editable `.humanoit` project as its only argument. That optional check reads the pinned local editor packages and passes six average lengths to the native test process. No model, animation or measurements are needed at render time.

### Lighting and post-processing

The loader uses the film's Look files before defaults in [Shaders](Shaders/). Copy [lighting.glsl](Shaders/lighting.glsl) into Look to change the two light directions, shadow masking, glass opacity and reflection volume. The surface shader accepts lights, accents, decals, glass, contact, grade, emitters and spill snippets. The post shader accepts bloom, effects and transition snippets. Use the corresponding name with a .glsl extension. An optional Scene/camera_motion.h can define `inline void moveCamera(V &eye, V at)` for camera movement shared by that film's shots.

### Optional production settings

* Set `"work_range": [first, end]` with integer frame numbers to limit preview and render jobs while a sequence is in progress. The end is exclusive. Explicit `--start` or `--end` takes precedence and audio stays on the project clock. Remove this field when the whole cut is ready.
* `"full_precision_depth": true` keeps camera depth and colour in a 32-bit floating-point target. The default is half precision. Both surface and post shaders may sample an optional project `decal`.
* `"edit_points": {"2": [105, 121]}` counts extra camera cuts for mode 2 in production reports. These frame numbers leave the animation clock and native scene IDs unchanged.
* `"shutter_intervals": [{"start": 4, "end": 10, "fraction": 0.2}]` gives a shot a different exposure as a fraction of a frame, optionally restricted to a `mode`. The start is included and the end excluded. The default is 0.43. Explicit shutter locks still take priority.
* `"surface_maps": {"ink": "Assets/ink.png"}` binds a film texture to the matching `uniform sampler2D ink` in the surface shader. Each entry uses a separate texture unit starting at 7. Images use RGB with mipmaps, with the top row at v = 0. Unused uniforms are skipped.
* [Native/dualskin.h](Native/dualskin.h) supports rigid joint transforms and skinning with up to four influences per vertex. Include it after `ashen.h`. A default `dualskin::Transform` is the identity. Call `set(bindStart, bindEnd, posedStart, posedEnd)` to align a link by the shortest rotation and position its start. The caller supplies links with fixed lengths. Call `dualskin::deform(palette, indices, weights, bindPoint)` with four unsigned byte indices and four float weights in decreasing weight order. Use consistent units and a common coordinate system for all links. [Tests/dualskin.cpp](Tests/dualskin.cpp) checks pivot alignment and quaternion blending.
* [Native/ambient.h](Native/ambient.h) provides an optional CPU bake for static geometry. Include it from a scene header. Call `ambient::bake(vertices, lightCenter, halfAxisU, halfAxisV, distance, rays, filter)` once and reuse the baked mesh. The filter receives a material ID and world-space triangle centroid. Negative values exclude the face, zero preserves it, and positive values request subdivision above the returned area. The mesh contains occlusion in `col.w` and sky obstruction in `nor.w`. Neither changes the default shaders. Use outward-facing normals.

## Mac requirements

Tested on Apple M5 with macOS system Python 3.9.6, NumPy 2.0.2, Pillow 11.3.0, Apple Clang with the macOS SDK, Helvetica Neue and FFmpeg/ffprobe 8.1. Setup installs ModernGL 5.13.0 and glcontext 3.2.0 in a project virtual environment. Other Python versions need compatible builds of those modules.

C++ on the CPU prepares scene geometry. ModernGL submits rasterization, shadows, material shading, reflections and post-processing through Apple's OpenGL 4.1 Metal-backed driver. The renderer requires an Apple Silicon graphics context in a signed-in desktop session. FFmpeg uses Apple's H.264 VideoToolbox encoder with software fallback disabled. Title typography uses Pillow. These stages explain why CPU activity remains visible during GPU rendering.

## Native accuracy and reuse

Films can opt in through Production/native.json. [Native workflow](../docs/3d-production.md#native-projects) covers sampling, verified build and delivery reuse and the read-only audit command. The existing proof, preview and render commands select this profile automatically. Mode and frame numbering are unchanged.

## Optional Studio backend

Use `./ashen studio --help` for one-based Blender jobs, local comparison, checked delivery and revision history. See [production and review](../docs/3d-production.md). Native projects keep their existing frame numbering and renderer.


## Interactive Mac games

Use Engine/Live/mac_window.h for ASHEN games. Create AshenWindow with interactive enabled, call show() after AppKit launch, route key events through shortcut() and call pixels() before each draw. Pass the resulting backing dimensions to Live::resize and the output viewport. Use AshenCanvas for both the HUD and its inverse pointer mapping. Resize CPU drawing surfaces together with the GPU targets. Screen points are for AppKit layout only. Keep proof and movie jobs on their fixed output dimensions.

Verify native fullscreen launch, Control + Command + F, an arbitrary window aspect ratio, HUD alignment and matching backing and framebuffer sizes. The Durban player implements a --smoke path for this.

## Two-Mac native rendering

See [team setup and benchmark](../docs/team.md) for ./ashen render --team and ./ashen worker.
