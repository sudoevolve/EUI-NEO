# EUI-NEO Modules

`modules/` contains optional feature modules that sit above `core/` and
`components/`.

Modules may compose existing DSL primitives and components, and may expose a
small public API for application code. Platform-specific work must stay behind
module-local boundaries so `include/`, `components/`, and examples do not gain
direct backend dependencies.

Module boundaries:

- `keyboard/`: on-screen keyboard surface and input binding API.
- `serial/`: cross-platform serial discovery, connection, and I/O.
- `plot/`: opt-in scientific plotting, acquisition waveforms, and export.
- `ffmpeg/`: dynamic texture demo and opt-in video decoding example; no public decoder library target.

CMake behavior:

- `EUI_ENABLE_MODULES` is enabled by default for a direct top-level EUI-NEO
  source build and disabled by default when EUI-NEO is added to another
  project. This keeps consumer builds focused on the application's targets.
- When enabled, CMake scans `modules/` by default.
- A module is added only when its directory contains `CMakeLists.txt`.
- Missing module directories are skipped without an error.
- Present modules may start as header-only `INTERFACE` targets and grow into
  compiled targets later.
- Installed modules keep the same `eui::module_*` target names as source-tree
  builds.
- Module examples and tests live under each module's `examples/` and `tests/`.
  Module-local `cmake/Build.cmake` scripts register them after the framework's
  app helpers are available. `EUI_BUILD_APPS` controls keyboard, serial,
  dynamic texture, and plot examples; `EUI_BUILD_TEST_FIXTURES` controls their tests.
  The FFmpeg video player is enabled
  separately by `EUI_BUILD_FFMPEG_VIDEO_EXAMPLE` (OFF by default).
- Examples use `eui_neo_configure_bundled_app()` to share the framework output
  directory and register in `eui-runtime-apps.txt`, the release packaging manifest.
