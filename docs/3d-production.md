# Production and review

## Native projects

By default the renderer caches compiled C++ in each film’s .build directory. To enable movie verification and reuse, save this as Production/native.json under the film.

```json
{
  "version": 1,
  "local_clock": false,
  "balanced_samples": false,
  "float_accumulation": false,
  "compile_cache": true,
  "job_cache": true,
  "verify_movie": true
}
```

List extra scene files read at runtime in the optional scene_assets array using paths relative to the film. Use --fresh to bypass job reuse. Use ./ashen audit ASTRA to inspect a completed native-profile job without rendering. Compare decoded frames, lighting, motion and cuts before accepting the result.

## Studio

Stroke is an optional Blender assembly and regression fixture. Use ./ashen studio --help for the separate Studio pipeline. The Apple Silicon quick start uses only the native renderer.
