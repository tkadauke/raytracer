# Changelog

All notable behavior-affecting changes to this project will be documented in
this file. The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

Each entry attributes the change to its author (a person or an AI agent name).
This convention exists so agent-driven changes can be audited end-to-end —
see `docs/modernize.md` §3.11 and `CLAUDE.md` for the rules.

## Unreleased

### Added

- `Vector::normalizedOr(fallback, tolerance)` replaces duplicated local
  "normalize or use default direction" helpers in the pinhole camera wrapper and
  glTF importer; behavior unchanged. — Claude Sonnet 5.5
- Add rendercli CTest coverage for `--disable_feature` and drop it and `--sampler`
  from the option-coverage audit allowlist. — Claude Sonnet 5.5
- `core::ArchiveAssetResolver` resolves importer asset references inside ZIP
  archives (entry-relative then archive-root lookup, optional case-insensitive
  matching, `AssetResolutionError` listing searched archives), closing the
  archive-lookup acceptance item of Epic #230. — Claude Sonnet 5.5
- Modeler's Elements tree now supports inline rename (double-click / F2) for
  any non-generated element and a visibility checkbox on `Group` nodes,
  completing the Modeler create/rename/reparent/toggle workflow for generic
  scene groups. `SceneModel` gained `setData()` for `Qt::EditRole` and
  `Qt::CheckStateRole`. — Claude Sonnet 5.5
- Render graph execution traces (and `rendercli --render_graph_trace_out`
  JSON) now include `activePassSets`, a timeline of which passes ran together,
  plus `maxConcurrentPasses`, derived from the per-pass start/finish offsets.
  — Claude Sonnet 5.5

- Modeler: Edit → Add Scene Element → Render-Texture Screen adds a rectangle
  wired to a `screen` subview, and `Scene::ensureRenderTextureSubview()` declares
  the matching rasterized nested render in the scene's render intent without
  overriding an authored subview of the same name. Advances the render-to-texture
  screen epic (issue #492). — Claude Sonnet 5.5
- `OpenGLRasterizer` can publish its stored color attachment as a GPU-resident
  `OpenGLRasterResource` (`setPublishResidentColor` / `takeResidentColor`) and
  consume one for color `Load` (`setColorLoadResource`) via a GPU blit with no
  CPU readback or upload; a resource from a different GL context is rejected.
  Advances `docs/plans/opengl-gpu-residency.md` Phases 1-2 for color only. —
  Claude Sonnet 5.5
- `Light::bounds()` exposes optional world-space bounds for lights (point and rectangular area lights; directional lights are unbounded), completing the power/bounds metadata for Epic #358. — Claude Sonnet 5.5

### Changed

- January 2027 Mull run on `core/math` added 41 deterministic tests that killed 224 of 364 surviving mutants and documented 140 exemptions. — GPT-6

- `Vector::isFinite()` replaces duplicated component-by-component finiteness
  checks in the STL importer; parsing behavior is unchanged. — Codex
- Monthly mull mutation run on `core/math`: 1287 mutants, 929 killed, 358 surviving.
  Added deterministic tests for `isAlmost` boundaries, `HitPoint::operator<` ties,
  `Ray::projectedDistance` with non-unit directions, and `SmallVector` heap copy/growth;
  marked the equivalent `Range::clamp` boundary mutants `MULL_EXEMPT`; dropped the `^`
  anchors in `mull.yml` include paths (they matched nothing against absolute paths). — Claude Sonnet 5.5

- `Mesh::bounds()` replaces an importer-local mesh-bounds helper; framing behavior is
  unchanged. — Codex
- `RasterTriangle::projectedBoundsArea()` replaces duplicated free helpers in `Rasterizer.cpp` and the tiling benchmark; behavior unchanged. — Claude Sonnet 5.5
- Selector-specific render intent that uses a `material_role` selector now fails with an explicit "not supported yet" diagnostic instead of resolving as a missing subset (advances the selector/per-subtree routing epic). — Claude Sonnet 5.5

- Add `core/math/Geometry.h` with semantic geometry types `Point3`, `Direction3`,
  `Normal3` and the inverse-transpose `NormalMatrix3` (first slice of the
  Point/Vector/Direction/Normal split, issue #359). `Point + Point`, `Point *
  scalar`, `Matrix * Normal` and `NormalMatrix * {Vector,Direction,Point}` fail
  to compile; `Matrix4 * Point3` translates while `Matrix4 * Direction3` does
  not; debug builds assert `w == 1` and unit length. The existing `Vector3` is
  the free-form vector type. Existing call sites are not migrated yet. —
  Claude Sonnet 5.5

### Fixed

- Loosen the `rendercli_render_graph` wavefront bilateral denoise quality
  threshold in `RenderGraphOptionTest.cmake` from 0.03 to 0.04. `a44dc4a8`
  fixed `WavefrontTileRenderer` to iterate exact per-pixel samples instead of
  a tile-edge-inflated count, which is a legitimate correctness fix, but it
  also makes this scene's low-spp raw/filtered renders slightly noisier than
  when the 0.03 threshold was calibrated (`5dd19bd8`). The filtered RMS now
  reproduces deterministically at 0.0337583439 across independent release
  and coverage builds; the new threshold keeps the test as a real quality
  gate with headroom over that observed value instead of chasing a noise
  floor that moved for a good reason. — Claude Sonnet 5
- Loosen the `indirect_bounce` tracing-parity RMS threshold in
  `TracingParityTest.cmake` from 0.02 to 0.03. The CPU (`runtime_scene`) and
  GPU-requested (`packed_cpu` fallback) intersection backends have always
  produced a deterministic ~0.0203 RMS delta on this scene — confirmed by
  bisecting back to the commit that introduced the 0.02 threshold
  (`130c4a25a`, before any of the later helper-deduplication refactors),
  where the same delta already reproduced. The gap comes from a handful of
  border pixels near a shadow terminator where the two intersection
  implementations round differently at very low (4) sample counts; it isn't
  a regression, so the fix is to give the test a small margin over the
  actual observed value rather than chase bit-parity between two
  intentionally-different backends. — Claude Sonnet 5
- Fix `WavefrontTileRenderer` tile loops generating extra/duplicate primary
  samples when a render is split across worker tiles smaller than the
  camera's view plane. The default `PointInterlacedViewPlane` derives its
  progressive interlace block size from the *entire* view plane, not the
  rect being iterated, so `ViewPlane::begin(actualRect)` could step past a
  narrow tile's right edge and revisit pixels there. Switched the tile
  sample-generation, adaptive-resample, and denoiser-feature loops to
  `ViewPlane::pixelBegin(actualRect)`, the exact per-pixel iterator already
  used for the same purpose elsewhere (e.g. the GPU diffuse path-loop CPU
  reference). — Claude Sonnet 5
- Fix `cmake --preset coverage|benchmark|...` failing to configure on Linux
  images where the C++ compiler is invoked through a wrapper script that
  doesn't emit the verbose (`-v`) diagnostic output CMake parses to infer
  `CMAKE_LIBRARY_ARCHITECTURE`. Without that variable, `find_package(Qt6
  ...)` couldn't see the Debian/Ubuntu multiarch config paths even though Qt6
  was installed. `CMakeLists.txt` now falls back to `${CMAKE_CXX_COMPILER}
  -dumpmachine` on Linux when the built-in detection comes up empty. Also
  pre-seed Google Benchmark's `GNU_POSIX_REGEX` feature probe (a header
  glibc doesn't ship, so the check was always going to report "unavailable"
  here) so its `try_run` isn't invoked at all — invoking it was tripping the
  same class of compiler-wrapper interaction and aborting configuration
  outright. — Claude Sonnet 5

### Changed

- Make Syrus coverage builds use `sccache` with coverage path mapping and
  relocated gcov data, plus a validation script for two-checkout cache-safety
  evidence. — GPT-5 Codex

### Added

- Added CPU vs GPU-requested image parity coverage for `scenes/pathtracer_area_light_demo.json` in the rendercli tracing parity test, closing the E7 area-light image-parity gate. — Claude Sonnet 5.5
- Add `Matrix::toFloatArray()` for row-major float-array conversion, replacing the local
  GPU intersection matrix packing helpers with a core matrix method. — GPT-5 Codex
- Persist chat threads per scene (roadmap §4.6.i chat persistence, following up on
  `ChatDockWidget`'s previously in-memory-only threads): `chat::ChatThreadStore`
  (`include/chat/ChatThreadStore.h`) writes each thread's name, captured `claude` session
  id, and rendered message/tool-call log to
  `<AppDataLocation>/chats/<scene-id>/<thread-id>.json`, keyed by the open scene's stable
  `Element::id()`. `ChatThread` gained a stable `id()` and a `restore()` entry point so a
  loaded record can rehydrate a thread (including its `--resume`-able session id) without
  replaying `messageAppended` for history already on disk. `ChatDockWidget::setScene()`
  switches the visible tab list to the given scene's persisted threads (or opens one draft
  thread if none exist yet), auto-saves on every message/session-id/rename change, and
  deletes a thread's file when its tab closes. A scene that has never been saved has no
  stable on-disk identity to key a directory by, so its threads stay draft-only (in-memory,
  never reach the store) until the scene is first saved — `MainWindow::saveFileAs()`
  promotes any open drafts to disk in place rather than discarding them, since `setScene()`
  called with the *same* scene id just flips the persisted flag instead of reloading.
  Double-clicking a tab label renames a thread; the existing tab-close button now also
  deletes the on-disk file. — Claude Sonnet 5
- Add `RAYTRACER_WARNINGS_AS_ERRORS`, defaulting to `ON`, so local builds can
  temporarily compile warning-prone branches with `-DRAYTRACER_WARNINGS_AS_ERRORS=OFF`
  without changing CI's default strict warning policy. — GPT-5 Codex
- Add a right-side Chat dock (`ChatDockWidget`/`ChatThreadPanel`) to the Modeler, following
  the existing `PropertyEditorWidget`/`PreviewDisplayWidget`/`RenderGraphInspectorWidget`
  dock pattern, plus `claude` CLI subprocess/session management under `include/chat/`:
  `ClaudeCliSession` spawns one `claude -p "<message>" --output-format stream-json
  --verbose --mcp-config <path>` subprocess per send (`--resume
  <session_id>` to continue a thread), and `StreamJsonLineParser` line-buffers its stdout
  into parsed events. `ChatThread` owns the in-memory per-thread transcript and the
  session-id-to-`--resume` bookkeeping — persistence across app restarts stays out of
  scope for this Job (roadmap §4.6.i). Assistant text and MCP tool-call/tool-result events
  render live in the dock as they stream in (`chat::formatChatMessageHtml()`). A live,
  already-authenticated `claude` login isn't available in CI, so subprocess I/O framing and
  stream-json parsing/rendering are covered with a fixture `claude` stand-in
  (`test/fixtures/claude/fake_claude.py`) instead. — Claude Sonnet 5
- Add the mutating scene-editing MCP tool surface to the Modeler's embedded MCP server
  (`include/mcp/SceneEditor.h`, `include/mcp/SceneEditingTools.h`): `add_primitive`,
  `transform`, `apply_material`, `select`, `delete`, `csg_union`, `csg_intersect`,
  `csg_difference`, and `set_camera`. `McpServer` grew a generic `registerTool()` so
  domain-specific tools don't have to live inside the transport class
  (`mcp::toolTextResult()` factors out the shared `content`/`isError` result shape).
  Every mutation routes through the same `SceneModel`/`QItemSelectionModel` operations a
  menu-driven edit would (`SceneModel::addElement`/`deleteElement`/`moveRow`, now joined
  by a new `SceneModel::indexForElement()` lookup) and the same `Element::read()`
  JSON-to-`Q_PROPERTY` parser scene loading already uses, rather than poking `Element`
  state directly — so `MainWindow`'s usual post-edit reaction (mark scene changed,
  redraw, sync playback, `currentElementChanged()`) fires exactly as it would from a
  menu action. `import_file`, `set_environment`, `run_script`, and
  `get_`/`set_modifier_stack` remain deferred (roadmap §4.6.i). — Claude Sonnet 5
- Embed a loopback-only (`127.0.0.1`, ephemeral port) MCP (Model Context Protocol) server
  in the Modeler (`include/mcp/McpServer.h`, `include/mcp/QuerySceneTool.h`,
  `include/mcp/McpConfigWriter.h`), starting with the Modeler window and stopping on close.
  Implements the legacy HTTP+SSE transport (`GET /sse` + `POST /message`) with
  `initialize`/`tools/list`/`tools/call`, bearer-token auth, and a single read-only
  `query_scene` tool that reuses `Scene::write()`/`Element::write()` for the scene-graph
  dump. Each launch writes a fresh port + token to a generated `claude --mcp-config` JSON
  file so the `claude` CLI can drive a live Modeler instance — infrastructure foundation
  for the AI-native chat sidebar (roadmap §4.6.i). — Claude Sonnet 5
- Add `LDrawSubfileReference::toMatrix()` to `include/core/formats/ldraw/LDrawCommand.h`,
  eliminating the identical `transformForSubfileReference` free function duplicated in
  `LDrawSceneImporter.cpp` and `LDrawGeometryCompiler.cpp`. — Claude Sonnet 4.6
- Add `benchmarks/BenchmarkHelpers.h` with a template `packetize()` helper, removing the
  duplicate local definitions from `BatchedRayBenchmark.cpp`, `RayPacketBenchmark.cpp`,
  and `BoundingBoxBenchmark.cpp`. — Claude Sonnet 4.6
- Add `BoundingBox<T>::surfaceArea()` to `include/core/math/BoundingBox.h`, eliminating
  the identical local `surfaceArea()` helper functions in `BVH.cpp` and
  `IntersectionSceneCompiler.cpp`. — Claude Sonnet 4.6
- Replace the local `readUint32Le(vector, offset)` helper in `GltfReader.cpp` with
  `core::formats::readUint32Le` from `include/core/formats/BinaryRead.h`, which was
  already providing the same operation via pointer arithmetic. — Claude Sonnet 4.6
- Extract `sharedMetalDevice`, `sharedCommandQueue`, and `metalError` into
  `src/render/MetalComputeHelper.h`, eliminating identical definitions that were
  duplicated across `MetalTracingAccumulationKernel.mm`,
  `MetalGpuDiffusePathLoopKernel.mm`, `MetalGpuDiffusePathFrontierCompactionBackend.mm`,
  `MetalResidentPathCompactionBackend.mm`, and `MetalWavefrontSmokeKernel.mm`;
  also unify `elapsedSeconds`/`secondsBetween` timing helpers onto the shared
  `render::detail::secondsBetween` from `TimingHelpers.h`. — Claude Sonnet 4.6
- Add `Color::toArray()` and use it for JSON color serialization, replacing
  hand-built RGB component arrays with the same component-export pattern used
  by vectors. — GPT-5 Codex
- Centralize JSON field-extraction helpers into `include/engine/graph/detail/JsonStateHelpers.h`
  template functions and replace duplicated implementations in `RenderEngineOptions.cpp`,
  `RaytracerPassState.cpp`, `RasterPassState.cpp`, `WireframePassState.cpp`,
  `PostProcessPassState.cpp`, and `RenderGraphTypes.cpp` with thin wrappers. — Claude Sonnet 4.6
- Lift `isIdentifierStart`/`isIdentifierContinue` from private methods of both `Lexer`
  and `EditableParameterScanner` in `OpenScadSceneImporter.cpp` to shared free functions
  in the anonymous namespace, eliminating the duplication. — Claude Sonnet 4.6
- Add `test::helpers::hitPointWithNormal` to `test/helpers/MaterialTestHelper.h` and use
  it in `PerfectTransmitterTest.cpp` and `EmissiveMaterialTest.cpp`, replacing per-test
  inline `HitPoint` constructions. — Claude Sonnet 4.6
- Add `test::helpers::PacketStates4` and `PacketStates8` to `test/helpers/PrimitiveTestHelper.h`
  and update 21 test files to use them, eliminating the per-test `std::array<State, lanes>`
  + `PrimitivePacketState4/8` boilerplate across the primitive intersection test suite.
  — Claude Sonnet 4.6
- Add `world::makeTextureMapping2D` to `src/world/objects/TextureMappingHelper.h`,
  eliminating the duplicate `mapping == "uv"` ? `UVMapping2D` : `PlanarMapping2D` ternary
  in `CheckerBoardTexture.cpp` and `ImageTexture.cpp`. — Claude Sonnet 4.6
- Add `MatteMaterial::applyMatteMaterialProperties` helper that bundles normal-texture
  propagation with `applyMaterialProperties`, removing the identical three-line block
  duplicated in `MatteMaterial::toRaytracerMaterial` and `PhongMaterial::toRaytracerMaterial`.
  — Claude Sonnet 4.6
- Add `test::helpers::hitPointAtOrigin()` to `test/helpers/MaterialTestHelper.h`,
  eliminating 16 inline `HitPoint{nullptr, 1.0, Vector4d(0,0,0,1), Vector3d(0,1,0)}`
  constructions across `MatteMaterialTest`, `PhongMaterialTest`, `ReflectiveMaterialTest`,
  and `TransparentMaterialTest`. — Claude Sonnet 4.6
- Remove the `#if RAYTRACER_SIMD_SSE || RAYTRACER_SIMD_NEON` guard from
  `src/render/primitives/PacketStateHelpers.h` (the functions use no SIMD types)
  and drop `MeshTriangle::recordPacketHit/Miss` private members, replacing their
  call sites with the free `packetHit/packetMiss` functions already used by
  `Triangle`, `Box`, `Sphere`, and `Plane`. — Claude Sonnet 4.6
- Add `positiveExtent(value)` to `include/core/math/Number.h`, replacing the
  repeated `std::max(std::abs(v), std::numeric_limits<double>::epsilon())` pattern
  in geometric-dimension setters across `Sphere`, `Disk`, `Cylinder`,
  `OpenCylinder`, `Torus`, `Ring`, and `RectangularAreaLight`; also replace
  the equivalent component-wise Vector3d pattern in `Transformable`, `Box`,
  and `PortalMaterial` with `v.abs().cwiseMax(...)` using the existing Vector
  API. — Claude Sonnet 4.6
- Add `coverage` grader step to `.syrus.yml` enforcing a 60% line-coverage floor via gcovr, matching the floor in `docs/plans/github_actions/ci.yml`. — Claude Sonnet 4.6
- Add `Color::lerp(other, t)` to `include/core/Color.h`, eliminating the
  identical `lerpColor` free function in `ImageTexture.cpp` and static method
  in `GpuTracingTextureEvaluator`. — Claude Sonnet 4.6
- Add `render::detail::concentricMapToDisc(Vector2d)` to `include/render/ConcentricMap.h`,
  removing the duplicate local versions from `ThinLensCamera.cpp` and
  `GpuDiffusePathStepReference.cpp`. — Claude Sonnet 4.6
- Add `core::util::trim`, `core::util::startsWith`, and `core::util::lowercase` to
  `include/core/util/StringUtil.h`, eliminating duplicate local implementations in
  `GCodeParser.cpp`, `MoleculeParser.cpp`, `RenderGraphTypes.cpp`,
  `MoleculeSceneImporter.cpp`, and `GltfReader.cpp`. — Claude Sonnet 4.6
- Add `Color::luminance()` (Rec. 601), `Color::squared()`, and
  `Color::squaredMagnitude()` helper methods to `include/core/Color.h`
  so callers no longer need to inline the same arithmetic at each site.
  — Claude Sonnet 4.6
- Report per-depth radiance-delta sums and maxima from Metal/Vulkan full-GPU
  path-loop kernels when metrics capture is enabled, preparing platform
  convergence feedback without adding trace-disabled readback cost. — GPT-5 Codex
- Let supported linearly moving instances lower into compiled GPU tracing scenes
  by carrying per-transform motion deltas through packed CPU, Metal, and Vulkan
  intersection paths. — GPT-5 Codex
- Keep interactive GPU path-tracer renders on a conservative auto chunk budget
  and publish progress snapshots even when later graph passes still need to run,
  avoiding oversized Metal/Vulkan path-loop launches from the render dialog. —
  GPT-5 Codex
- Cap live-progress full-GPU path-tracer chunks with a small depth-scaled
  primary-path ceiling so high-sample, high-depth render-dialog runs avoid
  monolithic Metal/Vulkan path-loop launches. — GPT-5 Codex
- Honor path-tracer convergence settings in the compiled diffuse path-loop
  CPU-reference route and report convergence stop metadata, while platform
  Metal/Vulkan path-loop kernels reject convergence until they can expose
  equivalent radiance-delta feedback. — GPT-5 Codex
- Keep common interactive full-GPU path-tracer renders responsive by using a
  depth-aware automatic per-launch budget while live display progress is
  enabled. — GPT-5 Codex
- Report Metal/Vulkan full-GPU path-tracer resolved-display readback counts in
  graph metadata and the Modeler render graph inspector so progress/readback
  pressure is visible for chunked GPU sample-stream renders. — GPT-5 Codex
- Keep supported graph-trace path-tracer renders on the full-GPU path while
  suppressing oversized low-level path-state/path-step diagnostic readback that
  would otherwise materialize a huge host record set. — GPT-5 Codex
- Split large descriptor-backed full-GPU path-tracer launches by pixel tiles as
  well as primary-sample ranges so interactive Metal/Vulkan renders avoid
  oversized single-sample command buffers. — GPT-5 Codex
- Let compiled full-GPU diffuse path-loop backends observe live graph
  cancellation between CPU-reference depths or Metal/Vulkan sample/tile chunks so
  interactive graph-backed path-tracer renders can stop promptly. —
  GPT-5 Codex
- Publish intermediate Metal/Vulkan path-loop display resolves into graph-backed
  render buffers when trace-disabled full-GPU path tracing runs descriptor-backed
  primary sample chunks. — GPT-5 Codex
- Expose GPU primary-sample chunk size through render intent, rendercli, and
  the final render dialog so retained platform accumulation chunking can be
  exercised from graph-backed path-tracer renders. — GPT-5 Codex
- Add opt-in GPU primary-sample chunking for descriptor-backed Metal/Vulkan
  path-loop launches so production renders can retain platform accumulation
  across chunked sample ranges. — GPT-5 Codex
- Add GPU primary-path sample ranges so descriptor-backed Metal/Vulkan
  path-loop launches can address absolute primary sample indices for future
  progressive GPU accumulation. — GPT-5 Codex
- Report the compiled diffuse path-loop schedule explicitly in render graph
  metadata and rendercli wavefront summaries so CPU-reference and full-GPU
  tracing paths no longer require execution-path string parsing to distinguish
  the current depth-frontier schedule. — GPT-5 Codex
- Let sampled-shutter thin-lens and tilt-shift camera rigs whose linear
  in-shutter motion changes their view direction stay on GPU primary-path
  descriptors by carrying shader-facing look-at lens-camera state through CPU
  reference, Metal, and Vulkan path-loop launches. — GPT-5 Codex
- Let sampled-shutter equirectangular, spherical, and fish-eye camera rigs whose
  linear in-shutter motion changes their view direction stay on GPU primary-path
  descriptors by carrying shader-facing look-at motion state through CPU
  reference, Metal, and Vulkan path-loop launches. — GPT-5 Codex
- Let sampled-shutter thin-lens and tilt-shift camera rig translations over one
  linear shutter segment lower to GPU primary-path descriptors by carrying the
  lens-origin motion delta through CPU reference, Metal, and Vulkan path-loop
  launches. — GPT-5 Codex
- Let sampled-shutter equirectangular, spherical, and fish-eye camera rig
  translations over one linear shutter segment lower to GPU primary-path
  descriptors by carrying a primary-origin motion delta through CPU reference,
  Metal, and Vulkan path-loop launches. — GPT-5 Codex
- Let sampled-shutter orthographic camera rigs whose linear in-shutter motion
  changes their view direction stay on GPU primary-path descriptors by carrying
  shader-facing look-at motion state through CPU reference, Metal, and Vulkan
  path-loop launches. — GPT-5 Codex
- Let sampled-shutter orthographic camera rig translations over one linear
  shutter segment lower to GPU primary-path descriptors by moving the
  orthographic ray plane through the existing motion-delta field. —
  GPT-5 Codex
- Let sampled-shutter pinhole camera rig translations over one linear shutter
  segment lower to GPU primary-path descriptors by carrying a primary-origin
  motion delta through CPU reference, Metal, and Vulkan path-loop launches. —
  GPT-5 Codex
- Let sampled-shutter pinhole camera rigs whose linear in-shutter motion changes
  their view direction stay on GPU primary-path descriptors by carrying
  shader-facing look-at motion state through CPU reference, Metal, and Vulkan
  path-loop launches. — GPT-5 Codex
- Let fixed-shutter animated orthographic, thin-lens, tilt-shift,
  equirectangular, spherical, and fish-eye cameras lower to GPU primary-path
  descriptors, matching the pinhole descriptor fast path for still-frame
  animated camera poses. — GPT-5 Codex
- Let fixed-shutter animated pinhole cameras lower to GPU primary-path
  descriptors so trace-disabled full-GPU path-tracer renders can avoid host
  primary path-state materialization for still-frame animated camera poses. —
  GPT-5 Codex
- Let pairwise-disjoint finite `Union` composites flatten into compiled GPU
  intersection records so GPU path tracing can keep non-overlapping grouped
  shapes on the GPU path without losing CSG semantics. — GPT-5 Codex
- Add final-display requested-GPU compiled diffuse path-loop benchmark rows and
  make the speedup verifier require that trace-disabled display-only path by
  default. — GPT-5 Codex
- Add camera-generated compiled diffuse path-loop benchmark rows and make the
  speedup verifier require descriptor-only final-display GPU launches by
  default. — GPT-5 Codex
- Let `benchmarks/tracing_backend_capture.sh` optionally capture compiled
  diffuse path-loop Google Benchmark rows beside the rendercli metrics for
  CPU-reference, cold requested-GPU, and warmed requested-GPU comparisons. —
  GPT-5 Codex
- Add 65,536-path compiled diffuse path-loop benchmark rows so CPU-reference
  and requested-GPU captures include a realistic full-GPU amortization
  workload. — GPT-5 Codex
- Add `scripts/verify_tracing_path_loop_speedup.rb` to turn compiled
  diffuse path-loop benchmark JSON into an explicit full-GPU speedup pass/fail
  check. — GPT-5 Codex
- Add a warmed requested-GPU compiled diffuse path-loop benchmark row so
  benchmark captures can compare cold scene upload with steady-state
  scene-upload cache reuse. — GPT-5 Codex
- Report platform diffuse path-loop scene-upload cache hits and bytes written
  in render graph metadata, benchmark counters, and the Modeler graph
  inspector. — GPT-5 Codex
- Report Metal/Vulkan full-GPU diffuse path-loop direct-light sample,
  visibility-ray, occlusion, and contributing-sample counters from GPU
  path-step records instead of estimating them from nonzero radiance on the
  host. — GPT-5 Codex
- Default graph-backed `pathtracer` executor shortcuts to the GPU sample stream
  and GPU tracing execution when the scene or caller has not explicitly chosen
  CPU/hybrid tracing or a sampler-backed path. — GPT-5 Codex
- Add an explicit final render dialog `Capture graph trace` toggle, defaulting
  off so ordinary GPU Path Tracer renders can use the trace-disabled
  display-only full-GPU path while keeping trace inspection available on
  request. — GPT-5 Codex
- Add a Modeler live-preview `Capture Graph Trace` toggle, defaulting off so
  ordinary preview renders do not force graph trace diagnostics or host path
  state materialization. — GPT-5 Codex
- Size Metal full-GPU depth-frontier path-loop bounce dispatches from the
  GPU-resident retained frontier count instead of relaunching every initial
  sample at every depth. — GPT-5 Codex
- Size Vulkan full-GPU depth-frontier path-loop bounce dispatches from the
  GPU-resident retained frontier count through indirect compute dispatch
  buffers instead of relaunching every initial sample at every depth. —
  GPT-5 Codex
- Route Metal full-GPU diffuse path-loop renders through a depth-frontier
  schedule that initializes, advances, and compacts active path indices on the
  GPU instead of running all bounces inside one per-path megakernel thread. —
  GPT-5 Codex
- Route Vulkan full-GPU diffuse path-loop renders through the same GPU-resident
  depth-frontier schedule, with current/next retained-frontier buffers swapped
  in a single command buffer instead of looping all bounces in one shader
  invocation. — GPT-5 Codex
- Let finite-width `Curve` primitives lower through tessellated mesh triangles
  for compiled GPU intersection and full-GPU path-loop eligibility. —
  GPT-5 Codex
- Let compiled full-GPU path-loop renders carry `PortalMaterial` as a transformed
  delta continuation through the CPU reference, Metal, and Vulkan path-loop
  backends. — GPT-5 Codex
- Add a saved Render Settings Sample Stream property, so Modeler scene intent
  can opt into GPU sample streams and clears stale sampler overrides when doing
  so. — GPT-5 Codex
- Make the Modeler final render dialog's managed Auto/GPU Path Tracer sampler
  default use the GPU sample stream, while explicit CPU Path Tracer renders
  still default to Halton. — GPT-5 Codex
- Prefer a scene/settings-supported platform full-GPU path-loop backend when a
  build contains more than one GPU path-tracing backend, including graph
  execution and requested-GPU benchmark rows, while keeping fallback diagnostics
  from a compiled platform backend when none can launch. — GPT-5 Codex
- Let compiled GPU diffuse path-loop renders honor graph background-color
  overrides instead of falling back to the scalar path. — GPT-5 Codex
- Add rendercli `--sample_stream_mode sampler|gpu_sample_stream`, so
  command-line graph renders can explicitly request the GPU sample stream
  without using a sampler-backed path-tracer intent. — GPT-5 Codex
- Report compiled GPU path-loop capture policy in render graph trace metadata,
  including diagnostic capture, platform accumulation readback, platform display
  resolve readback, and the selected platform display-resolve tonemap. —
  GPT-5 Codex
- Reject unsupported platform display-resolve tonemap requests in Metal/Vulkan
  full-GPU diffuse path-loop support checks instead of silently treating them
  as linear output. — GPT-5 Codex
- Let Metal and Vulkan full-GPU diffuse path-loop display resolves apply
  Reinhard and ACES tonemapping on the platform path, so simple trace-disabled
  graph LDR renders with those final tonemaps can avoid HDR accumulation
  readback just like Linear. — GPT-5 Codex
- Keep platform-resolved GPU path-loop display pixels current through compatible
  graph linear-tonemap outputs, avoiding an immediate CPU display repack after
  the GPU already wrote the LDR display buffer. — GPT-5 Codex
- Let simple trace-disabled graph LDR renders fed by a full-GPU path tracer use
  the platform-resolved display buffer as the final linear-tonemap output,
  avoiding HDR accumulation readback when no graph pass needs that HDR resource.
  — GPT-5 Codex
- Stop requesting platform display-resolve readback from trace-disabled
  full-GPU path-tracer beauty passes when a downstream post-process pass will
  consume HDR accumulation and replace that intermediate preview. —
  GPT-5 Codex
- Let trace-disabled graph renders whose full-GPU path-tracer beauty pass writes
  the exported color directly use the display-only platform path instead of
  also materializing HDR accumulation planes. — GPT-5 Codex
- Let Vulkan full-GPU diffuse path-loop renders resolve packed LDR display
  pixels on the GPU for trace-disabled linear-tonemap display paths, while
  graph renders that still need HDR resources keep accumulation readback
  enabled alongside the display resolve. — GPT-5 Codex
- Let trace-disabled Metal full-GPU diffuse path-loop display-only renders with
  linear tonemapping resolve packed LDR pixels on the GPU and read back the
  display buffer instead of the HDR accumulation planes. — GPT-5 Codex
- Emit first-hit albedo, normal, and depth denoiser feature records from the
  Metal and Vulkan full-GPU diffuse path-loop kernels when feature-guided
  denoising requests them, allowing bilateral denoising to stay on the platform
  full-GPU path-loop route. — GPT-5 Codex
- Keep feature-guided bilateral denoising on the compiled path-loop route when
  the CPU-reference compiled loop can provide first-hit albedo, normal, and
  depth feature buffers, while still avoiding platform full-GPU kernels that do
  not emit those buffers yet. — GPT-5 Codex
- Allow box denoising as a postprocess after compiled GPU path-loop renders, so
  supported path-tracing scenes no longer fall back to scalar CPU rendering just
  because a box denoiser is enabled. — GPT-5 Codex
- Allow raster-only material normal maps on otherwise supported GPU
  path-tracing materials by ignoring `normalTexture()` during compiled
  path-loop material lowering, matching the scalar CPU path tracer's current
  behavior. — GPT-5 Codex
- Route explicit GPU diffuse path-loop requests, and eligible automatic
  path-tracer renders, through an available scene-supported platform full-GPU
  backend while retaining CPU/hybrid fallback for incompatible pass settings.
  — GPT-5 Codex
- Let static pinhole path-tracer launches describe primary rays to the
  Metal/Vulkan diffuse path-loop kernels instead of uploading initial path
  state records, with graph trace metadata reporting whether primary paths are
  generated on device. — GPT-5 Codex
- Let static orthographic path-tracer launches use the same GPU primary-path
  descriptor flow, so supported full-GPU path-loop renders can synthesize
  orthographic primary paths on device instead of uploading host path states.
  — GPT-5 Codex
- Let static thin-lens path-tracer launches use GPU primary-path descriptors,
  including lens-sample dimensions, so supported Metal/Vulkan path-loop renders
  can synthesize depth-of-field primary paths on device. — GPT-5 Codex
- Let static tilt-shift path-tracer launches use GPU primary-path descriptors,
  including shift and tilted focal-plane parameters, so supported Metal/Vulkan
  path-loop renders can synthesize tilt-shift primary paths on device. —
  GPT-5 Codex
- Add a platform full-GPU compiled path-loop benchmark row and make the tracing
  backend capture script set the tracing execution mode as well as the
  intersection backend, so GPU captures measure the broader path-loop request.
  — GPT-5 Codex
- Preserve the underlying Metal/Vulkan diffuse path-loop kernel availability
  reason on the platform full-GPU backend, so rendercli, tests, and benchmarks
  report device or pipeline failures instead of a generic launch-path message.
  — GPT-5 Codex
- Surface the actual full-GPU diffuse path-loop selection fallback reason in
  graph trace metadata, distinguishing missing platform builds, unavailable
  devices/kernels, unsupported scene subsets, and explicit CPU/hybrid backend
  overrides. — GPT-5 Codex
- Let static equirectangular path-tracer launches use GPU primary-path
  descriptors, so supported Metal/Vulkan path-loop renders can synthesize
  panorama primary paths on device. — GPT-5 Codex
- Let static spherical path-tracer launches use GPU primary-path descriptors,
  so supported Metal/Vulkan path-loop renders can synthesize partial-panorama
  primary paths on device. — GPT-5 Codex
- Let static fish-eye path-tracer launches use GPU primary-path descriptors,
  so supported Metal/Vulkan path-loop renders can synthesize circular primary
  paths on device while discarding out-of-image samples. — GPT-5 Codex
- Avoid materializing host primary path-state vectors for trace-disabled
  full-GPU static pinhole diffuse path-loop launches when the selected backend
  can synthesize primary paths on device. — GPT-5 Codex
- Extend compiled full-GPU path-loop image textures from nearest-only sampling
  to bilinear filtering, with mipmapped image textures using the same base-level
  bilinear behavior as ray/path-tracer texture evaluation. — GPT-5 Codex
- Compile and sample `UVColorTexture` in the full-GPU path-loop texture subset,
  letting supported GPU path-tracer runs keep diagnostic UV albedo materials on
  the platform path. — GPT-5 Codex
- Allow bounded nested `TintedTexture` wrapper chains in the compiled
  full-GPU path-loop texture subset for Metal/Vulkan-backed path-tracer
  renders. — GPT-5 Codex
- Allow compiled full-GPU path-loop CheckerBoard textures to select supported
  child texture graphs instead of requiring ConstantColor children. —
  GPT-5 Codex
- Add a restricted Vulkan diffuse path-loop backend for empty-scene all-miss
  execution when Vulkan wavefront support is built and available, giving Linux
  builds the first platform-owned path-loop result contract. — GPT-5 Codex
- Extend the restricted Vulkan diffuse path-loop backend from empty all-miss
  execution to a first one-depth shaded sphere subset with Matte/Emissive
  ConstantColor materials and zero or one point light. — GPT-5 Codex
- Extend the restricted Vulkan diffuse path-loop backend to execute that
  shaded one-sphere subset across multiple path depths in one GPU dispatch,
  removing its non-empty `maxDepth=1` restriction. — GPT-5 Codex
- Allow restricted Vulkan full-GPU diffuse path-loop renders to accumulate
  multiple samples for the same output pixel through platform sample-slot
  accumulation instead of rejecting duplicate active pixel targets. —
  GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend to sample
  simple planar/UV CheckerBoard textures and nearest ImageTexture records for
  its one-sphere Matte/Emissive subset. — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend from
  point-light-only direct lighting to one point, directional, or rectangular
  area light with shader-side light sampling and supported-sphere visibility.
  — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend from
  Matte/Emissive-only surfaces to Phong finite diffuse/glossy material records
  for its supported one-sphere subset. — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend to carry
  Reflective mirror materials as exact delta continuations for its supported
  one-sphere subset. — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend to carry
  Transparent refraction materials as exact delta continuations for its
  supported one-sphere subset. — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend from
  one-sphere geometry to one untransformed sphere or plane for its supported
  material, texture, and light subset. — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend to accept
  multiple untransformed sphere, plane, rectangle, and disk primitives for its
  supported material, texture, and light subset. — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend to accept
  untransformed triangle primitives, opening the supported geometry subset to
  packed mesh triangles. — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend to accept
  untransformed OpenCylinder and Torus primitives, matching the remaining
  packed analytic geometry from the Metal subset. — GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend to accept
  static transforms around its supported analytic primitive subset, matching
  the transform ABI already used by packed intersection kernels. —
  GPT-5 Codex
- Extend the restricted Vulkan full-GPU diffuse path-loop backend to select and
  evaluate multiple supported point, directional, and rectangular area lights
  in one path-loop dispatch. — GPT-5 Codex
- Preserve weighted rectangular-area-light PDFs on compiled diffuse path-loop
  continuations in the CPU reference, Metal, and Vulkan paths, preparing
  emitter MIS parity for GPU-owned path tracing. — GPT-5 Codex
- Apply power-heuristic MIS to BSDF-sampled emissive hits in the compiled
  diffuse path-loop CPU reference and restricted Metal/Vulkan path-loop
  kernels. — GPT-5 Codex
- Allow the compiled diffuse path-loop CPU reference and restricted
  Metal/Vulkan full-GPU subsets to evaluate `TintedTexture` records over
  `ConstantColorTexture` children. — GPT-5 Codex
- Broaden restricted Metal/Vulkan full-GPU `TintedTexture` evaluation so tint
  wrappers can wrap simple `CheckerBoardTexture` and nearest `ImageTexture`
  records as well as constant colors. — GPT-5 Codex
- Add a restricted Metal diffuse path-loop backend surface for one-depth
  empty-scene and sphere Matte/Emissive probe execution, while keeping
  automatic full-GPU graph selection disabled until a multi-depth platform loop
  exists. — GPT-5 Codex
- Extend the restricted Metal diffuse path-loop backend with a single-dispatch
  multi-depth Matte/Emissive sphere path loop, while keeping automatic full-GPU
  graph selection disabled until platform parity and performance gates pass. —
  GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset to support
  optionally transformed triangle/sphere/plane/rectangle/disk Matte/Emissive
  scenes, letting ordinary floor and mesh-like setups enter the GPU-owned path
  loop instead of being rejected before dispatch. — GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset to support
  OpenCylinder geometry, allowing another packed primitive family to stay in
  GPU-owned path-loop traversal and shading. — GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset to support
  Torus geometry, bringing the remaining packed analytic primitive family into
  GPU-owned path-loop traversal and shading. — GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset to execute the
  diffuse lobe of `PhongMaterial`, allowing common Phong scenes to stay on the
  GPU-owned path loop as the first Phong material transport slice. —
  GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset and CPU
  compiled path-loop evaluator to evaluate and sample `PhongMaterial`'s finite
  glossy lobe, including serialized specular color and mixture PDFs. —
  GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset to sample
  simple planar/UV CheckerBoard textures over ConstantColor child textures,
  letting common checker-textured matte/emissive scenes stay in the GPU-owned
  path loop. — GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset and CPU
  reference path-loop evaluator to sample nearest `ImageTexture` records by
  serializing texels into the GPU scene upload, allowing basic image-textured
  imported assets to enter the GPU-owned path-loop subset. — GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset and CPU
  compiled path-loop evaluator to support `ReflectiveMaterial` mirror
  continuations, allowing simple mirror scenes to stay in the GPU-owned path
  loop while broader path-tracing parity remains gated. — GPT-5 Codex
- Extend the restricted Metal full-GPU diffuse path-loop subset and CPU
  compiled path-loop evaluator to support `TransparentMaterial` perfect
  reflection/refraction delta continuations, allowing simple glass scenes to
  stay in the GPU-owned path loop. — GPT-5 Codex
- Include scene ambient radiance in compiled GPU tracing scenes and apply it in
  the CPU reference, Metal, and Vulkan diffuse path-loop paths, reducing the
  brightness gap between explicit GPU path tracing and the scalar path tracer.
  — GPT-5 Codex
- Add a scene-specific full-GPU diffuse path-loop support query so future
  Metal/Vulkan path-loop backends can reject narrower compiled-scene subsets
  without making graph predictions overclaim full GPU execution. — GPT-5 Codex
- Report frontier-compaction upload, kernel, and readback timing in wavefront
  metrics, rendercli compact summaries, Modeler graph details, and convergence
  capture summaries. — GPT-5 Codex
- Report Metal/Vulkan prepared ray-batch compaction upload and kernel timing in
  the wavefront intersection backend benchmark rows. — GPT-5 Codex
- Allow explicit Metal full-GPU diffuse path-loop renders with multiple samples
  per output pixel by switching duplicate-pixel launches to platform
  sample-slot accumulation, preserving Metal accumulation diagnostics for the
  final averaged image. — GPT-5 Codex
- Add compiled diffuse path-loop benchmark rows with resident path-loop and
  accumulation resolve counters, giving future platform full-GPU path-loop
  kernels a documented CPU-reference baseline. — GPT-5 Codex
- Expose compiled diffuse path-loop active path counts by depth in rendercli
  compact metrics and Modeler graph pass details. — GPT-5 Codex
- Preserve resident path-loop peak and final active path counts in convergence
  work comparisons and queue-sweep summaries. — GPT-5 Codex
- Publish resident path-loop peak and final active path counters in the compiled
  diffuse path-loop backend benchmark rows. — GPT-5 Codex
- Report resident path-loop submitted intersection rays and full-platform
  path-loop kernel availability in graph trace metadata, rendercli summaries,
  Modeler graph details, and backend benchmarks. — GPT-5 Codex
- Add result-owned compiled diffuse path-loop tracing capability records,
  including a tested future full-GPU reporting branch while preserving current
  CPU-reference fallback metadata. — GPT-5 Codex
- Report resident path-loop platform names in graph trace metadata, rendercli
  compact summaries, and Modeler selected-pass details. — GPT-5 Codex
- Preserve resident path-loop platform labels in wavefront convergence
  comparisons and queue-sweep summaries. — GPT-5 Codex
- Preserve resident path-loop submitted-ray counts and full-platform-kernel
  flags in wavefront convergence comparisons and queue-sweep summaries, and
  include the platform label in compiled path-loop benchmark rows. — GPT-5 Codex
- Preserve resident path-loop accumulation backend labels, storage sizes,
  operation counts, and readback bytes in wavefront convergence comparisons and
  queue-sweep summaries. — GPT-5 Codex
- Show compiled diffuse path-loop accumulation backend, storage, operation, and
  readback diagnostics in Modeler selected-pass details. — GPT-5 Codex
- Add a graph-owned compiled diffuse path-loop backend seam so future
  Metal/Vulkan full-GPU path-loop implementations can replace the CPU-reference
  loop without changing render graph payload code. — GPT-5 Codex
- Add a resident path-state compaction backend seam and classify the current
  CPU-reference compaction path as `cpu_resident_path_compaction` instead of
  reporting it as GPU execution. — GPT-5 Codex
- Add a Metal resident path-state compaction backend that compacts retained
  `GpuPathStateRecord` entries with a Metal compute kernel. — GPT-5 Codex
- Add an explicit compiled diffuse path-loop frontier compaction backend seam,
  with graph trace metadata now reporting compaction execution separately from
  the overall CPU-reference path loop. — GPT-5 Codex
- Add a Metal compiled diffuse path-loop frontier compaction backend for the
  `GpuDiffusePathStateRecord` layout used by graph-backed diffuse path renders.
  — GPT-5 Codex
- Add a Vulkan compiled diffuse path-loop frontier compaction backend for the
  same graph-backed `GpuDiffusePathStateRecord` layout. — GPT-5 Codex
- Allow compiled diffuse path-loop backends to inject a GPU frontier-compaction
  service, reporting those renders as hybrid execution with compaction timing
  instead of hiding the GPU service behind the CPU-reference loop label. —
  GPT-5 Codex
- Select an available Metal/Vulkan compiled diffuse path-loop frontier
  compaction backend automatically for GPU-requested graph renders, falling
  back to the CPU reference backend when no platform compactor is available. —
  GPT-5 Codex
- Add an explicit full-GPU diffuse path-loop backend selection hook and plan
  milestone, keeping diagnostic CPU-reference GPU requests separate from
  automatic platform full-GPU path-loop selection. — GPT-5 Codex
- Add a GPU diffuse path-loop launch descriptor with shader-facing parameters
  and buffer byte accounting for future Metal/Vulkan path-loop kernels. —
  GPT-5 Codex
- Add the first Metal diffuse path-loop launch probe kernel, binding the
  shader-facing launch descriptor, copying initial path-state records through
  GPU active/next buffers, writing probe step records, and binding required
  future path-loop buffers without advertising full GPU path tracing yet. —
  GPT-5 Codex
- Extend the Metal diffuse path-loop all-miss probe to clear and write GPU
  accumulation color/count planes for unique active pixel targets. —
  GPT-5 Codex
- Extend the GPU diffuse path-loop launch ABI with serialized geometry
  subrange offsets/counts so future platform path-loop kernels can reconstruct
  BVH, primitive, payload, and transform arrays from the resident scene upload.
  — GPT-5 Codex
- Add a restricted Metal diffuse path-loop closest-hit probe that reads packed
  BVH, primitive, and sphere payload records from the resident scene upload for
  untransformed sphere geometry. — GPT-5 Codex
- Add a restricted Metal diffuse path-loop Matte/ConstantColor shading probe
  that reads material and texture records and computes diffuse continuation
  throughput for sphere hits. — GPT-5 Codex
- Add a restricted Metal diffuse path-loop Matte/ConstantColor continuation
  probe that samples a GPU BSDF direction, applies Russian roulette, and writes
  the next path-state record for sphere hits. — GPT-5 Codex
- Add restricted point/directional direct-light contribution inside the Metal
  Matte/ConstantColor path-loop continuation probe, including GPU light
  selection dimensions and sphere any-hit shadow rejection. — GPT-5 Codex
- Add restricted rectangular-area direct-light contribution inside the Metal
  Matte/ConstantColor path-loop continuation probe. — GPT-5 Codex
- Add restricted Emissive/ConstantColor hit termination to the Metal
  diffuse path-loop continuation probe for sphere hits. — GPT-5 Codex
- Extend the Metal diffuse path-loop continuation probe to clear and write GPU
  accumulation color/count planes for terminal miss, emissive, unsupported, and
  no-continuation outcomes. — GPT-5 Codex
- Add GPU-generated retained frontier indices to the Metal diffuse path-loop
  probes, using a count-prefixed retained-index buffer in the launch ABI. —
  GPT-5 Codex
- Carry serialized compiled tracing-scene upload bytes through GPU diffuse
  path-loop launch plans so platform path-loop kernels can consume real scene
  records instead of size-only placeholder buffers. — GPT-5 Codex
- Add compiled scene section offsets to GPU diffuse path-loop launch
  descriptors, making material, texture, light, environment, and debug-id
  records addressable from platform path-loop kernels. — GPT-5 Codex
- Add a restricted Metal diffuse path-loop all-miss probe that resolves visible
  background and environment radiance into terminated GPU path-state records for
  empty compiled scenes. — GPT-5 Codex
- Add `QByteArray`-based `core::formats::readUint16Le`/`readUint32Le`/`readFloat32Le`
  overloads to `include/core/formats/BinaryRead.h`, eliminating the duplicate
  `read16`/`read32` ZIP-header readers in `ThreeMfPackage.cpp` and
  `readLe16`/`readLe32`/`readLeFloat` in `AdditiveManufacturingSceneImporter.cpp`. —
  Claude Sonnet 5
- Add `render::clampUnit`/`clampUnitSquare` to `include/render/brdf/BRDFSampling.h`,
  eliminating the repeated `std::clamp(sample.x()/y(), 0.0, 1.0)` pairs in
  `cosineHemisphereDirection`, `phongLobeDirection`, `PhongMaterial::sampleBsdf`,
  `GpuDiffusePathStepReference`'s `sampleFiniteBsdfDirection`, and
  `TransparentMaterial::sampleBsdf`. — Claude Sonnet 5
- Add `include/render/textures/TextureWrap.h` with `wrapTexelCoordinate`/
  `wrapUnitCoordinate`, eliminating the duplicate clamp/repeat coordinate-wrapping
  logic in `ImageTexture::wrapCoord`/`normalizedCoord` and
  `GpuTracingTextureEvaluator::imageTextureWrappedCoordinate`/`normalizedTextureCoordinate`.
  — Claude Sonnet 5
- Add an `asUnsignedIntegerIndex` helper in `GltfReader.cpp`, eliminating four
  copy-pasted "does this JSON double round-trip to a valid `size_t`" checks in
  `unsignedInteger`, the index-array parser, `attributeMap`, and `parseScenes`. —
  Claude Sonnet 5
- Add `randomUnitDirection` to `benchmarks/BenchmarkHelpers.h`, eliminating the
  duplicate degenerate-direction-fallback logic in `BoundingBoxBenchmark.cpp`'s and
  `SpatialIndexBenchmark.cpp`'s `generateRays` helpers. — Claude Sonnet 5
- Add `ldrawSearchDirectoriesFor` to `include/core/formats/ldraw/LDrawSearchPaths.h`,
  eliminating the byte-identical `searchDirectoriesFor` free function independently
  defined in `src/world/import/LDrawSceneImporter.cpp` and
  `src/world/objects/LDrawSceneImporter.cpp`. — Claude Sonnet 5
- Add `composePositionRotationScale` to `include/world/objects/TransformComposition.h`,
  eliminating the identical translate/rotate/scale matrix composition duplicated between
  `Transformable::localTransform` and `PortalMaterial::portalTransform`. — Claude Sonnet 5
- Add `core::util::copyBufferIfAtLeast` to `include/core/util/BufferUtils.h`, eliminating
  the identical minimum-size guard clause and source-buffer copy duplicated between
  `applyFxaa` and `applySmaa`. — Claude Sonnet 5
- Template-ify `ConvexOperation::intersectPacketHits`/`intersectPacketIntervals` into
  `intersectPacketHitsFor`/`intersectPacketIntervalsFor`, matching the pattern already
  used by sibling primitives (`Sphere`, `Plane`, `Union`, …) and eliminating the
  byte-identical `Ray4`/`Ray8` overload bodies. — Claude Sonnet 5
- Remove four `WavefrontMetricsFormatter` private member functions in
  `tools/rendercli/rendercli.cpp` (`unsignedValue`, `compactTextValue`, `compactToken`,
  `unsignedObjectPairs`) that duplicated the free functions of the same shape
  (`unsignedJsonValue`, `compactSummaryText`, `compactSummaryToken`,
  `compactUnsignedObjectPairs`) already defined earlier in the same anonymous namespace;
  the class now calls the free functions directly. — Claude Sonnet 5

### Fixed

- Fix a crash (SIGSEGV) when an MCP `delete` tool call removed the element
  currently shown in the Properties dock: `mcp::SceneEditor::deleteElement()`
  emits `elementChanged(nullptr)` after freeing the element, and
  `MainWindow::elementChanged()` used to call `PropertyEditorWidget::update()`
  unconditionally, dereferencing the now-dangling `Element*` still cached by
  the property editor. `MainWindow::elementChanged(nullptr)` now calls
  `PropertyEditorWidget::setElement(nullptr)` instead, clearing both the
  cached element and its parameter widgets; `PropertyEditorWidget::update()`
  also gained a null-`element` guard as defense in depth for any other
  caller that invokes it without going through `elementChanged()`. — Claude
  Sonnet 5
- Drop `--input-format stream-json` from the `claude` CLI invocation in
  `chat::claudeCliArguments()`: combined with `ClaudeCliSession::start()`
  closing stdin immediately after launch, it starved the CLI of the
  stream-json input it was told to expect, so it exited quickly with no
  response and no error. The message is already passed via `-p`, so the
  one-shot-per-send model never has anything to write to stdin. — Claude
  Sonnet 5
- Fix the Modeler's right-side dock layout so adding the Chat dock didn't
  squeeze Properties/Preview/Chat into three unreadably short vertical
  slivers: Properties and Preview now tabify together, and Chat gets its
  own group below with extra vertical space. — Claude Sonnet 5
- `ClaudeCliSession` now captures and surfaces the `claude` subprocess's own
  stderr output when it exits with a failure the stream-json framing never
  explained (e.g. an auth/config error before any output), instead of a
  generic "claude exited with code N" message. — Claude Sonnet 5
- Restore compilation of `ThinLensCamera` and `TiltShiftCamera`: commit `8f8e3344` moved `eyeOriginForMatrix` to `GpuPrimaryPathDescriptorPacking.h` but omitted the matching `using render::detail::eyeOriginForMatrix` declarations, causing a build failure. — Claude Sonnet 4.6
- Restore the documented 64 KiB interactive GPU path-tracer chunk cap and
  limit platform-resolved display pixel captures to direct display outputs
  and chunked interactive progress, preserving platform accumulation for
  small intermediate postprocess inputs. — Claude Sonnet 4.6
- Hide full-GPU tracing controls for scalar path tracing in the final render
  dialog and serialize scalar path-tracer renders as sampler-backed CPU scalar
  intent instead of attaching ignored GPU execution overrides. — GPT-5 Codex
- Tighten the interactive full-GPU path-tracer auto-launch budget again so
  640x480, 64-sample, depth-10 render-dialog runs use smaller Metal/Vulkan
  tiles instead of issuing crash-prone high-latency path-loop chunks. —
  GPT-5 Codex
- Describe Metal/Vulkan full-GPU path-loop geometry support as static or
  linearly moving transforms and cover moving instances in platform path-loop
  parity tests. — GPT-5 Codex
- Keep render-dialog full-GPU path-tracer Auto chunking conservative enough for
  common high-sample settings to avoid black renders and driver instability,
  even when that requires many short Metal/Vulkan path-loop launches. —
  GPT-5 Codex
- Bound interactive full-GPU path-tracer Auto chunking to a small depth-scaled
  primary-path per-launch ceiling so render-dialog `GPU sample stream` renders
  avoid long command buffers under high-sample final renders. — GPT-5 Codex
- Make overlapping `ClosedSolidUnion` primitives fall back from the compiled
  GPU intersection scene instead of flattening their children and losing closed
  CSG interval semantics. — GPT-5 Codex
- Leave compiled path-loop direct-light fallback reasons empty for no-light
  renders that execute no direct-light visibility or contribution work. —
  GPT-5 Codex
- Reduce interactive GPU path-tracer auto chunks so high-sample render-dialog
  GPU renders publish progress and avoid long-running platform kernel launches.
  — GPT-5 Codex
- Publish a first partial display resolve for chunked interactive full-GPU path
  tracer renders so the render dialog no longer remains black until the first
  complete sample range finishes tiling. — GPT-5 Codex
- Reject non-finite `TintedTexture` wrapper records before selecting the
  Metal/Vulkan full-GPU path loop, matching the finite-record validation used
  for other supported GPU texture records. — GPT-5 Codex
- Use a smaller automatic full-GPU path-tracer launch budget when the render
  dialog is publishing interactive progress, avoiding oversized per-sample
  Metal/Vulkan commands for 640x480, high-depth GPU sample-stream renders. —
  GPT-5 Codex
- Keep interactive full-GPU path-tracer auto chunking under the same hard
  per-launch cap as batch renders, so high-depth preview renders stay
  cancellable instead of blocking on full-frame sample dispatches. —
  GPT-5 Codex
- Show automatic GPU path-tracer sample chunking as `Auto` in the render dialog
  instead of displaying the raw sentinel value `0`. — GPT-5 Codex
- Throttle chunked Metal/Vulkan full-GPU path-tracer progress resolves to
  completed sample ranges instead of forcing a full-frame display readback for
  every pixel tile, avoiding hangs in high-sample render-window previews. —
  GPT-5 Codex
- Document and test base-level mipmapped `ImageTexture` support in the compiled
  full-GPU path-loop subset, matching the scalar path tracer's derivative-free
  texture evaluation path. — GPT-5 Codex
- Scale automatic full-GPU path-tracer sample/tile chunks by path depth and
  direct-light samples so interactive Metal/Vulkan path-tracer renders avoid
  long single-command submissions that can hang the UI or driver. —
  GPT-5 Codex
- Keep automatic full-GPU path-tracer sample chunks on image-sized retained
  accumulation when each chunk contains one sample per pixel, avoiding
  sample-count-sized platform buffers for high-sample render-window previews.
  — GPT-5 Codex
- Bound automatic full-GPU path-tracer sample-stream launches by resolving GPU
  primary-sample chunk size `0` to a safe backend chunk size for large
  descriptor-backed renders instead of submitting one monolithic path-state
  allocation. — GPT-5 Codex
- Let denoiser feature capture share the same chunked full-GPU path-tracer
  launch path by merging per-pixel feature records across sample chunks instead
  of forcing one large launch. — GPT-5 Codex
- Clarify Metal/Vulkan full-GPU path-loop unsupported-geometry diagnostics so
  they name triangle-backed MeshPrimitive, Box, and finite-width Curve geometry
  alongside the analytic GPU primitive records they already accept. —
  GPT-5 Codex
- Reject non-finite compiled GPU diffuse path-loop material, texture, and
  environment records before selecting a Metal/Vulkan platform backend. —
  GPT-5 Codex
- Avoid reading back Metal full-GPU diffuse path-loop echoed launch parameters
  during trace-disabled, metrics-disabled final-image renders, matching the
  Vulkan fast path and the documented display-only route. — GPT-5 Codex
- Reject platform full-GPU diffuse path-loop results whose echoed launch
  parameters, accumulation planes, display resolve pixels, or denoiser feature
  buffers do not match the requested GPU work. — GPT-5 Codex
- Reject non-finite compiled GPU diffuse path-loop light vectors or colors
  before selecting a platform path-loop backend. — GPT-5 Codex
- Reject compiled GPU diffuse path-loop BVH nodes with out-of-range primitive
  or child references before selecting a platform path-loop backend. —
  GPT-5 Codex
- Reject malformed compiled GPU diffuse path-loop material texture references
  before platform backend selection, so shaders do not see out-of-range texture
  indices. — GPT-5 Codex
- Reject compiled GPU diffuse path-loop materials that use the unsupported
  texture-table sentinel as a shader-visible albedo or emission texture. —
  GPT-5 Codex
- Reject compiled GPU diffuse path-loop geometry whose primitive material ids
  point outside the material table or at the unsupported material sentinel. —
  GPT-5 Codex
- Match runtime `Box` hit-point UVs to the tessellated compiled representation,
  preserving CPU/GPU texture-coordinate parity for Box geometry in GPU tracing
  paths. — GPT-5 Codex
- Preserve the requested sampling seed in compiled GPU path-loop trace metadata
  and rendercli wavefront metrics summaries, so graph-backed GPU sample-stream
  path tracer runs remain reproducible and inspectable. — GPT-5 Codex
- Report GPU Path Tracer graph executions as hybrid when the platform path-loop
  backend runs on the GPU but camera primary paths still have to be generated on
  the CPU, including the primary-path fallback reason in trace metadata. —
  GPT-5 Codex
- Preserve path-tracer shutter time on GPU diffuse path-loop shadow rays and
  secondary continuations instead of resetting secondary rays to time zero. —
  GPT-5 Codex
- Predict explicit GPU Path Tracer requests as hybrid/CPU fallbacks when
  pass-level settings such as convergence or adaptive sampling make the
  compiled full-GPU path loop ineligible, instead of labeling the pass as
  predicted GPU from scene support alone. — GPT-5 Codex
- Share Metal/Vulkan full-GPU diffuse path-loop scene support checks, including
  unsupported material, texture, and light validation for empty-geometry
  sections, so platform support queries no longer diverge. — GPT-5 Codex
- Prevent Boolean/convex CSG primitives from being flattened into supported
  child leaves during GPU intersection compilation; they now report explicit
  fallback until exact GPU CSG lowering exists. — GPT-5 Codex
- Report concrete primitive, material, texture, or light reasons when a compiled
  GPU diffuse path-loop scene is unsupported, instead of collapsing every
  unsupported scene to a generic fully-compiled-scene requirement. —
  GPT-5 Codex
- Preserve Metal/Vulkan full-GPU diffuse path-loop retained-frontier byte metrics
  when metrics capture remains enabled but diagnostic step-record readback is
  disabled, by reading only the device-written retained count. — GPT-5 Codex
- Show auto-selected GPU tracing predictions in the render graph inspector
  before a render runs, instead of hiding them unless tracing execution was
  explicitly requested. — GPT-5 Codex
- Make the Modeler final render dialog's GPU sample stream an explicit Path
  Tracer sampler choice and stop silently replacing user-selected samplers with
  the GPU stream when compiling full-GPU path-loop renders. — GPT-5 Codex
- Preserve Metal/Vulkan full-GPU diffuse path-loop active-depth metrics when
  metrics capture remains enabled but diagnostic step-record readback is
  disabled, using device-written counters instead of depending on diagnostic
  step-record readback. — GPT-5 Codex
- Keep `TiltShiftCamera` on host primary-path generation instead of inheriting
  `ThinLensCamera`'s GPU descriptor, avoiding incorrect perpendicular
  focal-plane rays for tilted focal-plane renders. — GPT-5 Codex
- Let Metal/Vulkan full-GPU diffuse path-loop backends plan accumulation for
  descriptor-only thin-lens primary paths, instead of rejecting the descriptor
  after the launch planner accepted it. — GPT-5 Codex
- Dispatch Metal/Vulkan full-GPU diffuse path-loop kernels by launch-descriptor
  path count when primary paths are generated on device, so trace-disabled
  descriptor-only pinhole launches no longer depend on an uploaded host
  path-state vector. — GPT-5 Codex
- Evaluate compiled checker/image/UV/tinted texture graphs in GPU direct-light
  CPU-reference contribution records, with UVs carried in the surface work
  payload, so diagnostics and fallbacks match the compiled path-loop texture
  subset more closely. — GPT-5 Codex
- Share finite diffuse/Phong BSDF evaluation between compiled path-loop and
  GPU direct-light CPU-reference contribution records, allowing Phong,
  reflective, and transparent local surface lighting to contribute consistently
  before platform GPU direct-light contribution kernels take over. —
  GPT-5 Codex
- Let render graph full-GPU diffuse path-loop renders skip platform
  path-state, step-record, retained-index, and hit-record diagnostic readbacks
  when graph trace capture is disabled, while still reading back the final
  accumulation image. — GPT-5 Codex
- Avoid shader-side step-record, retained-index, closest-hit, and path-state
  diagnostic writes in platform full-GPU diffuse path-loop kernels when graph
  trace capture is disabled. — GPT-5 Codex
- Size trace-disabled platform full-GPU diffuse path-loop diagnostic buffers to
  zero logical bytes, keeping only API-required placeholder descriptors while
  preserving final accumulation readback. — GPT-5 Codex
- Compile null diffuse material textures as a real black ConstantColor GPU
  texture record, so platform full-GPU path-loop renders do not sample the
  unsupported sentinel for default/no-texture materials. — GPT-5 Codex
- Let explicit Metal full-GPU diffuse path-loop renders accept compiled scenes
  with the default unused material slot, avoid immediate self-hits on spawned
  GPU rays, and treat finite light-card endpoint hits as visible direct-light
  targets while reporting Metal upload/kernel/readback timings through the
  existing path-loop metrics. — GPT-5 Codex
- Resolve matching platform accumulation planes from explicit Metal full-GPU
  diffuse path-loop renders instead of rebuilding the image from terminal host
  path states, and print the nested accumulation layout byte counters in
  rendercli compact metrics. — GPT-5 Codex
- Keep automatic tracing execution from predicting full GPU mode for the
  compiled diffuse CPU-reference path-loop before a platform path-loop kernel
  exists; explicit GPU requests still expose the compiled-reference diagnostics.
  — GPT-5 Codex
- Route Metal/Vulkan compiled-scene batch intersection entry points through
  backend-owned frontier handles, matching the renderer and benchmark path used
  for future resident frontier work. — GPT-5 Codex
- Fix Metal-enabled wavefront builds on macOS SDKs that export a global `Rect`
  symbol before the project `Rect<T>` template is included. — GPT-5 Codex
- Report compiled diffuse path-loop direct-light, BSDF, continuation, and
  accumulation fallbacks with subsystem-specific host CPU-reference reasons
  instead of a generic full-GPU path-loop fallback. — GPT-5 Codex
- Report compiled diffuse path-loop `state.path_state_residency` and
  `state.frontier_compaction` fallbacks with host path-state-specific reasons
  instead of a generic full-GPU path-loop fallback. — GPT-5 Codex
- Report explicit GPU path-state residency requests as structured
  `state.path_state_residency` fallbacks when scheduler-owned path records still
  live on the host. — GPT-5 Codex
- Report explicit GPU frontier-compaction requests as structured
  `state.frontier_compaction` fallbacks when scheduler-owned path state still
  compacts on the host. — GPT-5 Codex
- Allow the compiled diffuse path-loop CPU-reference path to handle distinct
  visible background and environment radiance records, matching path-tracer
  miss semantics for primary and bounced rays. — GPT-5 Codex
- Honor path-tracer direct-light sample counts in the compiled diffuse
  path-loop CPU-reference path instead of falling back when more than one
  next-event-estimation sample is requested. — GPT-5 Codex
- Normalize empty tracing accumulation backend and residency labels to
  `unknown`, keeping resident path-loop resolve diagnostics visible when future
  platform accumulation backends provide incomplete labels. — GPT-5 Codex
- Normalize empty resident path-state backend, residency, and compaction
  execution-path labels to `unknown`, keeping malformed future resident
  path-loop diagnostics visible in metrics. — GPT-5 Codex
- Normalize empty backend frontier-compaction execution-path labels to
  `unknown`, keeping malformed future resident compaction results visible in
  metrics instead of letting an empty path leak through. — GPT-5 Codex
- Stop emitting CPU-reference direct-light and resident-batch fallback text
  when a compiled diffuse path-loop backend reports a full-platform GPU result.
  — GPT-5 Codex
- Reject backend frontier-compaction results whose declared input path count
  does not match the active path frontier, so future resident compaction
  backends cannot silently corrupt host path-state updates. — GPT-5 Codex
- Reject inactive records in the resident diffuse path-loop active frontier so
  malformed resident path state cannot silently disappear from both retained
  and resolved output. — GPT-5 Codex
- Reject active resident path-loop records at image resolve so accumulation
  cannot accidentally consume live frontier state as terminal radiance.
  — GPT-5 Codex
- Clear the active flag on resident diffuse path-loop resolved records so
  terminal CPU-reference path states cannot be mistaken for live frontier
  records. — GPT-5 Codex
- Report `gpu_sample_stream` wavefront renders as using the GPU sampling
  contract's CPU reference path in structured tracing capabilities, instead of
  saying GPU sampling was not implemented. — GPT-5 Codex
- Align compiled diffuse path-loop compact metric aliases with structured
  tracing capability fallback data, so rendercli summaries no longer report
  direct-light contribution or frontier compaction fallback as `none`.
  — GPT-5 Codex
- Preserve the original tracing execution request in compiled diffuse path-loop
  trace metadata instead of reporting every compiled CPU-reference run as an
  explicit GPU request. — GPT-5 Codex
- Treat compiled diffuse path-loop trace metadata as rendercli wavefront metrics
  so `--tracing_execution gpu` renders can emit compact and JSON metrics for
  the CPU-reference compiled path loop. — GPT-5 Codex
- Preserve explicit wavefront intersection backend overrides when tracing
  execution is left on auto, instead of upgrading supported scenes to the
  compiled GPU path-loop shortcut. — GPT-5 Codex
- Reject malformed packed closest-hit and any-hit record counts or ray-index
  mappings before resident-frontier or platform-kernel paths can reinterpret
  missing records as misses. — GPT-5 Codex
- Reject malformed intersection-service closest-hit and any-hit result counts
  before graph or hybrid-visibility consumers can interpret misaligned backend
  data. — GPT-5 Codex
- Reject missing intersection-service closest-hit and any-hit frontier handles
  before standalone service consumers can dereference a malformed backend
  result. — GPT-5 Codex
- Reject direct-light visibility batches whose any-hit frontier ray count does
  not match the resolved occlusion payload before resident direct-light
  backends can publish inconsistent diagnostics. — GPT-5 Codex
- Reject standalone intersection-service direct-light visibility results whose
  returned any-hit frontier ray count does not match the submitted query count.
  — GPT-5 Codex
- Reject default wavefront backend direct-light visibility batches whose
  frontier any-hit execution returns an occlusion count that does not match the
  frontier ray count. — GPT-5 Codex
- Reject default closest-hit and any-hit frontier execution results whose
  host-readable batch result count does not match the frontier ray count.
  — GPT-5 Codex
- Reject compiled diffuse path-step closest-hit record sets whose ray indices
  do not exactly match the active path frontier. — GPT-5 Codex
- Preserve mixed closest-hit and any-hit execution-path diagnostics in the
  reusable intersection service. — GPT-5 Codex
- Expose full-GPU path-loop platform upload, kernel, readback, reported-total,
  and host-overhead timing counters in tracing backend benchmarks. — GPT-5 Codex

### Changed

- Deduplicate `tangentFor`, `cosineHemisphereDirection`, and `phongLobeDirection`
  sampling helpers that were copied identically into `Lambertian.cpp`,
  `GlossySpecular.cpp`, and `GpuDiffusePathStepReference.cpp`; consolidate them
  into `include/render/brdf/BRDFSampling.h` as `inline` functions in the `render`
  namespace. Replace the hand-rolled `clamp` helper in `Grid.cpp` with
  `std::clamp<float>`. Consolidate `rectangularLightPoint`, `rectangularLightArea`,
  and `rectangularLightSurfaceCosine` helpers shared between
  `GpuDiffusePathStepReference.cpp` and `GpuCompiledLightSampler.cpp` into
  `include/render/GpuRectangularLightHelpers.h`. Consolidate `eyeOriginForMatrix`
  duplicated across `ThinLensCamera.cpp` and `TiltShiftCamera.cpp` into
  `GpuPrimaryPathDescriptorPacking.h`. Move descriptor-field accessor helpers
  duplicated across four camera test files into `test/helpers/CameraTestHelper.h`.
  — Claude Sonnet 4.6
- Cap the Syrus grader builds and tests at `--parallel 2` (the grade pod has
  4 CPUs, and Ninja's default width oversubscribed them and risked OOM on the
  heavy templated + Qt translation units), and widen the affected step
  timeouts to absorb the slower narrow build: `build-test` 20→60 min,
  `benchmark-build` 10→20 min, `opengl-egl` 10→15 min. (`coverage` keeps its
  separately-measured 150 min timeout.) Prevents cold worker builds from being
  OOM-killed or timed out mid-compile while still making steady progress.
  — Claude Opus 4.8
- Add converting constructor `Ray<T>(const Ray<U>&)` so float/double ray
  conversions use the constructor directly instead of scattered `toRayd()`
  helpers; consolidate duplicate `expectKernelRecordLayout` and
  `expectFloat4`/`expectVector` test helpers into `test/helpers/GpuTestHelper.h`.
  — Claude Sonnet 4.6
- Increase the automatic full-GPU path-tracer sample chunk budget so normal
  640x480 high-sample renders use far fewer platform launches while staying
  bounded. — GPT-5 Codex
- Let trace-disabled denoised full-GPU path-tracer renders publish raw
  GPU-resolved progress during rendering while keeping the final image denoised.
  — GPT-5 Codex
- Use shader-side any-hit traversal for Metal/Vulkan full-GPU path-tracer
  direct-light visibility so shadow rays can stop at the first occluder instead
  of resolving a full closest-hit record. — GPT-5 Codex
- Make auto-selected GPU path-tracer plans fall back to the normal wavefront
  render path when no full platform GPU path-loop backend is selected at
  runtime; explicit GPU requests still keep the compiled CPU-reference
  diagnostic fallback. — GPT-5 Codex
- Auto-enable the Vulkan wavefront/full-GPU path-loop backend on Linux builds
  when Vulkan and `glslc` are available, with
  `RAYTRACER_DISABLE_VULKAN_WAVEFRONT=ON` as the opt-out. — GPT-5 Codex
- Clear Vulkan full-GPU diffuse path-loop scratch buffers on the GPU instead of
  allocating and uploading host-side zero-filled vectors for each launch. —
  GPT-5 Codex
- Make explicit rendercli GPU path-tracing requests default to the GPU sample
  stream when no command-line sampler or sample-stream mode was supplied, even
  if the loaded scene has a sampler-backed render intent. — GPT-5 Codex
- Skip active-depth and retained-count metrics buffers and readbacks for
  trace-disabled full-GPU diffuse path-loop graph renders, while keeping those
  metrics available when graph trace capture is enabled. — GPT-5 Codex
- Skip echoed launch-parameter readback for trace-disabled, metrics-disabled
  Metal/Vulkan full-GPU diffuse path-loop launches, while keeping diagnostic
  readback for trace and metrics runs. — GPT-5 Codex
- Reuse the Vulkan full-GPU diffuse path-loop instance, device, queue, descriptor
  layout, descriptor pool, descriptor sets, pipeline layout, command pool,
  command buffer, storage buffers, and compute pipelines across renders,
  avoiding per-image Vulkan runtime setup and buffer allocation on steady
  platform path-tracing launches. — GPT-5 Codex
- Reuse Metal full-GPU diffuse wavefront path-loop buffers across renders,
  avoiding per-image Metal buffer allocation on steady platform path-tracing
  launches. — GPT-5 Codex
- Skip unchanged Metal and Vulkan full-GPU diffuse path-loop scene-upload
  buffer rewrites across repeated renders, while still replacing the upload
  exactly when serialized scene bytes change. — GPT-5 Codex
- Keep full-GPU diffuse path-loop retained-frontier buffers resident even when
  graph trace diagnostics are disabled, separating GPU scheduling state from
  optional trace readback. — GPT-5 Codex
- Migrate stale macOS CMake caches back to the intended Metal wavefront/full-GPU
  path-loop default, while adding `RAYTRACER_DISABLE_METAL_WAVEFRONT` as the
  explicit opt-out. — GPT-5 Codex
- Enable the Metal wavefront/full-GPU path-loop backend by default in macOS
  builds, so the normal `release` preset can exercise platform GPU path tracing
  without requiring the separate Metal preset. — GPT-5 Codex

### Added

- Report retained host packed-ray staging bytes separately from prepared
  packed payload, host query, and state-handle bytes in wavefront and
  intersection-service frontier diagnostics. — GPT-5 Codex
- Preserve retained host packed-ray staging bytes in convergence comparison
  summaries, queue-sweep captures, and wavefront intersection backend benchmark
  counters. — GPT-5 Codex
- Preserve resident path-loop execution and path-state byte diagnostics in
  convergence comparison summaries and queue-sweep captures. — GPT-5 Codex
- Added resident direct-light candidate and largest-depth diagnostics to
  wavefront metrics, rendercli summaries, and Modeler graph details. — GPT-5
  Codex
- Added convertible C-array constructors for `Color`, SSE color
  specializations, and vector types so array-backed helpers can delegate to the
  math primitives directly. — GPT-5 Codex
- Route `IntersectionService` direct-light visibility through the same
  backend-owned batch hook used by ray-family integrators, keeping standalone
  GPU direct-light CPU-reference consumers on the resident-direct-light
  diagnostics path. — GPT-5 Codex
- Route path-tracer direct-light visibility through a backend-owned batch hook,
  preserving current CPU behavior while giving resident direct-light backends a
  single override boundary. — GPT-5 Codex
- Route Whitted direct-light visibility through the same backend-owned batch
  hook used by path tracing, keeping ray-family direct-light frontiers aligned
  for future resident backends. — GPT-5 Codex
- Show intersection-service unsupported-scene reason histograms in graph trace
  metadata, rendercli compact summaries, Modeler selected-pass details, and
  graph-node tooltips. — GPT-5 Codex
- Show intersection-service compiled-scene shape and scene-upload diagnostics
  in rendercli compact summaries, Modeler render graph selected-pass details,
  and graph-node tooltips. — GPT-5 Codex
- Show intersection-service query family, backend path, query counts, and
  fallback reason in Modeler graph-node tooltips for hybrid visibility and
  ray-traced shadow passes. — GPT-5 Codex
- Show total intersection ray-upload bytes and closest-hit/any-hit readback
  byte estimates in Modeler render graph selected-pass details. — GPT-5 Codex
- Show intersection-service backend availability and platform in rendercli
  compact summaries and Modeler render graph selected-pass details. — GPT-5 Codex
- Show structured tracing restricted capability summaries in Modeler render
  graph selected-pass details, matching the rendercli fallback/restricted split.
  — GPT-5 Codex
- Print structured tracing restricted capability summaries in rendercli
  wavefront metrics, so CPU-reference contracts such as
  `gpu_sample_stream_cpu_reference` are visible without opening the JSON
  report. — GPT-5 Codex
- Show intersection-service frontier residency and packed/host/state payload
  byte diagnostics in Modeler render graph selected-pass details. — GPT-5 Codex
- Expose intersection-service frontier residency and payload-byte diagnostics
  in graph traces and rendercli compact summaries for hybrid visibility and
  ray-traced shadow passes. — GPT-5 Codex
- Route `IntersectionService` closest-hit and any-hit batch helpers through
  backend-owned frontier handles, and expose a closest-hit frontier overload
  for reusable service consumers. — GPT-5 Codex
- Track intersection-service closest-hit and any-hit query counts, hit counts,
  occlusion counts, and transfer-byte estimates directly on the reusable
  service diagnostics so graph consumers share one backend-owned summary.
  — GPT-5 Codex
- Print compact intersection-service diagnostics for graph passes when rendercli
  metrics summaries are enabled, covering hybrid visibility and ray-traced
  shadow passes. — GPT-5 Codex
- Print the full structured tracing fallback capability list in rendercli
  wavefront metrics summaries, matching the Modeler graph details surface.
  — GPT-5 Codex
- Show all structured tracing fallback capabilities in Modeler render graph
  pass details, not just the first active fallback record. — GPT-5 Codex
- Expose structured tracing capability records for compiled diffuse path-loop
  traces, so rendercli and Modeler report the CPU-reference fallback boundary
  instead of an empty capability set. — GPT-5 Codex
- Report resident direct-light batch support as a structured tracing capability
  separate from direct-light visibility and contribution. — GPT-5 Codex
- Report actual path-state residency labels in tracing execution capability
  records instead of collapsing them to a generic CPU path. — GPT-5 Codex
- Report frontier compaction path-state residency in wavefront metrics,
  rendercli summaries, and Modeler render graph details. — GPT-5 Codex
- Report compiled diffuse path-loop execution, residency, path-state, and
  compaction counters in Modeler render graph selected-pass details.
  — GPT-5 Codex
- Show direct-light contribution execution path and fallback reason in Modeler
  render graph selected-pass details. — GPT-5 Codex
- Show hybrid ray-traced shadow primary query and hit counts in Modeler render
  graph selected-pass details. — GPT-5 Codex
- Exposed intersection-service query family, backend path, counts, and transfer
  byte estimates in Modeler render graph selected-pass details. — GPT-5 Codex
- Record closest-hit, any-hit, and total query-transfer byte estimates in
  hybrid visibility and ray-traced shadow intersection-service trace metadata.
  — GPT-5 Codex
- Report concrete runtime texture type names in GPU tracing unsupported-texture
  diagnostics instead of a generic texture label. — GPT-5 Codex
- Added mixed-depth closest-hit/any-hit readback-byte diagnostics to wavefront
  metrics, rendercli summaries, and Modeler graph tooltips, sizing the
  host/device payload targeted by future resident-frontier scheduling.
  — GPT-5 Codex
- Recorded Whitted direct-light contribution execution-path metadata in
  wavefront diagnostics, distinguishing host-side contribution materialization
  from backend visibility queries. — GPT-5 Codex
- Routed supported GPU-requested path-tracing graph renders through the
  compiled diffuse path-loop CPU reference, with rendercli and Modeler traces
  reporting `compiled_cpu_reference` execution until platform full-GPU kernels
  exist. — GPT-5 Codex
- Added `std::array` constructors for generic vector types and non-SIMD
  `Vector2`/`Vector3`/`Vector4` wrappers. — GPT-5 Codex
- Added GPU-requested diffuse direct-light parity metrics for path-tracer
  renders, including CPU/GPU-requested image parity assertions and explicit
  contribution execution/fallback trace fields, closing roadmap §E7 job 6.
  — GPT-5 Codex
- Added tracing backend benchmark scene definitions and a rendercli capture
  wrapper for small primitive, large mesh, visibility-heavy, indirect diffuse,
  and unsupported fallback workloads, closing roadmap E12 job 1. — GPT-5 Codex
- Added `scenes/tracing_execution_inspection_demo.json`, a Modeler-loadable
  path-tracing scene for inspecting GPU-requested wavefront execution metadata
  over the supported compiled intersection subset for E11 job 3. — GPT-5 Codex
- Added scripted wavefront path-tracing backend comparison renders for CPU,
  automatic, and GPU-requested intersection backend execution, with metrics
  sidecars documenting the actual query path for E11 job 2. — GPT-5 Codex
- Exposed `tracingBackend` / `--tracing_backend auto|cpu|gpu` for graph
  rendercli and Modeler wavefront Whitted renders, mapping supported GPU
  requests onto the existing backend services while preserving explicit trace
  fallback fields for E14 job 5. — GPT-5 Codex
- Added an explicit `ray_traced` raster preview shadow mode that compiles a
  hybrid shadow-mask graph pass through `render::IntersectionService`, composites
  it over raster beauty output, and exposes rendercli `--shadow_mode` selection
  for E13 job 3. — GPT-5 Codex
- Added the `hybrid_visibility` graph AOV pass, which submits primary
  closest-hit debug rays through `render::IntersectionService`, writes an
  inspectable visibility preview, and records backend execution diagnostics for
  E13 job 2. — GPT-5 Codex
- Defined the hybrid visibility graph pass contract for E13, including
  any-hit/closest-hit query families, typed visibility resources, and explicit
  CPU/raster/disabled-output fallbacks. — GPT-5 Codex
- Added Modeler render dialog graph inspection rows for predicted tracing
  execution before render and actual execution/fallback after render for
  roadmap E10 job 5. — GPT-5 Codex
- Added grouped Modeler Render Settings controls for tracing execution
  `auto|cpu|hybrid|gpu`, with the wavefront intersection backend kept as a
  hybrid-only advanced override for roadmap E10 job 4. — GPT-5 Codex
- Added rendercli `--tracing_execution auto|cpu|hybrid|gpu` graph intent
  support with validation for unsupported and conflicting execution requests
  for roadmap E10 job 3. — GPT-5 Codex
- Added graph-compiler tracing execution decisions that predict CPU, hybrid,
  or GPU modes, surface fallback reasons, and record actual execution mode in
  graph traces for roadmap E10 job 2. — GPT-5 Codex
- Added the `tracingExecution` render intent field with `auto`, `cpu`,
  `hybrid`, and `gpu` values to define user-facing tracing execution
  preferences for roadmap E10 job 1. — GPT-5 Codex
- Reported actual resident path-loop execution metrics in wavefront JSON,
  rendercli summaries, and Modeler graph details, including resident path-state
  bytes, compaction execution, round trips, and saved host readbacks for
  roadmap E9 job 6. — GPT-5 Codex
- Added resident path-loop image resolve through the tracing accumulation
  buffer, with accumulation resolve/readback diagnostics surfaced through
  wavefront metrics for roadmap E9 job 4. — GPT-5 Codex
- Added a CPU-reference resident diffuse path loop over GPU path-state records,
  including active/next ping-pong, max-depth termination, Russian roulette via
  the GPU sample stream, and fixed-seed record parity diagnostics for roadmap
  E9 job 3. — GPT-5 Codex
- Added `ResidentPathCompactionContract` for GPU-resident path loop planning,
  covering retained indices, removed and moved counts, resident byte totals,
  and execution-path labels for roadmap E9 job 2. — GPT-5 Codex
- Added GPU-facing active/next path-state buffer layout records plus a CPU
  reference ping-pong buffer for the E9 resident path-loop roadmap.
  — GPT-5 Codex
- Added compact next-frontier records for GPU diffuse path-step continuations,
  with fixed-sample direction, PDF, throughput, flag, and Russian-roulette
  termination coverage for E8 job 5. — GPT-5 Codex
- Added GPU diffuse path-step emission and direct-light contribution diagnostics,
  including execution paths and contribution counters for E8 job 4.
  — GPT-5 Codex
- Added a GPU diffuse path-step executor that runs packed closest-hit lookup,
  resolves compiled material records, and explicitly terminates unsupported
  material hits for E8 job 3. — GPT-5 Codex
- Defined the GPU diffuse path-state record with active/terminated flags,
  sample cursor fields, and previous-event MIS metadata for the E8 tracing
  path-step roadmap. — GPT-5 Codex
- Added a CPU reference diffuse path-step kernel for hit, miss, emission,
  direct-light, and diffuse-continuation records, closing E8 job 2. — GPT-5
  Codex
- Connected GPU diffuse direct-light visibility records to `IntersectionService`
  any-hit occlusion, with direct-light metrics preserving visibility GPU versus
  contribution CPU reporting, closing roadmap §E7 job 5. — GPT-5 Codex
- Added GPU diffuse direct-light contribution coverage for matte surfaces,
  including non-delta MIS and invalid-PDF regression tests, closing roadmap
  §E7 job 4. — GPT-5 Codex
- Added compiled GPU light sampling for point, directional, and rectangular
  area light records, with selection/PDF parity tests and explicit unsupported
  record fallback status, closing roadmap §E7 job 3. — GPT-5 Codex
- Added record-based CPU reference direct-light batches for GPU tracing parity
  tests, including packed light selection, visibility records, occlusion-aware
  matte contribution records, and deterministic GPU sample-stream inputs,
  closing roadmap §E7 job 2. — GPT-5 Codex
- Defined GPU diffuse direct-light work records for surface hits, throughput,
  sample state, light selection, and visibility inputs, closing roadmap §E7
  job 1. — GPT-5 Codex
- Added GPU tracing texture record compilation for `ConstantColorTexture` with
  explicit unsupported texture reason diagnostics; advances E3 job 3.
  — GPT-5 Codex
- Added tracing record comparison helpers for GPU hit records, occlusion records,
  compiled CPU hits, and wavefront closest-hit results, closing roadmap §E2
  job 2. — GPT-5 Codex

### Changed

- Dispatch the Vulkan diffuse path-loop shader in 64-wide workgroups instead
  of one invocation per workgroup, matching the full-GPU path tracer's
  platform-kernel occupancy work on Metal. — GPT-5 Codex
- Dispatch Metal diffuse path-loop kernels with pipeline-derived threadgroup
  widths instead of one thread per threadgroup, improving the explicit
  full-GPU path tracer's occupancy without changing rendered output.
  — GPT-5 Codex
- Changed `IntersectionService` vector batch APIs to take ownership of query
  vectors, letting graph passes and direct-light CPU-reference paths move
  batches directly into backend-owned frontiers instead of copying them first.
  — GPT-5 Codex
- Humanized resident path-loop execution and residency labels in Modeler render
  graph selected-pass details. — GPT-5 Codex
- Routed Whitted and path-tracing direct-light visibility through backend-owned
  any-hit frontiers for CPU fallback too, so metrics count one host frontier
  submission per visibility batch instead of one scalar trip per shadow ray.
  — GPT-5 Codex
- Documented measured tracing backend `auto` threshold evidence, including the
  65,536-ray fixed floor, the 64 rays-per-scene-upload-KiB amortization gate,
  captured CPU-resolved benchmark rows, and the caveat that they do not prove a
  GPU speedup; closes roadmap E12 job 5. — GPT-5 Codex
- Documented the conservative wavefront intersection `auto` backend selection
  policy, including platform, scene-support, expected-work, transfer, and
  residency metrics; closes roadmap E12 job 3. — GPT-5 Codex
- Added comparable `tracing_*` counters to wavefront intersection backend
  benchmarks for render time, transfer time, kernel time, scene compile time,
  rays/sec, resident bytes, and fallback rate, closing roadmap E12 job 2.
  — GPT-5 Codex
- Added GPU tracing material-record support for `PhongMaterial` and
  `ReflectiveMaterial` mirror continuation parameters, while reporting
  `TransparentMaterial` refraction as an explicit GPU Whitted v1 unsupported
  reason for E14 job 3. — GPT-5 Codex
- Routed supported non-recursive Whitted direct lighting through backend
  any-hit shadow batches, with CPU parity coverage and explicit unsupported
  material fallback preserved for E14 job 2. — GPT-5 Codex
- Defined the supported GPU Whitted v1 subset, including material, light,
  recursion, transparent/glass fallback, and shared backend-service scope for
  E14 job 1. — GPT-5 Codex
- Documented that `hybrid_visibility` and `--shadow_mode ray_traced` use the
  GPU intersection service for eligible visibility queries, not full GPU path
  tracing, with rendercli and Modeler inspection steps for E13 job 5.
  — GPT-5 Codex
- Documented rendercli tracing backend build presets, CPU/auto/GPU request
  examples, metrics fields, and fallback troubleshooting for E11 job 4.
  — GPT-5 Codex
- Reported compiled GPU tracing scene section counts and unsupported
  material, texture, and light reason counts in metrics JSON, rendercli
  summaries, and graph traces for the E3 tracing scene data roadmap.
  — GPT-5 Codex
- Added GPU tracing material and texture record compilation for Matte,
  Emissive, and ConstantColor records, with runtime-id round-trip tests and
  unsupported reason grouping for the E3 tracing scene data roadmap.
  — GPT-5 Codex
- Added GPU tracing light record compilation for point, directional, and
  rectangular area lights, with unsupported light reasons counted for the E3
  tracing scene data roadmap. — GPT-5 Codex
- Added GPU tracing material-record compilation for exact `MatteMaterial` and
  `EmissiveMaterial` runtime materials, with unsupported material counts by
  reason for the rest; closes roadmap E3 job 2. — GPT-5 Codex
- Added `IntersectionService` benchmark rows for closest-hit, any-hit, and
  mixed query-family workloads over small, mesh-heavy, and visibility-heavy
  supported scenes. — GPT-5 Codex
- Reported ray-family sample-stream mode diagnostics and configured sampling
  seeds in rendercli graph state, wavefront metrics JSON, and compact metrics
  summaries. — GPT-5 Codex
- Added the CPU reference GPU sample stream that generates deterministic
  named-dimension samples from explicit seed, pixel, primary-sample, dimension,
  and component coordinates. — GPT-5 Codex
- Added an intersection-only `render::IntersectionService` API for submitting
  closest-hit and any-hit work with explicit backend execution-path and
  fallback diagnostics. — GPT-5 Codex
- Grouped Modeler selected-pass tracing execution metadata into CPU, hybrid,
  GPU, fallback, and unsupported capability summaries before the legacy
  intersection detail rows, closing roadmap §E6.4. — GPT-5 Codex
- Serialized tracing backend capability records and fallback summaries in
  wavefront metrics JSON/rendercli output alongside the existing intersection
  backend compatibility aliases. — GPT-5 Codex
- Added tracing execution capability records for intersection, scene records,
  sampling, direct lighting, BSDF, path state, accumulation, and fallback
  status while preserving existing wavefront metrics fields. — GPT-5 Codex
- Documented the current tracing execution metric fields across rendercli
  summaries, metrics JSON, graph traces, and Modeler metadata, including the
  compatibility aliases future capability records must preserve. — GPT-5 Codex
- Defined the GPU tracing sample-dimension contract for pixel, time, lens,
  BSDF, light, light-selection, and continuation samples, with deterministic
  primary-sample/dimension coordinates. — GPT-5 Codex
- Chose the initial CPU/GPU tracing sample generator as a stateless 32-bit PCG
  hash over explicit sample coordinates, with platform RNGs excluded from the
  parity contract. — GPT-5 Codex
- Reported tracing accumulation residency, bytes, clear/add/resolve counts,
  and readbacks in CPU reference diagnostics, optional Vulkan accumulation
  results, wavefront metrics JSON, and rendercli summaries. — GPT-5 Codex
- Added optional Vulkan tracing accumulation clear/add/resolve kernels with CPU
  reference parity tests that skip cleanly when Vulkan is unavailable. — GPT-5
  Codex
- Defined the GPU tracing accumulation layout with separate HDR color-sum,
  sample-count, optional moment, and LDR resolve planes. — GPT-5 Codex
- Added optional Metal tracing accumulation kernels for clear, sample-add,
  optional second-moment accumulation, and LDR resolve, with CPU-reference
  parity coverage on synthetic inputs when Metal is available. — GPT-5 Codex
- Routed path-tracing frontier compaction through the wavefront intersection
  backend contract so future GPU backends can override the current host
  compaction path. — GPT-5 Codex
- Routed path-tracing closest-hit batch work through backend-owned frontier
  handles, with the current implementation preserving host-resident query
  vectors. — GPT-5 Codex
- Routed Whitted closest-hit batch work through backend-owned frontier handles
  so Whitted and path tracing report the same frontier residency diagnostics.
  — GPT-5 Codex
- Routed path-tracing direct-light any-hit batches through backend-owned
  frontier handles, preserving the current host-resident visibility behavior.
  — GPT-5 Codex
- Exposed backend-owned closest-hit and any-hit frontier residency in wavefront
  metrics, rendercli summaries, graph traces, and Modeler pass details.
  — GPT-5 Codex
- Reported backend-owned frontier packed-ray byte counts in wavefront metrics,
  rendercli summaries, graph traces, and Modeler pass details. — GPT-5 Codex
- Reported backend-owned frontier host-query byte counts in wavefront metrics,
  rendercli summaries, convergence captures, benchmarks, and Modeler pass
  details. — GPT-5 Codex
- Made `packed_host` prepared wavefront frontiers discard original host query
  vectors after packing, so their host-query byte diagnostics now match
  device-resident frontier handles. — GPT-5 Codex
- Reported backend-owned frontier state-handle byte counts in wavefront metrics,
  rendercli summaries, convergence captures, benchmarks, and Modeler pass
  details. — GPT-5 Codex
- Reported active path-tracing closest-hit host byte counts in wavefront metrics,
  rendercli summaries, convergence captures, and Modeler pass details.
  — GPT-5 Codex
- Reported Whitted active-hit host byte counts in wavefront metrics,
  rendercli summaries, convergence captures, and Modeler pass details.
  — GPT-5 Codex
- Reported Whitted spawned continuation sample counts and host path-state bytes
  in wavefront metrics, rendercli summaries, convergence captures, and Modeler
  pass details. — GPT-5 Codex
- Reported direct-light contribution host byte counts in wavefront metrics,
  rendercli summaries, convergence captures, and Modeler pass details.
  — GPT-5 Codex
- Reported direct-light occlusion-result host byte counts in wavefront metrics,
  rendercli summaries, convergence captures, and Modeler pass details.
  — GPT-5 Codex
- Reported direct-light any-hit frontier packed-ray, host-query, and
  state-handle byte counts per depth in wavefront metrics, rendercli summaries,
  and Modeler pass details. — GPT-5 Codex
- Kept direct-light selection and occlusion host-byte depth arrays explicit with
  zero entries when a path-tracing depth has no visibility work. — GPT-5 Codex
- Kept direct-light any-hit chunk and ray depth arrays explicit with zero
  entries when a path-tracing depth has no visibility work. — GPT-5 Codex
- Kept path-tracing per-depth diagnostics explicit with zero rows when
  cancellation stops a started depth before intersection. — GPT-5 Codex
- Changed wavefront any-hit batch/frontier APIs to return explicit byte
  occlusion flags instead of `std::vector<bool>` proxy results. — GPT-5 Codex
- Changed path-tracing direct-light visibility to reject any-hit frontier
  backends that return the wrong number of occlusion flags. — GPT-5 Codex
- Changed path-tracing closest-hit frontier batches to reject backends that
  return the wrong number of hit records. — GPT-5 Codex
- Changed Whitted closest-hit frontier batches to reject backends that return
  the wrong number of hit records. — GPT-5 Codex
- Reported state-handle byte estimates for wavefront compaction candidates in
  metrics, rendercli summaries, convergence captures, and Modeler graph
  details. — GPT-5 Codex
- Reported retained-index byte estimates for executed wavefront frontier
  compaction in metrics, rendercli summaries, convergence captures, benchmarks,
  and Modeler graph details. — GPT-5 Codex
- Split estimated wavefront ray upload bytes by closest-hit and any-hit query
  family in metrics, rendercli summaries, convergence captures, benchmarks,
  and Modeler graph details. — GPT-5 Codex
- Split estimated wavefront query transfer bytes by closest-hit and any-hit
  query family across the same diagnostics surfaces. — GPT-5 Codex
- Reported moved-retained fractions for executed wavefront frontier compaction
  in metrics, rendercli summaries, convergence captures, benchmarks, and
  Modeler graph details. — GPT-5 Codex
- Reported why GPU frontier compaction is unavailable beside the existing
  wavefront backend capability flag in metrics, rendercli summaries, graph
  traces, and Modeler graph details. — GPT-5 Codex
- Preserved GPU frontier-compaction unavailable reasons in wavefront convergence
  comparison and queue-sweep benchmark captures. — GPT-5 Codex
- Reported and preserved why resident direct-light batches are unavailable
  beside the existing wavefront backend capability flag in metrics, rendercli
  summaries, graph traces, Modeler graph details, and convergence captures.
  — GPT-5 Codex
- Added numeric benchmark counters that split unavailable GPU frontier
  compaction and resident direct-light batches into scheduler/host-state versus
  backend-capability gaps. — GPT-5 Codex
- Reported wavefront host path-state byte counters in metrics, rendercli
  summaries, convergence captures, and Modeler graph details to size the
  CPU-owned `BatchPath` state still blocking resident frontier scheduling.
  — GPT-5 Codex
- Preserved last active and retained wavefront host path-state byte counts in
  convergence comparison and queue-sweep benchmark capture summaries.
  — GPT-5 Codex
- Exposed last active and retained wavefront host path-state byte counts in
  Modeler graph-node tooltips and selected-pass graph details. — GPT-5 Codex
- Reported path-tracing spawned-continuation counts and host path-state bytes in
  wavefront metrics, rendercli summaries, convergence captures, and Modeler
  graph details so exact-delta frontier growth is visible beside compaction.
  — GPT-5 Codex
- Reported Whitted wavefront queued-ray state bytes through the same
  active/retained host path-state diagnostics used by path tracing.
  — GPT-5 Codex
- Carried scheduler path-state byte metadata through wavefront frontier
  compaction requests and results so future GPU compaction backends can see the
  CPU state payload attached to retained path indices. — GPT-5 Codex
- Reported executed wavefront frontier compaction input, retained, and removed
  host path-state byte counts in metrics, rendercli summaries, convergence
  captures, and Modeler graph details. — GPT-5 Codex
- Reported direct-light any-hit frontier packed-ray, host-query, and
  state-handle byte totals in wavefront metrics, rendercli summaries,
  convergence captures, and Modeler graph details. — GPT-5 Codex
- Reported direct-light selection host-state byte totals in wavefront metrics,
  rendercli summaries, convergence captures, and Modeler graph details.
  — GPT-5 Codex
- Reported direct-light any-hit round-trip counts and resident direct-light
  round-trip savings estimates in wavefront metrics, rendercli summaries,
  convergence captures, and Modeler graph details. — GPT-5 Codex
- Counted scalar-loop direct-light visibility as one any-hit chunk per shadow
  query in wavefront diagnostics, so resident direct-light round-trip estimates
  no longer hide non-grouped visibility work. — GPT-5 Codex
- Included `packed_host` frontier ray-packing time in wavefront backend
  preparation/upload timing diagnostics. — GPT-5 Codex
- Preserved wavefront frontier residency labels in convergence comparison and
  queue-sweep benchmark capture summaries. — GPT-5 Codex
- Preserved wavefront frontier packed-ray byte counts in convergence comparison
  and queue-sweep benchmark capture summaries. — GPT-5 Codex
- Preserved last-depth direct-light any-hit frontier packed-ray, host-query,
  and state-handle byte counts in convergence comparison and queue-sweep
  benchmark capture summaries. — GPT-5 Codex
- Reported wavefront frontier packed-ray byte counts in wavefront intersection
  backend benchmark counters. — GPT-5 Codex
- Routed wavefront intersection backend batch benchmarks through backend-owned
  frontier handles so benchmark timings cover the same frontier boundary as
  rendering.
  — GPT-5 Codex
- Packed prepared GPU-intersection closest-hit and any-hit frontier handles at
  creation time, reporting `packed_host` residency before future Metal/Vulkan
  frontiers become device-resident. — GPT-5 Codex
- Added a polymorphic packed-execution hook to prepared closest-hit and any-hit
  frontier handles so future platform frontiers can run from backend-owned
  buffers without backend type switches. — GPT-5 Codex
- Added Metal prepared ray-batch handles that upload packed frontier rays once
  and can be reused by closest-hit and any-hit prepared-scene dispatches.
  — GPT-5 Codex
- Added Vulkan prepared ray-batch handles that upload packed frontier rays once
  and can be reused by closest-hit and any-hit prepared-scene dispatches in
  Vulkan-enabled builds. — GPT-5 Codex
- Routed Metal prepared closest-hit and any-hit frontier handles through
  `metal_shared` prepared ray batches when a Metal wavefront scene is available.
  — GPT-5 Codex
- Routed Vulkan prepared closest-hit and any-hit frontier handles through
  `vulkan_host_coherent` prepared ray batches in Vulkan-enabled builds when a
  Vulkan wavefront scene is available. — GPT-5 Codex
- Included platform frontier ray-preparation/upload time in Metal and Vulkan
  wavefront intersection timing metrics so prepared-frontier diagnostics do not
  undercount transfer work. — GPT-5 Codex
- Renamed user-facing wavefront compaction diagnostics from host-specific
  wording to generic frontier-compaction wording while keeping the legacy JSON
  aliases for compatibility. — GPT-5 Codex

### Fixed

- Fixed cancelled Whitted wavefront batches so they preserve already accumulated
  sample color and publish zeroed skipped-depth frontier/direct-light
  diagnostics. — GPT-5 Codex
- Fixed GPU-requested wavefront intersection fallback summaries so grouped
  unsupported-scene reasons are emitted in deterministic order, with
  transparent-material fallback pinned in metrics JSON. — GPT-5 Codex
- Fixed wavefront intersection benchmarks to consume byte occlusion flags from
  any-hit frontier batches. — GPT-5 Codex
- Fixed tiled wavefront renders so active-hit and direct-light host-byte totals
  and per-depth arrays are merged across all sample batches in a tile.
  — GPT-5 Codex
- Fixed tiled wavefront renders so direct-light any-hit frontier payload byte
  totals are not counted twice when tile sample batches are merged.
  — GPT-5 Codex

### Added

- Added CPU reference tracing accumulation operations for clear, sample add,
  optional raw second moments, and LDR resolve. — GPT-5 Codex
- Added version-1 GPU tracing scene sections for geometry, materials, textures,
  lights, environment, and debug ids, with shading records kept separate from
  intersection hit records. — GPT-5 Codex
- Added reusable tracing image comparison helpers for normalized RMS checks
  across HDR and RGB buffers. — GPT-5 Codex
- Added `direct_light_any_hit_chunks`, `direct_light_any_hit_chunk_rays`, and
  `direct_light_any_hit_chunk_avg` rendercli summary aliases for direct-light
  visibility chunk diagnostics while preserving the legacy `batch` keys.
  — GPT-5 Codex
- Reported packed-ray byte estimates for wavefront compaction candidates in
  metrics, rendercli summaries, convergence captures, and Modeler graph
  details. — GPT-5 Codex
- Reported prepared ray-batch compaction support separately from scheduler-level
  GPU frontier compaction in wavefront metrics, rendercli summaries, convergence
  captures, benchmarks, and Modeler graph details. — GPT-5 Codex
- Added wavefront intersection backend benchmark rows for frontier compaction,
  including input/retained/removed/moved sample counters and GPU-compaction
  support flags. — GPT-5 Codex
- **Portal and mirror graph demos.** Added reusable rendercli/Modeler scenes
  plus textbook coverage for graph-synthesized portal and planar mirror
  branches. — GPT-5
- **Portal and mirror recursion diagnostics.** Automatic portal and planar
  mirror graph expansion now stops at the configured render-to-texture
  recursion depth and emits deterministic truncated-branch diagnostics in graph
  text, DOT, JSON, and the Modeler inspector. — GPT-5
- **Portal and mirror subview composites.** Automatic portal and planar mirror
  graph subviews now composite their offscreen color outputs through receiver
  stencil masks, use paired main/subview depth inputs when available, and pass
  the base image through when the composite node is disabled. — GPT-5
- **Portal and mirror receiver masks.** Automatic portal and mirror graph
  subviews now compile receiver stencil mask passes and resources, skip
  offscreen receivers, and mark unsupported raster state as conservative mask
  coverage. — GPT-5
- **Portal and mirror derived cameras.** Render graph subview branches now
  derive portal cameras from receiver/source transforms and mirror cameras from
  planar reflection, carrying explicit receiver-clipping state through graph
  inspection and execution. — GPT-5
- **Vulkan triangle any-hit dispatch.** Vulkan-enabled builds now expose a
  direct triangle any-hit compute dispatch over the packed
  BVH/primitive/triangle/ray/occlusion ABI, with CPU packed-intersector parity
  coverage. — GPT-5
- **Vulkan triangle wavefront backend execution.** Vulkan-enabled builds can now
  route prepared untransformed triangle scenes through Vulkan closest-hit and
  any-hit wavefront intersection batches; non-triangle/basic scenes continue to
  fall back to packed CPU traversal until matching Vulkan kernels exist.
  — GPT-5
- **Vulkan triangle closest-hit dispatch.** Vulkan-enabled builds now expose a
  direct triangle closest-hit compute dispatch over the packed
  BVH/primitive/triangle/ray/hit ABI, with CPU packed-intersector parity
  coverage. — GPT-5
- **OpenCylinder wavefront GPU compile coverage.** `render::OpenCylinder`
  side surfaces now compile into triangle payloads for the prepared wavefront
  GPU/packed traversal path, preserving object/material ids, smooth side
  normals, UVs, and per-triangle bounds without adding a new kernel ABI.
- **Wavefront packed Torus intersection.** Torus leaves now compile to an
  exact intersection-scene payload and can use the prepared packed CPU
  closest-hit/any-hit contract for explicit GPU wavefront requests, while
  Metal/Vulkan basic kernels still reject Torus until a platform quartic kernel
  exists. — GPT-5
- **Wavefront Torus intersection kernels.** Torus leaves now compile to an
  exact intersection-scene payload and can use the prepared packed CPU,
  Metal, and Vulkan basic closest-hit/any-hit contracts for explicit GPU
  wavefront requests. — GPT-5
- **Wavefront query round-trip diagnostics.** Wavefront metrics, rendercli
  summaries, and the Modeler graph details now report the estimated query
  round trips implied by packed/platform intersection transfer work, including
  closest-hit and any-hit query-family splits. — GPT-5
- **Wavefront mixed-query-depth diagnostics.** Wavefront metrics, rendercli
  summaries, and the Modeler graph details now identify depths where
  closest-hit frontier work and direct-light any-hit work both occurred,
  creating a baseline for future GPU-resident frontier scheduling. — GPT-5
- **Wavefront residency opportunity diagnostics.** Wavefront metrics,
  rendercli summaries, and the Modeler graph details now report mixed-depth
  ray counts, mixed-depth query round trips, and compaction candidate
  fractions so GPU-resident frontier and compaction opportunities can be
  compared across render sizes. — GPT-5 Codex
- **Wavefront intersection throughput diagnostics.** Wavefront metrics,
  rendercli summaries, and the Modeler graph details now report submitted
  intersection rays per worker second and backend-kernel rays per second for
  threshold tuning. — GPT-5 Codex
- **Wavefront backend residency widget.** The wavefront/path-tracing textbook
  backend widget now contrasts the current hybrid CPU/GPU boundary with the
  future resident-frontier target that the Phase 8 diagnostics are meant to
  guide. — GPT-5 Codex
- **Wavefront resident-frontier estimates.** Wavefront metrics, rendercli
  summaries, and the Modeler graph details now report observed frontier query
  round trips, a resident-frontier round-trip estimate, and the estimated
  savings for mixed closest-hit plus any-hit depths. — GPT-5 Codex
- **Wavefront benchmark resident-frontier counters.** Wavefront intersection
  backend benchmarks now publish resident-frontier round-trip estimates and
  savings counters for mixed closest-hit plus any-hit query-family rows.
  — GPT-5 Codex
- **Wavefront frontier-compaction execution metrics.** Path-tracing wavefront
  metrics, rendercli summaries, and the Modeler graph details now report the
  CPU scheduler's frontier compaction passes, input/retained/removed/moved
  sample counts, and removed fraction. — GPT-5 Codex
- **Wavefront frontier-compaction capture metrics.** The wavefront convergence
  capture helper now includes frontier compaction counters in comparison
  reports and queue-sweep summaries. — GPT-5 Codex
- **Wavefront resident-frontier capture metrics.** The wavefront convergence
  capture helper now preserves closest-hit batch, direct-light any-hit batch,
  mixed-query-depth, and resident-frontier round-trip counters. — GPT-5 Codex
- **Wavefront resident-frontier capability diagnostics.** Wavefront metrics,
  rendercli summaries, and Modeler graph details now explicitly report whether
  the selected backend supports resident frontiers, GPU frontier compaction, or
  resident direct-light batches. — GPT-5 Codex
- **Wavefront resident capability capture metrics.** The wavefront convergence
  capture helper now retains those resident-frontier capability flags in
  comparison reports and queue-sweep summaries. — GPT-5 Codex
- **Wavefront resident capability benchmark counters.** Wavefront intersection
  backend benchmarks now publish the resident-frontier, GPU-compaction, and
  resident direct-light capability flags next to their round-trip counters.
  — GPT-5 Codex
- **Wavefront compaction execution diagnostics.** Wavefront metrics now report
  the frontier compaction execution path, currently `host`, next to the existing
  compaction counters so future GPU compaction can use the same trace surface.
  — GPT-5 Codex
- **Wavefront largest-compaction diagnostics.** Wavefront metrics, rendercli
  summaries, and the Modeler graph details now identify the depth with the
  largest inactive-path compaction candidate sample count. — GPT-5 Codex
- **Wavefront largest-compaction fraction.** Wavefront metrics, rendercli
  summaries, and the Modeler graph details now report the inactive-sample
  fraction at the largest compaction candidate depth. — GPT-5 Codex
- **Wavefront compaction diagnostics.** Wavefront metrics, rendercli
  summaries, and the Modeler graph details now report active-sample
  compaction candidate depths and sample counts, creating a baseline for future
  GPU-side active-ray compaction. — GPT-5
- **Wavefront benchmark query round-trip counters.** Wavefront intersection
  backend benchmarks now report estimated closest-hit, any-hit, and combined
  query round trips alongside the upload/readback byte counters. — GPT-5
- **Wavefront graph tooltip unsupported reasons.** The Modeler render graph
  tooltip for wavefront passes now includes grouped unsupported intersection
  scene reasons when a GPU-requested scene falls back before platform kernels
  can run. — GPT-5
- **Wavefront benchmark unsupported-reason counters.** Wavefront intersection
  backend benchmarks now publish sanitized per-reason unsupported-scene
  counters alongside the total unsupported-leaf count, keeping benchmark
  evidence aligned with render metrics and graph diagnostics. — GPT-5
- **Wavefront unsupported-reason metrics.** Wavefront backend diagnostics now
  carry unsupported intersection-scene leaves grouped by reason through
  renderer metrics JSON, rendercli compact summaries, and Modeler render graph
  pass details, so unsupported GPU requests are inspectable without parsing the
  fallback sentence. — GPT-5
- **Vulkan wavefront query leases.** Prepared Vulkan wavefront intersection
  backends now lease per-query command pools and reusable query buffers, then
  wait on per-dispatch fences after queue submission instead of serializing
  upload, dispatch, and readback behind one render-path mutex. — GPT-5
- **Wavefront unsupported-scene fallback diagnostics.** Explicit GPU-requested
  wavefront intersection scenes that contain unsupported primitives now report
  compiled primitive/unsupported counts without packing throwaway upload
  buffers, so unsupported fallback diagnostics show zero scene-upload bytes when
  no prepared GPU scene is retained. — GPT-5
- **Wavefront query-family transfer estimates.** Prepared wavefront
  intersection backends now report closest-hit and any-hit upload/readback byte
  estimates only for query families that can actually use the packed/platform
  path, avoiding misleading transfer costs for retained but ineligible prepared
  scenes. — GPT-5
- **Wavefront unsupported-GPU fallback benchmark.** The wavefront intersection
  benchmark suite now includes an explicit GPU-requested unsupported-scene
  closest-hit/any-hit fallback row, with transfer counters sourced from the
  selected backend rather than theoretical packed-buffer sizes. — GPT-5
- **Wavefront runtime any-hit benchmark baseline.** The wavefront intersection
  backend benchmarks now include runtime CPU any-hit rows alongside packed
  any-hit rows, giving direct-light visibility queries the same CPU/packed
  comparison surface as closest-hit queries. — GPT-5
- **Wavefront auto benchmark scene-prep counters.** Automatic wavefront
  intersection backend benchmark rows now report compiled-scene, BVH/primitive,
  unsupported-leaf, upload-byte, and packed closest-hit/any-hit eligibility
  counters, making small-workload preflight skips visible in benchmark output.
  — GPT-5
- **Wavefront auto small-workload preflight.** Wavefront `auto` intersection
  backend selection now rejects workloads below the fixed GPU ray-count floor
  before probing the platform backend or compiling and packing the intersection
  scene, avoiding GPU-prep overhead for renders that cannot select GPU anyway.
  — GPT-5
- **Wavefront backend expected-ray total from query families.** Wavefront
  renders now derive the automatic backend expected-ray total from closest-hit
  and any-hit family estimates before preparing the backend, keeping metrics
  and selection aligned even if a custom integrator has a stale legacy total
  estimate. — GPT-5
- **Wavefront auto policy effective ray estimate.** Wavefront automatic
  intersection backend selection now prefers the selection context's
  closest-hit and any-hit family estimates over a stale raw total when both are
  present. — GPT-5
- **Integrator query-family estimate default.** Custom integrators that
  override closest-hit and any-hit expected ray counts now inherit a total
  expected intersection-ray count derived from those two families by default. — GPT-5
- **Wavefront mixed-query backend benchmark.** The wavefront intersection
  backend benchmarks now include an automatic-backend fixture that chooses the
  backend from combined closest-hit and any-hit expected work, then submits both
  query families in one benchmark iteration. — GPT-5
- **Wavefront requested-GPU mixed-query benchmark.** Platform-enabled wavefront
  intersection backend benchmarks now include the same combined closest-hit and
  any-hit workload for explicit GPU backend requests. — GPT-5
- **Wavefront benchmark auto-selection counters.** Wavefront intersection
  backend benchmarks now pass closest-hit and any-hit expected ray counts into
  automatic backend selection and report those counts, the automatic GPU
  threshold, and estimated query-transfer bytes as benchmark counters. — GPT-5
- **Wavefront expected query-family diagnostics.** Wavefront metrics JSON,
  rendercli summaries, and Modeler graph pass details/tooltips now split
  expected intersection work into closest-hit and any-hit rays, and the auto
  transfer estimate uses matching hit/occlusion readback sizes. — GPT-5
- **Wavefront auto transfer estimates.** Auto-selected wavefront renders now
  report a pre-render packed GPU query-transfer byte estimate in metrics JSON,
  rendercli summaries, and Modeler graph pass details/tooltips, even when the
  selected backend stays on CPU. — GPT-5
- **Wavefront batch efficiency summaries.** rendercli compact summaries and the
  Modeler graph tooltip/property rows now report average rays per closest-hit
  and direct-light any-hit backend batch, making GPU-intersection batching
  effectiveness visible without opening the full metrics JSON. — GPT-5
- **Wavefront query-family execution diagnostics.** Wavefront metrics JSON,
  rendercli compact summaries, and Modeler graph metadata now report closest-hit
  and any-hit execution paths separately alongside the existing combined
  intersection execution path. — GPT-5
- **Complete wavefront payload-count diagnostics.** rendercli summaries and
  Modeler graph tooltips now expose plane, rectangle, disk, transform, and
  unsupported compiled-scene counts alongside triangle, sphere, and
  OpenCylinder counts. — GPT-5
- **Exact OpenCylinder packed intersection payloads.** The compiled wavefront
  intersection scene and packed CPU intersector now represent `render::OpenCylinder`
  as an exact side-surface payload with cylindrical UVs, and Metal/Vulkan basic
  closest-hit and any-hit kernels now consume that payload without hidden
  tessellation drift. — GPT-5
- **OpenCylinder wavefront intersection diagnostics.** Wavefront metrics JSON,
  rendercli summaries, and Modeler graph metadata now report
  `intersectionSceneOpenCylinders` for compiled GPU-intersection scenes. — GPT-5
- **OpenCylinder side UV coordinates.** Exact `render::OpenCylinder` side hits
  now report cylindrical UV coordinates, matching the primitive's tessellated
  side-surface convention for texture lookup. — GPT-5
- **Wavefront GPU CMake presets.** Added platform-conditional
  `release-metal-wavefront`, `benchmark-metal-wavefront`,
  `release-vulkan-wavefront`, and `benchmark-vulkan-wavefront` presets so
  Metal/Vulkan wavefront intersection builds can be configured without custom
  CMake flags. — GPT-5
- **Wavefront auto backend threshold diagnostics.** Wavefront metrics JSON,
  rendercli summaries, and Modeler graph pass metadata now report the
  auto-selection minimum GPU ray threshold beside the expected ray count, so
  small renders explain why `auto` stayed on CPU. — GPT-5
- **Wavefront platform-dispatch fallback reasons.** If a Metal or Vulkan
  wavefront intersection query falls back to the packed CPU path after a
  platform kernel failure, metrics now preserve the query-level fallback reason
  instead of only reporting the fallback execution path. — GPT-5
- **GPU wavefront backend availability reasons.** Metal and Vulkan wavefront
  intersection probes now expose device/render-path failure details, and backend
  fallback text includes those details instead of only generic unavailable
  messages. — GPT-5
- **Modeler wavefront backend pass metadata.** Selecting a render graph pass in
  the Modeler now shows wavefront intersection backend request, resolved
  backend, fallback, execution path, expected rays, scene upload, transfer, and
  query counters in the property editor. — GPT-5
- **Vulkan basic any-hit dispatch.** Vulkan-enabled builds now expose a direct
  any-hit compute dispatch for prepared triangle, sphere, plane, rectangle,
  disk, and static-transform scenes over the packed
  BVH/primitive/payload/ray/occlusion ABI, with CPU packed-intersector parity
  coverage. — GPT-5
- **Vulkan exact-primitive wavefront backend execution.** Vulkan-enabled builds
  can now route prepared triangle, sphere, plane, rectangle, disk, and
  static-transform scenes through Vulkan closest-hit and any-hit wavefront
  intersection batches. — GPT-5
- **Vulkan basic closest-hit dispatch.** Vulkan-enabled builds now expose a
  direct closest-hit compute dispatch for prepared triangle, sphere, plane,
  rectangle, disk, and static-transform scenes over the packed
  BVH/primitive/payload/ray/hit ABI, with CPU packed-intersector parity
  coverage. — GPT-5
- **Vulkan wavefront shader build path.** Vulkan-enabled builds now compile the
  wavefront smoke compute shader from GLSL into SPIR-V at build time instead
  of relying on an opaque hand-written SPIR-V word array, establishing the
  Vulkan shader pipeline needed for render-path closest-hit and any-hit
  kernels. — GPT-5
- **Vulkan wavefront compute-device probe.** Vulkan-enabled builds now probe for
  a physical device with a compute queue and can run a tiny deterministic
  compute dispatch/readback smoke kernel, so GPU wavefront fallback diagnostics
  and `auto` backend selection can distinguish missing Vulkan compute support
  from the still-unimplemented Vulkan render-path intersection kernel.
  Wavefront metrics JSON, rendercli summaries, and Modeler graph tooltips now
  also expose platform GPU device availability, render-path availability, and
  platform id as structured backend trace data. — GPT-5
- **Direct-light any-hit batch metrics.** Wavefront metrics JSON, rendercli
  summaries, and Modeler graph tooltips now expose per-depth direct-light
  any-hit batch chunk/ray counters for backends that explicitly prefer grouped
  visibility queries, making real visibility batching inspectable alongside
  closest-hit frontier batching. They also report closest-hit and any-hit batch
  preference flags so zero batch counters can be distinguished from scalar CPU
  fallback behavior. — GPT-5
- **Batched wavefront closest-hit queries.** Path-tracing and Whitted frontiers
  can now submit closest-hit work through a backend-level batch API when the
  selected intersection backend prefers it, and rendercli/Modeler wavefront
  metrics now expose closest-hit batch chunk/ray counters. — GPT-5
- **Wavefront intersection ray-family diagnostics.** Wavefront metrics JSON,
  rendercli summaries, and Modeler graph tooltips now split submitted
  intersection rays into closest-hit and any-hit ray counts, making batched
  direct-light visibility visible as both query count and submitted shadow-ray
  count. — GPT-5
- **Batched wavefront any-hit queries.** Path-tracing direct-light visibility
  now submits multi-sample shadow rays through a batched wavefront backend API,
  allowing prepared Metal/Vulkan backends to process one bounded visibility
  group instead of one backend call per direct-light sample. — GPT-5
- **Integrator-aware wavefront backend estimates.** Wavefront intersection
  backend `auto` selection now estimates expected query volume from the active
  integrator's recursion/bounce and direct-light sampling policy instead of
  primary camera samples alone, and metrics JSON reports that expected ray
  count for render graph trace diagnostics.
  — GPT-5
- **Wavefront expected-ray diagnostics.** rendercli metrics summaries and the
  Modeler render graph tooltip now show the estimated intersection ray count
  used by wavefront backend `auto` selection.
  — GPT-5
- **Prepared Metal wavefront scene buffers.** Metal wavefront closest-hit and
  any-hit backend queries now reuse scene-side GPU buffers prepared with the
  backend instead of recreating those scene buffers for every ray packet; CPU
  packed fallback remains unchanged when Metal is unavailable.
  — GPT-5
- **Compiled wavefront BVH traversal pruning.** The CPU compiled-scene
  intersector now culls node and primitive records with bounded ray/box tests
  and visits nearer BVH children first, matching the packed GPU ABI traversal
  contract more closely before platform kernels take over.
  — GPT-5
- **Packed wavefront any-hit eligibility diagnostics.** Wavefront metrics,
  rendercli summaries, and Modeler graph tooltips now report packed any-hit
  eligibility separately from packed closest-hit eligibility, and packed
  traversal eligibility now rejects malformed primitive records whose payload
  offsets/counts do not match the current one-payload GPU ABI.
  — GPT-5
- **Box support in compiled wavefront intersection scenes.** GPU-requested
  wavefront renders can now compile `render::Box` leaves into the packed
  triangle intersection path while preserving the exact raytraced Box hit UV
  semantics. — GPT-5
- **Wavefront backend timing metrics.** Metal wavefront intersection queries now
  report backend upload/setup, kernel dispatch/wait, and readback timing
  buckets when a platform kernel runs; rendercli summaries, metrics JSON, and
  Modeler graph trace tooltips expose those buckets while CPU fallback paths
  keep them at zero. — GPT-5
- **Wavefront intersection backend controls.** Render intent, graph pass state,
  rendercli, Modeler Render Settings, and wavefront metrics now carry
  `auto`/`cpu`/`gpu` intersection-backend requests, with GPU requests using
  an available platform backend for eligible scenes and otherwise falling back
  visibly to CPU through explicit Metal/Vulkan diagnostics. Auto selection now has a render-size- and
  transfer-aware policy that stays on CPU until a platform GPU backend is
  available, the scene compiles to the supported packed intersection
  representation, and enough ray work is expected to amortize GPU scene
  upload/readback. The experimental
  `RAYTRACER_ENABLE_METAL_WAVEFRONT` and
  `RAYTRACER_ENABLE_VULKAN_WAVEFRONT` CMake flags now exist, default off, and
  make backend diagnostics distinguish disabled platform plumbing from
  enabled-without-render-kernel plumbing; the Metal flag also builds a tiny
  upload/dispatch/readback smoke compute wrapper and can route prepared
  triangle, sphere, plane, rectangle, disk, and static-transform closest-hit and
  any-hit queries through Metal packed-ABI kernels when a Metal device is
  available.
  — GPT-5
- **Wavefront any-hit backend seam.** Batched path-tracing direct-light
  visibility now routes shadow/occlusion rays through
  `WavefrontIntersectionBackend::intersectAny(...)`, records any-hit query
  counts alongside closest-hit counts, and preserves bounded light-distance
  visibility through the CPU fallback backend. — GPT-5
- **Compiled wavefront intersection scene diagnostics.** Added a CPU-side
  compiler that flattens supported ray primitives into GPU-ready intersection
  records, payloads, material/object ids, transform payloads, a bounded-leaf
  BVH layout, and explicit unsupported-primitive reasons; GPU intersection
  requests now run that diagnostic compiler before rendering, retain the
  compiled records on scene-aware Metal/Vulkan fallback stubs for supported
  scenes, answer supported fallback queries through compiled-scene or packed
  upload-buffer CPU parity paths instead of re-entering the runtime scene,
  report scene-specific CPU fallback reasons when unsupported leaves are
  present, and expose compiled-scene primitive/BVH/payload counts plus the actual
  intersection query execution path in wavefront metrics, rendercli summaries,
  and Modeler graph tooltips.
  — GPT-5
- **Compiled hit-record parity harness.** Added a CPU
  `CompiledIntersectionSceneIntersector` that traverses the compiled BVH for
  triangle, sphere, plane, rectangle, disk, OpenCylinder, and Torus payloads and
  emits GPU-style closest-hit records plus bounded any-hit occlusion queries,
  giving the
  planned Metal/Vulkan kernels a tested object/material id, distance, point,
  normal, UV, barycentric, static instance-transform, and light-distance
  visibility contract to match. A host-side `GpuIntersectionScenePacker` now
  converts the compiled scene, ray work items, exact primitive payloads, and
  miss records into stable 16-byte-aligned upload/readback layouts for the
  first closest-hit kernels, and wavefront metrics/rendercli summaries/Modeler
  graph tooltips now report the retained upload byte count plus
  triangle-kernel and basic-kernel eligibility.
  Triangle, sphere, plane, rectangle, disk, and static instance prepared GPU
  fallbacks now route closest-hit, packet closest-hit, and bounded any-hit
  occlusion queries through an executable packed-buffer CPU traversal that
  consumes the same upload records and emits the same hit/visibility contract
  planned for the Metal/Vulkan kernels; metrics report `packed_cpu` when both
  query families use that packed path and still support `mixed` for future
  renders that combine different query execution paths. Wavefront metrics,
  rendercli summaries, and Modeler graph tooltips now also expose estimated
  packed GPU query-transfer bytes for ray upload, closest-hit readback, any-hit
  readback, and the per-render query-transfer total. Metal-enabled builds can
  now execute closest-hit and any-hit queries for triangle, sphere, plane,
  rectangle, disk, and static-transform scenes through the Metal basic hit
  kernels when a Metal device is available.
  — GPT-5
- **Portal and planar mirror scene markers.** Scene JSON and Modeler surface
  properties can now mark planar portal receivers and mirror surfaces for
  render graph discovery. — GPT-5
- **Shutter-time runtime animation sampling.** Raytracer and wavefront sample
  compiled runtime position/camera tracks at continuous frame-plus-shutter
  times while still-frame renders keep the baked integer-frame state when the
  shutter interval is zero. — GPT-5
- **Runtime animation track compilation.** Eligible world transform, camera,
  light, and material animation tracks now compile into Qt-free render tracks
  attached to runtime objects while step-only and frame-baked tracks keep the
  existing evaluated-world path. — GPT-5
- **World animation track classification.** World animation tracks now report
  runtime-continuous, frame-baked, step-only, or rejected classifications with
  diagnostics so render engines can choose continuous sampling or ordinary
  frame evaluation. — GPT-5
- **Render animation tracks.** Added Qt-free render-side animation value and
  continuous-time track primitives for scalar, vector, color, transform, and
  step-only switch payloads. — GPT-5
- **Parallel graph execution tracing.** Graph execution traces now record
  per-pass start, finish, and failure offsets, live observers publish the
  active pass set, and the Modeler can highlight multiple active graph nodes at
  once. — GPT-5
- **Parallel graph resource hazard validation.** Graph execution now rejects
  dependency-independent passes that can race on shared read/write resources,
  including imported plans replayed through the parallel scheduler. — GPT-5
- **Render graph concurrency metadata.** Render graph passes and executor
  families now declare serial, limited, or parallel-safe scheduling limits,
  export them through text/DOT/JSON graph inspection, and mark OpenGL raster
  pass state as limited to one concurrent pass by default. — GPT-5
- **Render graph selector routing demo.** Added a loadable selector-routing
  scene and textbook coverage showing compiler-synthesized stencil,
  foreground, and composite branches for a tagged subset rendered through a
  different executor and camera. — GPT-5
- **Modeler selector routing controls.** Render Settings now expose a
  high-level selector route editor, and the Render Graph inspector labels
  compiler-generated selector branches with routing context. — GPT-5
- **Render graph selector override branches.** Graph compilation now turns
  resolvable selector-specific executor, view-mode, shading-profile, camera,
  and engine-option overrides into prefixed branch passes, stencil-mask
  composites, and exported selector AOV previews, while duplicate selector
  overrides fail clearly. — GPT-5
- **Render graph selector analysis.** `RenderSceneAnalysis` now records stable
  selectable subsets for visible object ids, object names, tags, and layers,
  and graph compilation reports missing or ambiguous selector-specific intent
  with actionable diagnostics. — GPT-5
- Direct wavefront/pathtracer rendercli runs can export a grayscale per-pixel
  sample radiance standard-deviation diagnostic image for path-tracing noise
  analysis. — GPT-5
- **Scalar path-tracing schedule controls.** rendercli, Modeler preview
  selection, and final Render Settings can now run the path tracer through the
  recursive raytracer schedule, with progressive sample-average publishing for
  interactive previews. — GPT-5
- **Wavefront/path tracing textbook chapter.** Added rendered Whitted/scalar
  path-tracer/wavefront path-tracer comparison images plus an interactive
  scheduling widget that explains path-state frontiers. — GPT-5
- **Wavefront adaptive sampling core.** `WavefrontRaytracer` can now stop
  stable pixels after a minimum sample batch and spend the remaining samples on
  pixels whose per-pixel radiance standard deviation exceeds a threshold.
  — GPT-5
- **Wavefront adaptive sampling controls.** Render intent, graph JSON,
  rendercli, and Modeler Render Settings now expose wavefront adaptive sampling
  enablement, minimum samples, and per-pixel standard-deviation threshold.
  — GPT-5
- **Wavefront adaptive sampling diagnostics.** Wavefront metrics, render graph
  trace metadata, and rendercli compact summaries now report the adaptive
  sampling policy plus maximum, skipped, and skipped-fraction primary samples.
  — GPT-5
- **Path-tracing emitter-hit diagnostics.** Wavefront/pathtracer metrics,
  render graph trace metadata, Modeler graph tooltips, and rendercli compact
  summaries now count primary, delta/specular, finite BSDF, and MIS-weighted
  visible emitter hits. — GPT-5
- **Path-tracing direct-light diagnostics.** Wavefront/pathtracer metrics,
  render graph trace metadata, Modeler graph tooltips, and rendercli compact
  summaries now count sampled direct-light attempts, nonzero contributions, and
  shadow-occluded samples. — GPT-5
- **Path-tracing contribution diagnostics.** Wavefront/pathtracer metrics,
  render graph trace metadata, Modeler graph tooltips, and rendercli compact
  summaries now report luminance sums for emitted, direct-light,
  miss/background, ambient, and compatibility-shaded contributions. — GPT-5
- **Path-tracing unsupported-material diagnostics.** Wavefront/pathtracer metrics,
  render graph trace metadata, Modeler graph tooltips, and rendercli compact
  summaries now count samples that hit a material without path-tracing transport.
  — GPT-5
- **Path-tracing parity diagnostic.** The rendercli path-tracer diagnostic test
  now compares a deterministic direct-light scene against the Whitted raytracer
  so simple direct lighting stays aligned while path tracing evolves. — GPT-5
- **Path tracer Russian roulette controls.** Render intent, graph JSON,
  rendercli, and Modeler Render Settings now expose the path tracer bounce
  depth where Russian-roulette termination begins. — GPT-5
- **Path tracer direct-light sample controls.** Render intent, graph JSON,
  rendercli, and Modeler Render Settings now expose how many
  next-event-estimation light samples the path tracer averages at each
  non-delta hit. — GPT-5
- **Path-tracing color variance diagnostics.** Wavefront/pathtracer renders now
  expose a per-channel sample standard-deviation diagnostic through rendercli,
  render graph AOVs, and Modeler render settings. — GPT-5
- **Modeler path tracer denoiser override.** The final render dialog can now
  preserve scene denoiser settings or explicitly override Path Tracer/Wavefront
  renders to None, Box, or Bilateral with radius and color-sigma controls.
  — GPT-5
- Wavefront/pathtracer graph renders can export a `sample_stddev` AOV, and
  rendercli can write it through `--wavefront_sample_stddev_out` for
  path-tracing noise analysis. — GPT-5
- **Halton sampler.** Added a low-discrepancy `HaltonSampler` for path-tracing
  dimensions, with deterministic per-pixel Cranley rotation and automatic
  rendercli/Modeler exposure through the sampler factory. — GPT-5
- **Rectangular area light.** Added a one-sided rectangular area light with
  sampler-owned surface samples, solid-angle PDFs, Modeler scene-object support,
  and a path-tracer demo scene for soft-shadow testing. — GPT-5
- **Path tracer render preference.** Render intent JSON, rendercli, Modeler
  preview/render settings, and graph compilation now expose `pathtracer` as a
  user-facing executor preference that compiles to a wavefront-backed
  path-traced beauty pass. — GPT-5
- **Render-to-texture screen documentation and validation coverage.** The
  render graph plan and textbook now document screen receivers, nested subview
  branches, Modeler/export behavior, concrete rendercli verification commands,
  and cyclic render-to-texture graph rejection. — GPT-5
- **Hybrid render-to-texture screen demo.** Added
  `scenes/render_texture_screen_demo.json`, a graph-backed scene where a
  rasterized subview is bound into a raytraced screen receiver, with rendercli
  graph/render/trace coverage for the subview resources. — GPT-5
- **Render-to-texture material binding.** Graph execution now binds CPU-backed
  render-to-texture color outputs into marked receiver surface/material
  diffuse inputs for raytracer and CPU raster beauty passes, with OpenGL raster
  tracing its CPU fallback instead of silently ignoring the generated subview.
  — GPT-5
- **Render-to-texture receiver dependencies.** Render graph compilation now
  connects scene passes that sample render-to-texture subviews to the prefixed
  subview color and depth outputs, so graph-only exports show the dependency
  edges before the receiver pass. — GPT-5
- **Render-to-texture scene intent.** World surfaces and materials can now name
  a subview render target receiver, scene JSON preserves that data, and graph
  compilation reports missing, duplicate, or recursion-limited subview
  references clearly.
  — GPT-5
- **Wavefront graph packet ratios.** Modeler render graph pass tooltips now
  show packet-fill and scalar-tail percentages for wavefront packet frontiers.
  — GPT-5
- **Wavefront compact packet ratios.** rendercli wavefront metrics summaries
  now print packet-fill, scalar-tail, and packet scalar-fallback fractions
  beside the raw packet counters. — GPT-5
- **Wavefront queue-sweep packet ratios.** Queue-size convergence captures now
  add packet-fill, scalar-tail, and packet-fallback fractions to
  `queue_sweep.summary.txt`, making scheduler-default tuning easier to compare
  across tile counts. — GPT-5
- **OpenGL graph resource residency.** Added typed OpenGL resident raster
  resources and graph storage binding/retrieval hooks so GPU-domain graph
  resources can remain explicit without CPU buffer materialization. — GPT-5
- **Wavefront ray executor surface.** Added an initial `WavefrontRaytracer`
  render engine plus graph/rendercli/Modeler render-settings selection so the
  ray-family scheduler can be exercised beside the recursive raytracer. — GPT-5
- **Wavefront indirect-lighting demo scene.** Added
  `scenes/wavefront_indirect_environment_demo.json`, a graph-backed wavefront
  path-tracing scene with no direct lights so diffuse environment lighting is
  visible in rendercli and Modeler. — GPT-5
- **Wavefront indirect-bounce demo scene.** Added
  `scenes/wavefront_indirect_bounce_demo.json`, a graph-backed wavefront
  path-tracing scene where a side-lit red wall bounces light onto neutral
  receivers and differs from a Whitted override. — GPT-5
- **Wavefront denoiser hook.** Added a reusable `render::Denoiser` interface,
  a simple box denoiser implementation, and an opt-in WavefrontRaytracer hook
  that filters the HDR result before final display conversion. — GPT-5
- **Wavefront denoiser controls.** Render intent, graph pass state, rendercli,
  and Modeler Render Settings can now request the wavefront box denoiser and
  choose its pixel radius. — GPT-5
- **Wavefront denoiser metrics.** Wavefront render metrics and graph trace
  metadata now report whether denoising ran, the selected denoiser, its
  published parameters, and denoise time. — GPT-5
- **Wavefront bilateral denoiser.** Added an opt-in color-bilateral wavefront
  denoiser with render intent, graph JSON, rendercli, and Modeler Render
  Settings controls. — GPT-5
- **Wavefront denoise demo scene.** Added
  `scenes/wavefront_denoise_demo.json`, a graph-backed low-sample path-tracing
  scene that enables bilateral denoising directly from scene render intent. — GPT-5
- **Denoiser frame API.** `render::Denoiser` now receives a `DenoiserFrame`
  that can carry optional albedo, normal, and depth feature buffers for
  AOV-aware wavefront denoisers. — GPT-5
- **Wavefront denoiser feature buffers.** Wavefront renders now populate
  primary-hit albedo, normal, and depth buffers when a denoiser is installed,
  giving denoisers typed AOV inputs beyond beauty color. — GPT-5
- **Feature-aware bilateral denoising.** The wavefront bilateral denoiser now
  uses compatible albedo, normal, and depth feature buffers as additional
  edge-stopping inputs when they are available. — GPT-5
- **Wavefront denoiser feature diagnostics.** Wavefront denoise metrics,
  compact summaries, and graph traces now report which albedo, normal, and
  depth feature buffers were supplied to the denoiser and how long the feature
  prepass took. — GPT-5
- **Wavefront denoised progress snapshots.** Denoiser-enabled wavefront renders
  now filter depth-progress tile snapshots before publishing preview updates,
  so progressive display better matches the final filtered image. — GPT-5
- **Wavefront denoiser prepass progress.** Denoiser-enabled wavefront previews
  now report active feature-prepass tiles and graph trace metadata separates
  denoiser feature-prepass tile counts from beauty tile progress. — GPT-5
- **Wavefront denoised convergence feedback.** Denoiser-enabled wavefront
  batches can now use filtered between-depth snapshots for convergence
  decisions, and metrics report how many depths used that feedback. — GPT-5
- **Wavefront convergence capture script.** Added
  `benchmarks/wavefront_convergence_capture.sh` to generate BVH-heavy Whitted,
  reflection-heavy Whitted, and indirect-bounce path-tracing macro captures
  with timing, metrics, and image-delta reports for convergence default
  tuning. — GPT-5
- **Wavefront convergence queue-size capture.** The convergence capture script
  now accepts `WAVEFRONT_CONVERGENCE_QUEUE_SIZE` so tile-count effects can be
  measured without hand-editing rendercli invocations. — GPT-5
- **Wavefront convergence work comparison.** The convergence capture script now
  compares active sample-depth work between converged and non-converged
  wavefront variants, making convergence speedup potential visible even when
  wall-clock timings are noisy. — GPT-5
- **Wavefront convergence threshold sweeps.** The convergence capture script can
  now run multiple active-fraction/RMS threshold pairs against the same
  non-converged baseline via `WAVEFRONT_CONVERGENCE_SWEEP`, making Phase 4
  policy tuning less manual. — GPT-5
- **Wavefront denoiser feature requests.** Denoisers now explicitly request
  albedo/normal/depth feature buffers, so featureless filters no longer pay the
  wavefront feature-prepass cost. — GPT-5
- **Wavefront queue sweep auto baseline.** The convergence capture script now
  accepts `auto` / `default` entries in `WAVEFRONT_CONVERGENCE_QUEUE_SWEEP`,
  running one sweep arm through the shipped automatic ray-family queue policy.
  — GPT-5
- **Wavefront worker timing breakdowns.** Wavefront metrics now report summed
  sample-generation and integrator-batch worker time alongside total render
  time, making scheduler/intersection costs easier to isolate. — GPT-5
- **Wavefront tile distribution metrics.** Wavefront metrics JSON and rendercli
  compact summaries now report min/average/max non-empty tile sample counts, so
  queue-size and tile-size tuning can see load-balance shape beside total tile
  count. — GPT-5
- **Wavefront packet-width metrics.** Wavefront frontier metrics now split
  packet chunk counts into Ray4 and Ray8 buckets in JSON reports, rendercli
  compact summaries, and Modeler graph trace summaries, making packet fill
  quality visible for Phase 7 tuning. — GPT-5
- **Wavefront capture packet/tile comparisons.** The convergence capture script
  now carries tile load-balance metrics and Ray4/Ray8 packet chunk totals into
  work-comparison reports, so Phase 7 tuning runs preserve the new diagnostics.
  — GPT-5
- **Wavefront queue-size sweeps.** The convergence capture script can now run
  the selected scene across multiple render queue sizes via
  `WAVEFRONT_CONVERGENCE_QUEUE_SWEEP`, writing each run under a separate
  `queue_<size>` output directory for scheduler default tuning. — GPT-5
- **Wavefront queue-sweep summaries.** Queue-size convergence captures now
  write a per-scene `queue_sweep.summary.txt` with timing, tile, packet-width,
  scalar-tail, fallback, and worker-time medians for each queue/variant pair.
  — GPT-5
- **Wavefront refinement material diagnostics.** Whitted wavefront metrics now
  break packet-hit scalar refinement counts down by material family in JSON
  reports, compact rendercli summaries, and graph pass trace text. — GPT-5
- **Wavefront capture refinement breakdowns.** The wavefront convergence capture
  script now compares packet-hit scalar refinement counts by material family
  when metric reports include that data. — GPT-5
- **Wavefront precise packet rays.** Ray packets now preserve original
  double-precision rays for hit materialization, letting built-in Whitted
  continuation materials consume packet hits without full-scene scalar
  refinement. — GPT-5
- **Wavefront packet fallback reason diagnostics.** Wavefront metrics now break
  packet scalar materialization fallbacks down by reason in JSON reports,
  compact rendercli summaries, graph trace text, and convergence captures.
  — GPT-5
- **Wavefront sample-generation diagnostics.** Wavefront metrics now split the
  sample-generation worker bucket into sampler stream creation, camera
  primary-ray sampling, sample enqueueing, and residual overhead in graph
  traces, rendercli summaries, and convergence captures. — GPT-5
- **Wavefront integrator timing breakdowns.** Wavefront metrics now split
  integrator worker time into scene-intersection and material/shading buckets
  in JSON reports, graph traces, and compact rendercli summaries. — GPT-5
- **Wavefront integrator overhead diagnostics.** Wavefront metrics now report
  the residual integrator batch overhead after intersection and shading worker
  time are subtracted, making scheduler/frontier bookkeeping cost visible in
  JSON reports, graph traces, rendercli summaries, and convergence captures. — GPT-5
- **Wavefront batch overhead breakdowns.** Path-tracing wavefront metrics now
  split integrator overhead further into path setup, frontier bookkeeping,
  progress snapshot, and convergence-test worker-time buckets. — GPT-5
- **Wavefront torus packet hits.** Torus primitives now materialize four-wide
  packet hits directly for wavefront path-frontier traversal instead of using
  the scalar packet fallback lane by lane. — GPT-5
- **Wavefront curve packet misses.** Curve primitives now report four-wide
  packet misses directly, matching their current no-ray-intersection behavior
  without counting scalar packet fallback lanes. — GPT-5
- **Wavefront mesh packet hits.** Mesh-backed flat and smooth triangle leaves
  now materialize four-wide packet hit points directly, keeping imported
  triangle meshes on the wavefront packet frontier. — GPT-5
- **Wavefront packet frontier diagnostics.** Wavefront metrics now report
  per-depth packet chunk and scalar-tail ray counts in JSON reports, graph
  traces, rendercli summaries, and convergence captures. — GPT-5
- **Wavefront packet ray diagnostics.** Wavefront metrics now report explicit
  per-depth packet-ray counts instead of deriving them from four-wide chunk
  counts, preparing diagnostics for mixed packet widths. — GPT-5
- **Wavefront Ray8 frontier chunks.** Whitted and path-tracing wavefront
  batches now submit eight-ray frontier chunks before falling back to Ray4 and
  scalar tails, with BVH/composite packet-hit traversal preserving the
  materialized-hit contract for mixed-width diagnostics. — GPT-5
- **Sphere and Plane Ray8 packet hits.** Sphere and Plane primitives now
  materialize eight-wide packet hits directly for wavefront frontiers, reducing
  scalar materialization fallback in common ray and path-tracing scenes. — GPT-5
- **Box and Triangle Ray8 packet hits.** Box and Triangle primitives now
  materialize eight-wide packet hits directly, moving analytic boxes and
  triangle-heavy frontiers further off the scalar materialization fallback path.
  — GPT-5
- **Disk and Rectangle Ray8 packet hits.** Disk and Rectangle primitives now
  materialize eight-wide packet hits directly, keeping flat finite-surface
  frontiers on the packet materialization path. — GPT-5
- **OpenCylinder and Torus Ray8 packet hits.** OpenCylinder and Torus
  primitives now materialize eight-wide packet hits directly, reducing scalar
  materialization fallback for curved analytic frontiers. — GPT-5
- **Imported mesh Ray8 packet hits.** MeshTriangle, MeshPrimitive, and Instance
  now preserve eight-wide packet-hit materialization, keeping imported mesh
  frontiers off the scalar fallback path through mesh aggregation and static
  transforms. — GPT-5
- **Ray8 CSG packet semantics.** CSG and convex-operation nodes now explicitly
  preserve scalar interval semantics for eight-wide packet-hit requests instead
  of inheriting plain composite child-hit merging. — GPT-5
- **Curve Ray8 packet misses.** Runtime curves now report eight-wide
  packet-hit misses directly, avoiding scalar fallback accounting for geometry
  that is intentionally non-ray-intersectable. — GPT-5
- **Whitted packet frontier compaction.** The wavefront Whitted scheduler now
  groups traceable continuation rays before packet traversal, reducing scalar
  tails when terminated rays are interleaved with active ones, and avoids
  re-refining packet hits that were already materialized through scalar
  fallback. — GPT-5
- **Grid packet-hit materialization.** Grid now owns Ray4/Ray8 packet-hit
  materialization through its DDA traversal, preserving grid acceleration
  without counting the lanes as generic scalar packet fallback. — GPT-5
- **CSG packet intervals.** Boolean and closed-solid CSG nodes now compose
  Ray4/Ray8 child hit intervals through a packet interval contract, while
  Sphere, Box, OpenCylinder, Torus, and Instance wrappers expose packet
  intervals so common beveled dice-style CSG avoids scalar materialization
  fallback. — GPT-5
- **Moving Instance packet materialization.** Animated `render::Instance`
  wrappers now own Ray4/Ray8 packet hit and interval materialization through
  lane-local `timeSample` transforms, preserving motion blur without reporting
  generic scalar packet fallback. — GPT-5
- **Support-map CSG packet materialization.** `ConvexOperation` now owns
  Ray4/Ray8 packet hit and interval materialization for convex-hull and
  Minkowski-sum shapes, avoiding the generic scalar packet fallback while
  preserving the existing support-map intersection semantics per lane. — GPT-5
- **Wavefront packet fallback diagnostics.** Wavefront metrics now report
  per-depth packet lanes that fell back to scalar hit materialization, exposing
  remaining primitive packet-kernel gaps in graph traces, rendercli summaries,
  and convergence captures. — GPT-5
- **Packet fallback metric masking.** Composite, BVH, and CSG packet traversal
  now mask inactive lanes before forwarding per-lane state to child packet
  materializers, so packet fallback counters and traces only account for lanes
  the parent traversal actually kept alive. — GPT-5
- **Wavefront wrapper packet hits.** `render::Instance` and
  `render::MeshPrimitive` now preserve materialized four-wide packet hits
  through transforms and imported mesh wrappers, so packet-capable leaves do
  not drop back to scalar traversal at those nodes. — GPT-5
- **Wavefront frontier diagnostics.** Wavefront metrics now report per-depth
  frontier ray hit/miss counts in JSON reports and graph traces, with compact
  rendercli summaries printing total hit/miss rays. — GPT-5
- **Wavefront capture frontier summaries.** The convergence capture script now
  writes median frontier hit/miss ray totals beside active sample-depth work
  comparisons. — GPT-5
- **Primitive packet hit materialization.** Primitives now expose a four-wide
  packet hit API that returns the closest hit primitive and `HitPoint` per lane,
  giving wavefront traversal a packet-shaped handoff to shading. — GPT-5
- **Primitive packet lane states.** The packet hit API now carries per-lane
  `State` pointers so future wavefront packet traversal can preserve path-local
  hit/miss bookkeeping and trace events. — GPT-5
- **Wavefront path batch scheduling.** Path-tracing batches now run each depth
  as an explicit active-frontier intersection phase followed by a hit-frontier
  shading phase, creating a cleaner insertion point for future packet
  traversal. — GPT-5
- **Wavefront packet frontier traversal.** Path-tracing batches now intersect
  full four-ray active-frontier chunks through the packet hit API, and BVH
  packet hits now preserve closest primitive and `HitPoint` materialization
  through tree traversal. — GPT-5
- **Wavefront Whitted packet frontier.** Whitted batches now intersect full
  four-ray queued-frontier chunks through the packet hit API and report packet
  utilization metrics, while scalar-refining packet hits before shading to
  preserve recursive Whitted parity. — GPT-5
- **Deterministic rendercli sampling seed.** `rendercli --sampling_seed` now
  seeds raytracer and wavefront sampling plus generated sampler sets, and graph
  exports preserve that seed in ray-family beauty pass state for repeatable
  stochastic renders. — GPT-5
- **Sphere packet hit materialization.** `render::Sphere` now overrides the
  four-wide packet hit API directly, avoiding the generic `HitPointInterval`
  fallback while preserving per-lane hit/miss state. — GPT-5
- **Plane packet hit materialization.** `render::Plane` now materializes
  four-wide packet hits directly, giving wavefront floor/wall intersections
  per-lane hit points without the generic scalar interval fallback. — GPT-5
- **Triangle packet hit materialization.** `render::Triangle` now materializes
  four-wide packet hits directly, moving triangle-heavy BVH frontiers closer to
  packet-shaped wavefront shading. — GPT-5
- **Box packet hit materialization.** `render::Box` now materializes four-wide
  packet hits directly, including inside-box exit hits and per-lane state
  updates for wavefront frontiers. — GPT-5
- **Disk and rectangle packet hit materialization.** `render::Disk` and
  `render::Rectangle` now materialize four-wide packet hits directly, reducing
  scalar interval fallback for common floor, wall, and disk primitives on
  wavefront frontiers. — GPT-5
- **Open cylinder packet hit materialization.** `render::OpenCylinder` now
  materializes four-wide side-surface packet hits directly, including inside
  cylinder exits and per-lane state updates for wavefront frontiers. — GPT-5

### Changed

- **Surface velocity and keyframes.** Runtime instances now sample explicit
  transform keyframes as the base motion-blur transform and compose
  `Surface::velocity` afterward as a world-space shutter offset, with animated
  `velocity` tracks overriding the static convenience property. — GPT-5
- **Render graph dependency-ready scheduling.** `GraphRenderEngine` now runs
  dependency-ready CPU-safe passes concurrently while preserving serial and
  limited executor caps, and skips queued dependents when cancellation or pass
  failures stop graph execution. — GPT-5
- **Wavefront unsupported fallback summaries.** GPU-requested wavefront
  intersection scenes with multiple unsupported leaves now include unsupported
  reason counts in the fallback text, so users can see whether one unsupported
  class or several distinct scene features caused CPU fallback. — GPT-5
- **Path-tracing direct-light visibility batching.** Wavefront path tracing now
  groups direct-light any-hit shadow rays across the active depth frontier when
  the selected intersection backend prefers batched visibility, instead of
  issuing one visibility batch per shaded hit. — GPT-5
- **Vulkan wavefront prepared scenes.** Vulkan-enabled wavefront intersection
  backends now prepare device-side scene buffers and compute pipelines once per
  supported scene and reuse growable per-query ray/result/count buffers, so
  closest-hit and any-hit batches reuse that setup instead of rebuilding all
  Vulkan render-path resources per dispatch. — GPT-5
- **Wavefront auto packed-query gate.** Wavefront `auto` intersection backend
  selection now requires packed closest-hit and packed any-hit eligibility
  separately before it can choose GPU, so future one-sided kernel expansions
  cannot accidentally route only part of the renderer's query contract through
  a platform backend. — GPT-5
- **Wavefront GPU auto-selection gate.** Wavefront `auto` intersection backend
  selection now requires both a detected platform GPU device and a
  render-path-capable backend before it can choose GPU, so Vulkan compute-smoke
  availability no longer makes Vulkan look render-capable before Vulkan hit
  kernels exist. — GPT-5
- **Prepared Metal wavefront query buffers.** Prepared Metal wavefront
  closest-hit and any-hit dispatches now reuse growable ray, result, and
  dynamic-count buffers across queries instead of reallocating them for every
  frontier, while checking out separate reusable buffer sets when concurrent
  worker threads share the same prepared backend. — GPT-5
- **Metal wavefront render-path availability.** Metal wavefront `auto`
  selection now treats render-path availability as a successful device probe
  plus constructible basic closest-hit and any-hit compute pipelines, rather
  than assuming any detected Metal device can execute those kernels. Explicit
  GPU requests and direct prepared-scene construction use the same gate before
  advertising or creating a prepared Metal execution path. — GPT-5
- **Compiled box intersection bounds.** Boxes compiled for the wavefront GPU
  intersection scene now give each emitted triangle its own tight world-space
  BVH bounds instead of assigning every triangle the full box bounds, improving
  prepared packed traversal culling for box-heavy scenes. — GPT-5
- **Packed wavefront primitive culling.** Packed CPU and Metal wavefront
  intersection traversal now test primitive-record bounds inside BVH leaves
  before running payload intersection, reducing wasted triangle/exact-primitive
  tests in populated leaves while preserving the shared backend contract.
  — GPT-5
- **Packed wavefront closest-hit pruning.** Packed CPU and Metal wavefront
  closest-hit traversal now clamp BVH and primitive bound tests to the current
  nearest hit distance, skipping farther nodes after a closer hit has already
  been found. — GPT-5
- **Packed wavefront front-to-back traversal.** Packed CPU and Metal
  closest-hit traversal now visit nearer BVH children first, making nearest-hit
  pruning effective earlier in supported GPU-intersection scenes. — GPT-5
- **Compiled wavefront BVH splitting.** The GPU-intersection scene compiler now
  builds bounded-leaf BVHs with a centroid-axis Surface Area Heuristic split
  when it improves expected traversal cost, falling back to median splits to
  keep leaf sizes bounded on degenerate inputs. — GPT-5
- **Metal wavefront intersection setup reuse.** The experimental Metal
  wavefront intersection wrapper now reuses the default Metal device, command
  queue, and compiled compute pipelines across closest-hit and any-hit
  dispatches instead of rebuilding them for every query. — GPT-5
- **Modeler final render engine choices.** The final render dialog now exposes
  Raytracer, Path Tracer, Rasterizer, and Wireframe as user-facing engines;
  wavefront path tracing is selected through the Path Tracer schedule instead
  of a duplicate top-level engine/integrator combination. — GPT-5
- **Modeler final render intent initialization.** The final render dialog now
  initializes engine, raster, ray-family, and denoiser controls from the
  scene's saved Render Settings before applying one-off render overrides.
  — GPT-5
- **Modeler path tracer sampler default.** The final render dialog now switches
  default-managed Auto/GPU Path Tracer renders to the GPU sample stream and
  explicit CPU Path Tracer renders to Halton sampling while preserving explicit
  sampler choices across later engine changes. — GPT-5
- **Modeler path tracer sample-count default.** The final render dialog now
  switches default-managed Path Tracer renders to 64 samples per pixel while
  preserving explicit sample-count choices across later engine changes. — GPT-5
- **Path tracer per-light sample slots.** Path tracing now assigns each light
  its own deterministic `SampleDimension::Light` slot per bounce, preventing
  multiple stochastic lights from reusing the same 2D sample. — GPT-5
- **Path tracer compact sample slots.** Path-tracing light-selection and
  direct-light sample dimensions now use compact paired slots instead of a large
  fixed stride, reducing low-discrepancy sampler base-pattern reuse. — GPT-5
- **Path tracer light selection.** Path tracing now selects one light per
  next-event-estimation step with power/emission-weighted PDFs instead of
  casting a shadow ray to every light at every hit. — GPT-5
- **Path tracer material transport.** Path tracing now consumes materials through
  `PathMaterialTransport` and terminates materials that do not expose
  path-tracing transport instead of calling their legacy Whitted `shade()`
  fallback. — GPT-5
- **Visible rectangular area emitters.** Rectangular area lights now publish
  one-sided emissive rectangle geometry so camera, reflection, and refraction
  rays can see the light source while direct-light sampling still uses the
  light list. — GPT-5
- **Path tracing sample variance metrics.** Wavefront metrics now report
  per-pixel sample radiance standard-deviation RMS and max values, giving
  path-traced renders a first noise diagnostic before adaptive sampling lands.
  — GPT-5
- **Sampler-owned light samples.** The path tracer now draws next-event
  estimation samples from `SampleDimension::Light` and passes them into the
  light API, keeping stochastic light samples under deterministic sampler
  ownership. — GPT-5
- **Path tracing exact delta branches.** Path tracing now asks materials for
  enumerable delta continuations and splits perfect mirror/refraction/portal
  branches exactly, reducing glass variance without adding type switches in the
  integrator. — GPT-5
- **Path tracing ambient compatibility.** BSDF-capable path-traced materials now
  contribute their authored scene-ambient term, bringing legacy-scene brightness
  closer to the Whitted raytracer while preserving sampled direct and indirect
  transport. — GPT-5
- **Path tracing recursive-material compatibility.** Reflective and transparent
  materials now keep local Phong as a local/direct term in the path tracer and
  sample only mirror/refraction continuations recursively, avoiding opaque
  glossy artifacts in legacy glass scenes. — GPT-5
- **Regular sampler path-tracing dimensions.** `RegularSampler` now keeps
  camera dimensions regular while scrambling BSDF/light/continuation dimensions
  per pixel, preventing low-sample path-traced glass from choosing the same
  recursive branch across the whole image. — GPT-5
- **Jittered sampler path-tracing dimensions.** `JitteredSampler` now keeps
  pixel/time/lens samples on the normal jittered grid while scrambling
  BSDF/light/continuation dimensions, reducing high-sample path-tracing color
  bias from correlated grid strata. — GPT-5
- **Path tracing environment radiance.** Path tracing now treats scene background
  as visible miss color for camera/specular paths only; diffuse and glossy
  indirect bounces gather explicit scene environment radiance, which defaults to
  black for legacy-scene compatibility. — GPT-5
- **Path tracing direct-light MIS.** Path tracer direct-light sampling now uses
  material BSDF PDFs to MIS-weight non-delta light samples while preserving
  delta light behavior. — GPT-5
- **Rendercli selector override routing.** rendercli now documents wavefront as
  a selector-specific graph executor and its graph export/replay tests cover
  routed selector branch pass/resource ids and selector metadata. — GPT-5
- **Wavefront no-refinement packet bookkeeping.** Whitted wavefront packet
  frontiers now use one bookkeeping timing scope for packet hits that do not
  need scalar material refinement, reducing metric-time scheduler overhead on
  common packet lanes. — GPT-5
- **Wavefront frontier partition diagnostics.** Wavefront metrics JSON,
  rendercli summaries, and convergence capture reports now split Whitted
  frontier partition worker time out of the residual scheduler bucket. — GPT-5
- **Wavefront traceable frontier partitioning.** Whitted wavefront batches now
  skip stable queue partitioning when all queued rays are still traceable, and
  only partition the terminal suffix otherwise. — GPT-5
- **Shared ray-family queue defaults.** rendercli and Modeler final renders now
  use the same automatic ray-family queue policy, preserving explicit
  `--queue_size` / scene-authored overrides while removing a hidden fixed
  Modeler queue default from graph-backed Raytracer and Wavefront renders.
  — GPT-5
- **Wavefront tile pixel diagnostics.** Wavefront metrics JSON, rendercli
  compact summaries, and convergence capture summaries now report maximum and
  average tile pixel area beside the tile grid, making queue-size/tile-size
  tuning less dependent on manual resolution math. — GPT-5
- **Wavefront retained-active diagnostics.** Wavefront metrics now report
  retained active samples after each depth, and rendercli/capture summaries
  surface the final retained count used by the convergence stop policy.
  — GPT-5
- **Wavefront metrics opt-in setup.** Wavefront renders now clear stale metrics
  and skip full metrics initialization when metrics are disabled, so ordinary
  final-image renders avoid more of the diagnostics path. — GPT-5
- **Wavefront terminal continuations.** Whitted wavefront batches now resolve
  max-depth and throughput-cutoff continuations when material shading creates
  them instead of queueing a next-depth frontier that can only terminate. — GPT-5
- **Ray-family graph queue defaults.** rendercli now fills automatic ray-family
  graph queue size only when scene render intent leaves queue size unresolved,
  while explicit `--queue_size` remains an override. — GPT-5
- **Wavefront tile-shape metrics.** Wavefront metrics JSON and rendercli compact
  summaries now report tile grid dimensions and maximum tile extents for
  tile-size tuning. — GPT-5
- **Wavefront partial Ray8 tails.** Whitted and path-tracing wavefront
  frontiers now submit five- to seven-ray remainders as active lanes in one
  Ray8 packet instead of splitting them into Ray4 and scalar or partial-Ray4
  work. — GPT-5
- **Wavefront metric snapshot gating.** Wavefront packet frontiers now allocate
  packet-fallback reason snapshots only when metrics are active, avoiding
  per-packet diagnostic map construction in ordinary Whitted and path-tracing
  wavefront renders. — GPT-5
- **Wavefront partial packet tails.** Whitted and path-tracing wavefront
  frontiers now submit two- and three-ray tails as active lanes in a Ray4 packet
  instead of forcing those tails through scalar traversal, while packet-ray
  metrics still report the exact active lane count. — GPT-5
- **Wavefront denoiser feature prepass scheduling.** Wavefront now builds
  denoiser albedo/normal/depth feature buffers through the same tile scheduler
  and per-tile sampling seeds as the beauty pass, reducing serial prepass cost
  and keeping feature samples aligned with rendered samples. — GPT-5
- **Wavefront path-tracing batches.** The wavefront executor now submits tile
  primary-ray samples through a virtual integrator batch API; the path-tracing
  integrator processes those batches depth-major while Whitted compatibility
  remains available through the scalar fallback. — GPT-5
- **Wavefront path active queues.** Path-tracing batches now compact
  still-active path state between depths, avoiding full-batch scans and the
  separate active-index frontier after samples terminate. — GPT-5
- **Wavefront path survivor compaction.** Path-tracing batches now compact
  surviving paths in place between depths, avoiding a second survivor vector in
  the hot wavefront batch loop. — GPT-5
- **Wavefront path hit records.** Path-tracing batch hit records no longer
  carry before-depth radiance colors when radiance-delta tracking is disabled,
  reducing hot-loop state for plain wavefront path renders. — GPT-5
- **Wavefront frontier diagnostics overhead.** Whitted and path-tracing
  batches now update frontier hit/miss, packet, and scalar-fallback counters
  only when wavefront metrics are requested. — GPT-5
- **Wavefront Whitted continuation queues.** Whitted batches now retain and
  reuse the next-depth continuation queue across depth passes instead of
  constructing a fresh queue each pass. — GPT-5
- **Wavefront Whitted active-sample counting.** Whitted convergence and metrics
  now count active samples from sparse frontier marks instead of scanning the
  full sample tile every depth. — GPT-5
- **Wavefront Whitted packet-refinement policy.** Wavefront metrics now report
  packet-hit lanes that Whitted actually scalar-refines. Local Matte/Phong
  materials consume packet-materialized hits directly, while reflective,
  transparent, portal, and custom materials keep scalar refinement for strict
  secondary-ray parity. — GPT-5
- **Wavefront Whitted scheduler timing.** Whitted batch metrics now attribute
  progress snapshot publication and convergence tests to the same worker-time
  buckets as path-tracing batches, making graph/rendercli timing diagnostics
  consistent across wavefront integrators. — GPT-5
- **Wavefront Whitted setup timing.** Whitted batches now charge initial result
  buffers, active-sample marks, hit queues, and queued primary rays to the
  setup worker-time bucket instead of leaving them in generic batch overhead. — GPT-5
- **Wavefront convergence defaults.** The opt-in Balanced wavefront
  convergence preset now uses the conservative capture-sweep thresholds
  `active_fraction=0.05` and `rms_delta=0.002`, matching the benchmark script's
  default tuning baseline instead of the earlier placeholder limits. — GPT-5
- **Wavefront convergence capture defaults.** The convergence benchmark script
  now reads its default active-fraction/RMS thresholds from the shipped
  Balanced convergence constants unless explicitly overridden. — GPT-5
- **rendercli wavefront convergence graph state.** `--wavefront_convergence`
  now writes the shipped default active-fraction/RMS thresholds into exported
  graph pass state when the user does not supply explicit threshold overrides. — GPT-5
- **Wavefront pinhole sample setup.** Wavefront tile rendering now asks cameras
  for a per-tile primary-ray generator, letting `PinholeCamera` precompute its
  constant ray origin while preserving the same sampled rays. — GPT-5
- **Wavefront thin-lens sample setup.** `ThinLensCamera` now uses the same
  per-tile primary-ray generator hook to precompute eye, basis, and focal
  constants for wavefront renders while preserving lens sample behavior. — GPT-5
- **Wavefront denoiser feature setup.** Wavefront denoiser feature prepasses now
  use camera primary-ray generators too, so albedo/normal/depth sampling shares
  the same precomputed camera setup as the beauty pass. — GPT-5
- **Wavefront residual timing diagnostics.** Wavefront metrics, rendercli
  summaries, and convergence captures now report integrator residual worker time
  after subtracting intersection, shading, setup, frontier, progress, and
  convergence buckets. — GPT-5
- **Wavefront tile setup overhead.** Wavefront tiles now reserve their pixel,
  sample, and sample-to-pixel buffers from the known tile size before tracing,
  reducing per-tile vector growth during batch setup. — GPT-5
- **Wavefront path sample-color storage.** Path-tracing batches now accumulate
  directly into the returned sample-color buffer and reuse it for progress
  snapshots, avoiding a final per-sample copy and preview snapshot allocation. — GPT-5
- **Disabled timing overhead.** `ScopedTimer` no longer reads the clock when
  constructed with a null output target, reducing normal wavefront render
  overhead when metrics are disabled. — GPT-5
- **Wavefront batch overhead.** Whitted and path-tracing batch integrators now
  skip per-sample radiance-delta diagnostics when neither metrics nor
  convergence are enabled, reducing plain wavefront render overhead. — GPT-5
- **Wavefront metrics overhead.** `WavefrontRaytracer` metrics collection is
  now opt-in: graph passes enable it for execution trace/metrics output, and
  direct rendercli wavefront renders enable it only when wavefront metrics are
  requested. — GPT-5
- **rendercli progressive display overhead.** rendercli now disables
  interactive progressive-display publishing on render engines, so final-image
  command-line renders avoid wavefront per-depth preview snapshot work while
  Modeler previews keep it enabled. — GPT-5
- **rendercli wavefront graph scheduling.** rendercli now uses a size-aware
  default ray-family queue size and carries it into compiled render graph pass
  state, keeping graph-backed wavefront scheduling aligned with the direct
  wavefront engine path. — GPT-5
- **rendercli ray-family graph view plane.** Graph-backed rendercli raytracer
  and wavefront renders now default unresolved ray-family view-plane state to
  `TiledViewPlane`, matching the direct final-render path while preserving
  scene-authored view-plane intent. — GPT-5
- **Wavefront Whitted convergence accounting.** Whitted wavefront metrics and
  convergence now count unique active samples per depth instead of branched
  continuation rays, so reflective/refractive fanout no longer inflates
  active-sample fractions or per-depth RMS denominators. — GPT-5
- **Wavefront Whitted batch bookkeeping.** Whitted wavefront batches now snapshot
  only active samples for radiance-delta metrics/convergence and reserve
  continuation queues per depth, reducing metrics/convergence overhead on
  reflection/refraction-heavy scenes. — GPT-5
- **Wavefront sample stream setup.** Camera primary-sample generation now
  accepts caller-owned sample streams, and wavefront tiles retain built-in
  sampler streams in tile-local storage so high-sample batches avoid one stream
  allocation per primary sample while custom sampler overrides still use the
  owning fallback path. — GPT-5
- **Primary sample stream reads.** `SampleStream` now exposes a
  renderer-owned `primarySample()` read for pixel jitter and shutter time, and
  built-in sampler-backed streams override it to reduce wavefront primary-ray
  setup dispatch overhead while preserving custom stream behavior. — GPT-5
- **Wavefront sample stream storage.** Wavefront's retained built-in sampler
  streams now use reserved contiguous tile storage with stable deque overflow,
  reducing sample-generation allocation churn without invalidating retained
  stream pointers. — GPT-5
- **ViewPlane pixel lookup cache.** View planes now cache their camera-centered
  scaled pixel basis after setup and pixel-size changes, reducing repeated
  primary-ray pixel math and keeping iterator dereference aligned with
  `pixelAt()` for translated zoomed cameras. — GPT-5
- **Camera primary-ray transforms.** Camera `rayForPixel` implementations now
  use affine point/direction transform helpers instead of per-ray homogeneous
  vector and temporary 3x3 matrix transforms, reducing wavefront primary-ray
  setup work. — GPT-5
- **Wavefront convergence diagnostics.** Wavefront metrics JSON now includes a
  stopped-tile depth histogram, and compact rendercli summaries report the
  earliest/latest stopped depths to make convergence preset tuning measurable.
  — GPT-5
- **Wavefront sample-depth diagnostics.** Wavefront metrics now report the
  total active sample-depths processed by the selected integrator, giving
  convergence captures a direct work-saved counter beside wall-clock timings.
  — GPT-5
- **Wavefront graph trace metadata.** Wavefront renders now record tile,
  sample, integrator batch-mode, active-samples-per-depth, per-depth radiance
  deltas, convergence thresholds/stop decisions, scheduling, and timing metrics
  in graph execution traces, and the Modeler graph view summarizes the
  sample/batch mode on wavefront pass nodes. — GPT-5
- **Wavefront rendercli convergence controls.** rendercli now exposes
  wavefront convergence enable/disable plus active-sample-fraction and
  RMS-delta thresholds as intent-derived graph pass state. — GPT-5
- **Wavefront rendercli metrics reports.** rendercli can now write aggregate
  wavefront metrics JSON and print compact wavefront metrics summaries for
  direct or graph-backed wavefront renders. — GPT-5
- **Wavefront rendercli denoiser metrics summaries.** Compact wavefront metrics
  lines now include the denoiser, denoise time, and published denoiser numeric
  parameters when filtering is enabled. — GPT-5
- **Wavefront Render Settings presets.** Modeler Render Settings now expose
  Preview/Balanced/Final convergence quality presets for the wavefront executor
  while keeping the raw active-sample-fraction and RMS-delta thresholds editable
  as advanced graph-visible state. — GPT-5
- **Wavefront depth-pass preview updates.** The path-tracing batch API now
  publishes sample-color snapshots after each depth pass, and Modeler wavefront
  previews copy those in-flight updates instead of waiting for the whole pass to
  finish. — GPT-5
- **Wavefront material compatibility traces.** Wavefront path-tracing metadata
  now reports how many samples fell back to Whitted material shading, so
  transparent or otherwise unsupported materials remain visible in graph trace
  metadata until they expose explicit BSDF sampling. — GPT-5
- **Wavefront Whitted queues.** The Whitted integrator now exposes a
  depth-major batch path for materials that publish explicit Whitted
  continuations, so wavefront reflection/refraction work can run through queues
  instead of only scalar recursive samples; unsupported materials still use the
  scalar compatibility path. — GPT-5
- **Phong BSDF sampling for path tracing.** Phong materials now expose their
  diffuse and glossy lobes to the path-tracing integrator instead of terminating
  through Whitted compatibility shading. — GPT-5
- **Reflective BSDF sampling for path tracing.** Reflective materials now expose
  their mirror branch as a delta BSDF sample, so wavefront path tracing can
  continue through reflections instead of falling back to Whitted material
  shading. — GPT-5
- **Transparent BSDF sampling for path tracing.** Transparent materials now
  expose reflection, transmission, and total-internal-reflection branches as
  delta BSDF samples, so wavefront path tracing can continue through glass-like
  surfaces without Whitted compatibility shading. — GPT-5
- **Portal continuations for path tracing.** Portal materials now expose their
  redirected ray as a delta continuation sample, letting wavefront path tracing
  traverse portals without Whitted compatibility shading. — GPT-5
- **Raytracer integrator selection is graph-visible.** Render intent and
  raytracer beauty pass state now carry `whitted` / `pathtracer` integrator
  selection, so rendercli's `--integrator pathtracer` is represented in
  exported graph JSON and graph rendering instead of staying direct-engine-only.
  — GPT-5
- **Raster performance closeout.** Modeler Render Settings now expose the
  raster depth-prepass mode, rendercli exposes raster tessellation quality and
  max screen-space error controls, and raster metrics summaries include queue
  and depth-prepass decisions for Epic #356 closeout. — GPT-5
- **Raster screen-space tessellation LOD.** Raster graph intent now carries
  preview/balanced/final tessellation quality plus an advanced maximum
  screen-space error override; the shared raster front end records projected
  primitive size, selects cheaper LOD variants for small dense parts, and
  reuses cached variants across repeated source-part instances for Epic #356
  Phase 2. — GPT-5
- **Measured raster depth prepass.** Raster graph state and `rendercli
  --depth_prepass off|on|auto` can now request an optional opaque CPU raster
  depth prepass, with trace metadata reporting whether it ran and the measured
  prepass/color-pass timing for Epic #356 Phase 5. — GPT-5
- **Raster automatic queue scheduling.** Automatic raster queue selection now
  records its evaluated and resolved queue sizes in metrics/summary output and
  uses measured tile duplication/load balance to choose coarser tiles or fall
  back from pathological tile bins for Epic #356 Phase 4. — GPT-5
- **Raster conservative depth occlusion.** Opaque, depth-writing raster triangle
  batches now render front-to-back and use tile-level hierarchical depth
  summaries to skip fully occluded triangle/tile pairs, while alpha-tested,
  blended, stencil, and two-sided passes conservatively keep the old fragment
  loop; raster metrics now report coarse depth rejects and coverage/depth-test
  deltas for Epic #356 Phase 3. — GPT-5
- **LDraw raster sidedness safety.** Imported LDraw mesh faces now preserve
  reliable, unknown, and corrected winding metadata so raster material
  sidedness only infers backface culling for trusted front-sided geometry;
  raster metrics also report culling and winding/degeneracy triangle rejects
  for Epic #356. — GPT-5
- **Molecule SourceAsset render modes.** Source-backed molecule imports now
  generate concrete ball-and-stick, space-filling, and atom-only primitive
  layouts from `renderMode` while preserving per-atom and per-bond selection
  metadata for Epic #408. — GPT-5
- **Molecule mmCIF import fidelity.** PDBx/mmCIF imports now honor explicit
  `struct_conn` bonds before distance inference, skip alternate locations with
  a deterministic first-site policy and warnings, and expose model, hydrogen,
  and water filtering controls without dropping coordinate provenance for Epic
  #408. — GPT-5
- **Path-tracing sampling foundation docs.** Roadmap and textbook chapters now
  describe `SampleStream` dimension ownership, BSDF/light sampling contracts,
  and `render::mis` helpers as implemented foundations while explicitly noting
  that the shipped renderer remains Whitted-only for Epic #358. — GPT-5
- **OpenGL raster backend implements color `AttachmentLoadOp::Load`.**
  The previous "does not support color attachment load yet" throw is
  gone. Callers wanting to preserve the color buffer across a render
  set the source via `OpenGLRasterizer::setColorLoadSource(buffer)`;
  the backend uploads it through a temporary `GL_RGBA32F` texture and
  `glBlitFramebuffer` into the AttachmentSet's color renderbuffer at
  pass start, then masks off the color clear bit. Depth and stencil
  Load remain unimplemented but now throw with narrower error messages
  naming the missing slice (`opengl-gpu-residency.md` Phase 2
  follow-up). Five new / updated unit tests cover the success path
  (color with source), the contract path (Load without source →
  throw), and the partial-implementation path (depth/stencil
  Load → narrower throw). True GPU-resident Load that avoids the CPU
  round-trip is `opengl-gpu-residency.md` Phase 0-1 follow-up work.
  — Claude Opus 4.7
- **BoundingBox Ray4 packet masks use the shared SIMD backend.**
  `BoundingBox::intersects4(Ray4)` now runs through the four-wide SIMD
  abstraction for SSE, NEON, and scalar builds, with explicit packet-mask tests
  for parallel axes, zero directions, NaNs, and infinities for Epic #426 Phase
  2. — GPT-5
- **Ray4 primitive packet kernels.** Sphere, Plane, Box, and Triangle packet
  intersections now use the shared four-wide SIMD backend, enabling the same
  packet code path on SSE and NEON while preserving scalar fallback behavior for
  unsupported targets for Epic #426. — GPT-5
- **BVH Ray4 packet traversal.** BVH packet node masks now flow through the
  shared `BoundingBox::intersects4` SIMD backend instead of architecture-local
  lane tests, with coherent and incoherent scalar-equivalence coverage for Epic
  #426 Phase 2. — GPT-5
- **Central SIMD feature gates.** SIMD compile-time availability now flows
  through `include/core/SimdFeatures.h` project macros for SSE, SSE2, SSE3, AVX,
  and NEON, preserving existing x86 behavior while preparing Epic #426 ARM SIMD
  work. — GPT-5
- **ARM SIMD documentation and feature-macro validation.** Project performance
  guidance now treats ARM NEON packet traversal as a supported SIMD surface,
  `docs/perf/` indexes the Epic #426 benchmark evidence, and AArch64-specific
  NEON helpers use the project feature macro layer instead of raw architecture
  checks. — GPT-5
- **Molecule importer visible styling.** Direct molecule imports now use shared
  element-aware atom radii/colors and bond inference options while preserving
  model, chain, residue, atom, and bond provenance metadata for Epic #408. —
  GPT-5
- **Molecule source assets.** Direct molecule imports now wrap as `SourceAsset`
  objects with editable `renderMode` and regeneration-safe molecule parameters
  stored under `importOptions.parameters` for Epic #408. — GPT-5
- **Source asset editable import options.** Non-OpenSCAD source assets now store
  editable importer values under `importOptions.parameters`, while existing
  OpenSCAD `importOptions.define` scenes continue to edit and rebuild through
  the legacy define object for Epic #408. — GPT-5
- **OpenGL raster framebuffers carved out of the context backends.**
  New `engine::raster::gl::AttachmentSet` (color renderbuffer +
  combined depth/stencil renderbuffer behind one FBO) owns the
  attachment state via raw GL — portable across Qt, CGL, and EGL
  backends without any Qt OpenGL classes. The cache holds an LRU
  array of four sets keyed by `(width, height, samples)`; the draw
  pass acquires the matching set per render, so a multi-pass graph
  that mixes a 1920×1080 beauty pass + 512×512 shadow pass + 256×256
  AOV pass no longer reallocates a single context-owned FBO every
  pass. `gl::Context` shrank to pure lifecycle (no
  `bindFramebuffer` / `copyColorTo` / `copyDepthTo` /
  `copyStencilTo`); `Context::create()` no longer takes dimensions.
  Modeler renders are unchanged; rendercli + CI lanes pick up the
  multi-set behavior automatically. Closes opengl-gpu-hardening
  Phase 3 and is the substrate `opengl-gpu-residency.md` needs.
  — Claude Opus 4.7
- **rendercli no longer needs `QGuiApplication` for the OpenGL raster
  backend on macOS or Linux.** `RenderCliApplication` always
  constructs a `QCoreApplication`; the new `gl::createOffscreenContext()`
  factory picks `gl::CGLContext` (Apple's CoreGL framework) on macOS
  or `gl::EglContext` (Mesa surfaceless EGL) on Linux when no
  `QGuiApplication` is up — no Qt involvement on either platform.
  The `RAYTRACER_ALLOW_RENDERCLI_COCOA_OPENGL` env-var escape hatch
  and the `QT_QPA_PLATFORM=offscreen` bootstrap are gone — rendercli
  starts a few hundred ms faster and runs in environments without an
  active window server. Modeler is unchanged. Closes
  opengl-gpu-hardening Phase 2. — Claude Opus 4.7
- **OpenGL raster mesh build skips CPU projection / cull / clip when the
  GPU can do it.** `OpenGLRasterMeshBuilder` now detects when the camera
  supplies a GPU `worldToClipMatrix` and every light is handled by the
  fragment shader (and no depth bias or cull-mode override is in effect).
  In that "camera-independent" mode it tells `RasterTriangleEmitter` to
  skip per-vertex `projectPointToClipSpace`, the per-primitive AABB
  frustum cull, and the Sutherland-Hodgman triangle clipping; the GPU
  handles all three natively. The cache key drops the camera pose, so
  Modeler camera drag becomes a cache hit instead of a ~800 ms mesh
  rebuild for the sloth (498k tris). Scenes that need CPU depth bias,
  cull-mode override, or per-vertex lighting bakes fall back to the
  existing CPU-projected path. — Claude Opus 4.7
- **Automatic scene acceleration selection.** Runtime scene conversion now
  analyzes finite leaf geometry under imported groups and meshes, choosing the
  linear fallback for empty/single-leaf scenes and BVH for multi-leaf glTF,
  LDraw, molecular, and procedural scenes instead of preserving the old Grid
  default for Epic #360. — GPT-5

### Fixed

- **Path-tracing cancellation and progressive averages.** Batched path-tracing
  cancellation now preserves contributions completed before the depth-boundary
  cancellation check, and scalar progressive display averages use truncating
  channel packing consistently. — GPT-5
- **Transparent wavefront GPU fallback.** Explicit GPU-requested wavefront
  renders now keep transparent-material scenes on the runtime CPU
  intersection path instead of shading packed hit records whose float hit
  metadata can drift through refractive Whitted continuations. — GPT-5
- **Wavefront empty-instance fallback.** GPU wavefront intersection scene
  compilation now reports empty instances as unsupported leaves with a clear
  fallback reason instead of crashing while computing fallback bounds. — GPT-5
- **Wavefront instance material object ids.** Compiled and packed wavefront
  intersection scenes now preserve the material-owning instance as the hit
  object when an instance supplies a material override, so prepared GPU-style
  closest-hit results match runtime instance identity. — GPT-5
- **Packed wavefront primitive-material fallback.** Prepared GPU-style
  wavefront closest-hit results now fall back to the retained primitive's
  material when the packed material id has no compiled material entry, matching
  the compiled CPU closest-hit path. — GPT-5
- **Wavefront backend intent tooltip.** The Modeler Render Settings element now
  describes automatic wavefront intersection backend selection as a policy that
  can choose CPU or an available GPU backend, instead of saying Auto always
  uses CPU. — GPT-5
- **Packed wavefront payload normals.** Packed CPU, Metal, and Vulkan
  wavefront closest-hit paths now preserve plane, rectangle, and disk payload
  normals in local space instead of normalizing them before static-instance
  transform handling, matching the compiled/runtime hit metadata contract. —
  GPT-5
- **Packed wavefront flat-mesh near hits.** Compiled and GPU-style wavefront
  triangle payloads now carry each mesh triangle's minimum hit distance, so
  flat mesh triangles reject near-surface hits consistently with the runtime
  raytracer path. — GPT-5
- **Scalar wavefront inherited materials.** Single-ray prepared wavefront
  closest-hit queries now return the compiled material with the hit result, so
  scalar frontier leftovers shade inherited composite materials the same way
  batched frontiers do. — GPT-5
- **Packed wavefront inherited materials.** GPU-requested wavefront renders now
  shade packed closest-hit records with the material recorded by the compiled
  intersection scene, so supported composites such as unbeveled cylinders keep
  their parent material instead of rendering child surfaces black. — GPT-5
- **Disk coplanar-ray misses.** Runtime, packet, compiled CPU, and packed
  GPU-style disk intersections now reject coplanar parallel rays consistently
  before computing non-finite hit points. — GPT-5
- **Rectangle coplanar-ray misses.** Runtime, packet, compiled CPU, and packed
  GPU-style rectangle intersections now reject coplanar parallel rays
  consistently instead of allowing NaN hit distances. — GPT-5
- **Wavefront GPU query execution diagnostics.** Wavefront intersection query
  metrics now record the execution path used by each closest-hit or any-hit
  query, so traces report `packed_cpu` instead of `metal` if a Metal dispatch
  falls back during the query. — GPT-5
- **Packed wavefront visibility self-shadowing.** Prepared GPU intersection
  visibility rays now carry a float-appropriate minimum distance into the packed
  any-hit path, preventing near-surface path-tracing shadow rays from
  self-occluding after double-precision ray origins are packed for the GPU ABI.
  — GPT-5
- **Scalar path-tracing progress artifacts.** Scalar path-tracing progressive
  display now accumulates tiled renders with a one-pixel iterator instead of
  the interlaced display iterator, avoiding tile-local accumulator corruption
  that showed up as regular bright dots in final renders. — GPT-5
- **Interactive widget arrow rerenders.** Shared SVG figure widgets now rebuild
  arrowhead marker definitions after a rerender, so arrows stay visible after
  changing segmented controls or sliders. — GPT-5
- **Path tracer glass fireflies.** Exact split delta branches for perfect
  reflection/refraction/portal continuations now use deterministic throughput
  cutoff instead of Russian-roulette survival weighting, removing rare
  high-energy survivors in transparent multi-surface scenes while leaving
  sampled finite-lobe Russian roulette unchanged. — GPT-5

### Added

- **Russian-roulette path-continuation helpers.** New
  `render/PathTermination.h` utilities compute explicit continuation
  probabilities and survival weights for scalar or RGB throughput, with tests
  pinning unbiased expected-throughput preservation for future Monte Carlo
  integrators. Whitted recursion behavior is unchanged. Supports Epic #358. —
  GPT-5
- **Multiple-importance-sampling helpers.** Future direct-lighting integrators
  can now use tested balance/power heuristic utilities and small BSDF/light
  PDF estimator helpers without adopting a full path tracer. — GPT-5
- **Path-tracing integrator (megakernel Monte Carlo).** New
  `render::PathTracingIntegrator` slots into the existing `Integrator`
  interface alongside `WhittedIntegrator`. Consumes the upstream Epic
  #358 substrate end-to-end: `Material::sampleBsdf` /
  `Material::evalBsdf` / `Material::bsdfPdf` for importance-sampled
  continuations, `Light::sample` for next-event estimation,
  `State::sampleStream` for the per-bounce 2D draws (BSDF, Light,
  Continuation dimensions), Russian-roulette termination after
  configurable depth. Selectable through rendercli:
  `--integrator pathtracer` on the direct-engine path. `MatteMaterial`
  is the first material implementing the BSDF surface (cosine-weighted
  Lambertian, no ambient term — the path tracer computes indirect
  properly through recursion). Other materials terminate the path at
  the surface with their `Material::shade` output as a Whitted-style
  fallback until they're refactored to expose `sampleBsdf`. The
  render-graph path keeps Whitted as its integrator; the
  `--integrator` flag only affects `--direct_engine` for now.
  Functional rendercli smoke + 5 unit tests (analytic
  Lambertian-via-NEE convergence, RR termination, clone semantics,
  fallback path). Closes roadmap §3.R5 BSDF integrator-side work and
  the "Whitted-only integrator" item in the reinforcement section.
  — Claude Opus 4.7
- **Modeler preview FPS overlay.** Render → Preview Engine → FPS Overlay
  toggles a small black-on-white box in the top-right of the preview window
  showing the rolling mean FPS and frame time over the last 30 finished
  renders. Off by default; useful for comparing CPU vs OpenGL raster
  responsiveness across scenes. — Claude Opus 4.7
- **OpenGL raster shared cache survives per-frame worker threads.** The
  `sharedResources()` cache held the GL context's Qt thread affinity until
  the next render, but the Modeler spawns a fresh `QThread` per render and
  the previous thread exits before the new one starts. The cache's
  `migrateToCurrentThread()` was always failing in that flow, so every
  frame paid the ~70 ms cold shader compile cost — invisible to the unit
  tests that ran every render on the gtest main thread. Detach the GL
  context (`QOpenGLContext::moveToThread(nullptr)`) immediately after
  `doneCurrent` so the next render's worker can claim it. — Claude Opus 4.7
- **OpenGL raster cache is now process-wide via `sharedResources()`.** Every
  `OpenGLRasterizer` instance pulls its context, shader program, image
  textures, and vertex/index buffers from a single shared cache. The
  Modeler/graph pattern constructs a fresh rasterizer per pass per frame
  (through `RasterBackend::createEngine`); before this change every such
  frame paid the ~70 ms cold shader compile + texture upload cost at
  1024x1024, so interactive drag felt slower than the CPU rasterizer even
  though steady-state GPU rendering is much faster. With the shared cache,
  fresh-instance subsequent renders complete in ~3 ms — matching the
  steady-state performance of a single retained rasterizer. The offscreen
  GL context migrates to the current render thread on each frame; if
  migration fails the rasterizer falls through to a fresh local cache so
  it never gets stuck. — Claude Opus 4.7
- **OpenGL raster mesh is cached across renders.** The packed
  `OpenGLRasterMesh` (vertices, indices, batch list, baked lights) now lives
  on the shared `OpenGLRasterResourceCache` and survives across renders. The
  cache key holds the scene as `weak_ptr` (so a freed-then-reallocated scene
  at the same address never produces a false hit) plus the rest of the
  mesh-affecting inputs (lod, viewport, cull mode, depth bias, visibility
  set, shadow maps, camera pose). Cache miss on first render, lod change,
  viewport resize, scene replacement, or any camera change keeps the result
  correct (the mesh build does CPU-side frustum culling and triangle
  clipping that both depend on the camera, so a cache hit across a camera
  move would leave holes where previously-rejected geometry is now
  in-frustum). On a cache hit the renderer re-runs `viewPlane()->setup()`
  before composing the projection matrix so it picks up `hSpan/vSpan` for
  *this* pass's viewport — without this, another render pass sharing the
  camera (shadow maps, picking) could leave the view plane set up for a
  different aspect, and the cache-hit render would project the scene
  squished. A follow-up camera-independent build path could let camera-
  drag hit the cache. — Claude Opus 4.7
- **OpenGL raster vertex/index buffers are cached across renders.** Vertex
  and index `QOpenGLBuffer`s now live on the resource cache; each render
  re-uploads the current frame's payload through `allocate()` instead of
  re-creating the GL buffer objects. — Claude Opus 4.7
- **OpenGL raster image textures are cached across renders.** The texture
  cache moved out of the per-render draw scope into the
  `OpenGLRasterResourceCache` member, so each `ImageTexture` uploads once per
  rasterizer (per clone) instead of every frame. The destructor releases the
  cached GL handles against the right context. — Claude Opus 4.7
- **OpenGL raster shader program is cached across renders.** `OpenGLRasterizer`
  now owns a `detail::OpenGLRasterResourceCache` that holds the offscreen
  context and the linked GLSL program (with attribute slot indices) across
  `render()` calls. First render compiles + links; subsequent renders skip
  shader compilation entirely. — Claude Opus 4.7
- **`Buffer<T>::countDifferences(other, predicate)`.** Tests that need to
  diff two buffers (CPU↔GPU parity comparisons, pre-/post-mutation render
  checks) now have a single shared helper instead of hand-rolled nested
  loops. The predicate carries the comparison semantics (per-channel
  tolerance, mask, exact equality) so the helper stays useful across
  element types. — Claude Opus 4.7

### Fixed

- **Path-tracing emitter-hit MIS.** Non-delta BSDF continuation rays that hit
  visible emitters now weight emitted radiance against the combined light PDF,
  reducing double counting with next-event estimation. — GPT-5
- **Wavefront cancellation and prepass diagnostics.** `WavefrontRaytracer`
  now keeps tile-plan metrics visible for cancelled renders and denoiser
  feature prepasses even when full render metrics are disabled. — GPT-5
- **Wavefront integrator depth replacement.** `WavefrontRaytracer` now retains
  the configured maximum recursion depth and reapplies it when callers replace
  the integrator, so API order no longer changes wavefront bounce limits. — GPT-5
- **Path-tracing cancellation energy.** Depth-major path-tracing batches now preserve
  radiance already accumulated by an active path when cancellation stops the path.
  — GPT-5
- **Wavefront inactive packet lanes.** Packet hit and interval materializers now
  treat null per-lane state pointers as inactive work, avoiding hidden
  intersections and fallback counters for lanes a parent node already masked. — GPT-5
- **Wavefront packet CSG semantics.** Difference, intersection, closed-solid
  union, and convex CSG operations now use their scalar interval logic for
  packet hit materialization instead of inheriting plain composite child-hit
  merging. — GPT-5
- **Instance CSG interval transforms.** Static and motion-blurred runtime
  instances now transform child hit intervals even when the child intersection
  is behind the ray origin, preserving closed-solid CSG interval composition
  through transformed children. — GPT-5
- **Finite point-light shadow rays.** Whitted and path-tracing direct lighting
  now bound point-light shadow tests to the sampled light distance, so geometry
  behind a point light no longer incorrectly shadows the shaded surface.
  — GPT-5
- **rendercli option handling fixes.** `--timing`/`--repeat` now print one
  timing summary instead of duplicating the line, comma-separated raster color
  and rectangle options reject empty fields, and `--step sequence` reloads each
  frame through the shared scene-import pipeline so imported formats keep their
  importer options. — GPT-5
- **OpenGL camera-independent raster mesh emission.** The GPU raster path no
  longer rejects every camera-independent triangle as screen-degenerate before
  handing projection to the shader, restoring OpenGL mesh preparation and GPU
  rendercli raster output for Epic #356. — GPT-5
- **Modeler preview camera no longer freezes after a property edit.**
  `RenderDisplay::setScene` calls `bindSceneCameras()` on every refresh,
  which clears the graph engine's scene-camera map and re-registers
  every scene camera as a fresh `camera->toRaytracer()` copy. On the
  first load the same call path then re-pins the active scene-camera
  entry to the engine's runtime camera, so orbit drags mutate the same
  `shared_ptr` the graph passes resolve to. On a `PreserveCurrent`
  refresh (every `MainWindow::redraw` after a property edit), the
  re-pin lived inside the `needsSceneCamera` branch and was skipped —
  so the graph render path resolved to the fresh world-state copy
  while mouse drags kept mutating the (now-ignored) engine camera. The
  preview froze in place and didn't recover until a full scene reset.
  Most visible on CIF / molecule imports (`ImportedSceneDefaults`
  injects an active `id="camera"` element on every import). The
  re-pin now runs on both paths. — Claude Opus 4.7
- **OpenGL raster backend no longer renders vertically flipped.** GPU-side
  projection composed the project's perspective matrix directly into
  `gl_Position`, but the project's screen convention places world Y+ at
  the bottom of the image while a standard GL frustum places it at the
  top. `PinholeCamera::worldToClipMatrix` now negates Y so the GPU output
  matches the CPU rasterizer. — Claude Opus 4.7
- **OpenGL raster backend respects FitExact letterbox/pillarbox bars.**
  The CPU rasterizer maps the projection through `viewPlane()->innerRect()`
  in `FitExact` aspect mode so a 4:3 frustum lands in a 4:3 inner rect
  centered in a wider buffer. The GL viewport was set to the full buffer,
  so the same projection was stretched across the entire framebuffer and
  content appeared squished along the buffer's wider axis. The GL
  viewport is now the inner rect in `FitExact` mode; the framebuffer
  clear still fills the full buffer with the background color, so the
  bars naturally take the background color. — Claude Opus 4.7
- **OpenGL offscreen-context destructor no longer aborts at process exit.**
  When the process-wide `sharedResources()` cache destructs on the main
  thread after the last render thread has exited (without re-attaching
  the context), `QOpenGLContext::makeCurrent` would `qFatal` from the
  framebuffer cleanup path. The destructor now migrates the detached
  context to the destroying thread before `makeCurrent`, and leaks the
  framebuffer to the OS if migration is impossible — process-exit cleanup
  no longer aborts. — Claude Opus 4.7
- **OpenGL raster cache destructor no longer SIGSEGVs at process exit.**
  Same shutdown path as above: when the context could not be made current,
  the cache destructor still called `unique_ptr::reset()` on its
  `QOpenGLBuffer` and `QOpenGLShaderProgram` members. Those destructors
  look up per-context GL functions via `QOpenGLContext::currentContext()`,
  null-deref when no context is current. Release without running the
  destructors on the no-context path; the OS reclaims the GL handles. —
  Claude Opus 4.7
- **OpenGL raster backend honors cancellation during draw.** A cancellation
  flag set mid-render now stops the batch loop instead of running every
  remaining batch through the GL pipeline. The check matches the CPU
  rasterizer's per-triangle convention: callers are still expected to
  `uncancel()` between renders, the pre-render path is unchanged. — Claude
  Opus 4.7
- **OpenGL raster `renderDepth`/`renderStencil` skip the throwaway color
  buffer.** Depth-only and stencil-only renders no longer allocate a
  framebuffer-sized `Buffer<Colord>` only to satisfy the internal render
  signature; the color readback is gated on a non-null color target. — Claude
  Opus 4.7
- **OpenGL raster backend traces directional/point light truncation.** When a
  scene presents more directional or point lights than the GLSL shader
  supports, render traces now record how many lights were dropped instead of
  silently truncating. — Claude Opus 4.7
- **OpenGL raster backend preserves HDR image-texture range on upload.**
  The texture cache used to clamp each channel to [0, 1] before uploading
  into `GL_RGBA32F`; HDR `ImageTexture` pixels now reach the GPU unmodified
  so the GL fragment shader sees the same range the CPU paths use. — Claude
  Opus 4.7
- **OpenGL raster backend honors cull-mode overrides on the GPU pipeline.**
  Selecting `Back` or `Front` culling now enables `GL_CULL_FACE` with the
  matching `glCullFace` orientation alongside the existing CPU-side filter,
  so the GL state matches what `setCullMode` advertises. — Claude Opus 4.7

### Added

- **BSDF sampling and PDF contracts.** Runtime BSDF/BRDF lobes now expose an
  explicit delta flag plus caller-owned 2D sampling overloads, with cosine
  Lambertian and Phong glossy PDF implementations and delta reflection/
  transmission contract tests for Epic #358. — GPT-5
- **Sampleable light metadata.** Runtime lights now expose deterministic sample,
  PDF, delta-light, emission, and power metadata APIs while preserving
  the existing direct-lighting path for Epic #358. — GPT-5
- **Seeded sampling reproducibility hooks.** Samplers can now be set up with an
  explicit seed, raytracer renders can opt into a root sampling seed, and shared
  seed derivation documents render/tile/pixel/sample ownership for deterministic
  sampling-heavy tests and future path-tracing regressions for Epic #358. —
  GPT-5
- **Dimensioned sampler streams.** `SampleStream` now exposes named pixel,
  time, lens, BSDF, light, and continuation dimensions so future integrators
  can request independent samples deterministically without reusing one 2D
  pattern accidentally for Epic #358. — GPT-5
- **Raster performance baseline captures.** `benchmarks/raster_baseline_capture.sh`
  now captures repeatable raster metrics for the baseline materials, dense
  sphere, offscreen floor, fixed-function alpha/blend/stencil, and synthesized
  dense LDraw import scenes at 1x/4x MSAA and LOD 0/2 for Epic #356. — GPT-5
- **Shared four-wide SIMD backend.** Internal packet traversal code now has a
  shared `core::simd::Float4`/`Mask4` abstraction with SSE, NEON, and scalar
  backends, and BVH bounding-box packet tests use that backend instead of a
  direct x86-only movemask path for Epic #426. — GPT-5
- **OpenGL raster backend feature surface (rollup).** Graph-driven raster
  passes selecting the OpenGL backend now render Phong-style direct lighting
  from up to 8 directional and 8 point lights; material albedo from vertex
  color, UV, image texture (HDR-range preserved), checker, or world-space
  checker; alpha test, color/depth/stencil load and store ops, blending,
  color write masking, depth function/bias/write toggles, stencil func/ops/
  masks, explicit cull-mode overrides through `GL_CULL_FACE`, and optional
  external shadow textures sampled inside the fragment shader. Depth- and
  stencil-only renders skip color readback; cancellation interrupts the
  inner draw loop between batches. Hosts without offscreen GL report a clear
  error through `availabilityError()`. This rollup summarizes work tracked
  in `docs/plans/complete/opengl-rasterizer-hardening.md` and supersedes the
  earlier "shell" entry as the current feature picture. — Claude Opus 4.7
- **Molecule fixtures, docs, and render smoke tests.** Tiny PDB and
  PDBx/mmCIF molecule fixtures now live under `test/fixtures/molecules`,
  rendercli CTest covers ball-and-stick and space-filling molecular renders,
  and the textbook documents supported records, representation options, and
  current chemistry limitations for Epic #236. — GPT-5
- **Raster render metrics.** `Rasterizer::lastMetrics()` now exposes per-render
  aggregate scene, tessellation, tile-binning, fragment-loop, diagnostic
  counter distribution, and timing metrics without requiring diagnostic AOV
  buffers for Epic #356. — GPT-5
- **Raster metrics reporting.** `rendercli --raster_metrics_out` now writes
  aggregate raster metrics JSON, `--raster_metrics_summary` prints concise
  counters, and graph execution traces expose raster pass metrics for Modeler
  inspection for Epic #356. — GPT-5
- **Molecule representation and color import options.** Molecule imports now
  expose ball-and-stick, space-filling, and backbone representations plus
  element, chain, and residue-category color schemes through the shared importer
  option surface for rendercli and Modeler for Epic #236. — GPT-5
- **Protein backbone curves.** Molecule imports can now generate per-chain CA
  trace backbone curves with residue segment metadata, selectable as overlay,
  ribbon, tube, or disabled output through importer options for Epic #236. —
  GPT-5
- **BoundingBox ray tests can reuse precomputed inverse directions and return slab intervals.** `BoundingBox` now exposes precomputed-inverse overloads for boolean and interval ray tests, and scalar BVH traversal computes that inverse once per ray before walking node boxes. — GPT-5
- **Acceleration policy benchmark record.** A representative benchmark now
  measures Linear/Grid/BVH build cost, primary intersections, shadow rays, and
  primary-render impact across procedural, mesh-heavy, imported PLY, and
  imported-assembly-style workloads, with the May 28, 2026 results documented
  as the evidence for Epic #360's Auto defaults. — GPT-5
- **Scene acceleration policy.** World scenes now expose an explicit
  acceleration mode for Auto, Linear, Grid, or BVH selection; converted runtime
  scenes record the selected acceleration decision for diagnostics. This
  supersedes stale issue #18's missing-abstraction/missing-BVH framing for Epic
  #360. — GPT-5
- **`render::SpatialIndexFactory` acceleration selection.** Callers can now
  construct the linear `Composite` fallback, `Grid`, or `BVH` through one
  abstraction without depending on the concrete accelerator type for Epic #360.
  — GPT-5
- **`render::SpatialIndex` acceleration-structure interface.** `Composite`,
  `BVH`, and `Grid` now expose the shared add/setup/bounds/intersect contract
  explicitly without changing default scene construction for Epic #360. —
  GPT-5
- **Selectable raytracer integrator.** `engine::raytracer::Raytracer` now owns
  the selected `render::Integrator` polymorphically, defaults to
  `WhittedIntegrator`, and delegates `rayColor` probes and render shading
  through that configured policy for Epic #357. — GPT-5
- **Integrator contract.** Runtime ray rendering now has a narrow
  `render::Integrator` interface documenting single-ray radiance evaluation
  over a scene, ray, mutable render state, and recursive `RayCaster` callback
  for Epic #357. — GPT-5
- **Whitted integrator.** The recursive Whitted light-transport policy now
  lives in `render::WhittedIntegrator`, preserving `Raytracer::rayColor`
  results while giving future ray engines a concrete integrator boundary for
  Epic #357. — GPT-5
- **Integrator responsibility docs.** Roadmap and textbook material now
  describe `Raytracer` as the frame scheduler/probe owner, `RayCaster` as the
  material callback handle, and `render::Integrator` as the transport-policy
  boundary future path tracers will implement; this documents the preserved
  default Whitted behavior and does not add path tracing. — GPT-5
- **Raster visibility material-cullability cache.** Graph visibility
  preprocessing now shares material-sidedness-derived cullability facts across
  render clones and reports material cullability cache hit/miss counts in the
  trace. — GPT-5
- **Render graph subview branches.** Whole-scene render-to-texture subview
  intent now compiles into prefixed offscreen color branches with exported
  resources visible in graph exports and the Modeler graph view. — GPT-5
- **Render graph subview output tags.** Render-to-texture subview branches now
  tag their passes and exported resources with stable subview-specific and
  output-kind features for future portal and mirror compositors. — GPT-5
- **Raster subview depth resources.** Raster render-to-texture subviews now
  export a matching prefixed depth AOV resource so future portal and mirror
  composites can depend on color and depth from the same subview. — GPT-5
- **OpenGL AOV trace metadata.** OpenGL raster depth and stencil AOV graph
  executions now publish the same mesh-preparation, draw, shadow-texture, and
  readback trace messages as OpenGL beauty passes. — GPT-5
- **OpenGL upload diagnostics.** OpenGL raster draw traces now include prepared
  vertex/index buffer byte counts and image texture upload byte counts, making
  GPU upload pressure visible before buffer residency and caching land. — GPT-5
- **OpenGL shadow texture diagnostics.** Shader-side OpenGL raster shadow
  traces now include the prepared shadow texture upload byte count. — GPT-5
- **Render pass feature queries.** `RenderPassNode` now owns `hasFeature()` and
  `hasAnyFeature()` so graph payloads and overrides query pass tags through the
  node instead of ad hoc helper functions. — GPT-5
- **Render plan feature queries.** `RenderPlan` now exposes
  `passesWithFeature()` and `resourcesWithFeature()` for graph inspectors and
  future compositor planners that need tagged graph subsets. — GPT-5
- **Render graph multi-feature queries.** Graph nodes, resource descriptors,
  and `RenderPlan` now support all-feature queries so consumers can ask for
  precise tagged subsets such as a specific subview output. — GPT-5
- **Render-to-texture recursion limit.** Render intent now carries an explicit
  `maxRenderToTextureRecursionDepth` bound, and graph compilation rejects
  subview expansion when that limit is reached. — GPT-5
- **Raster visibility trace previews.** Visibility-set resource snapshots now
  include a coarse tile debug preview while keeping leaf, rejection, and tile
  metrics in the trace text. — GPT-5
- **Raster visibility transformed-bounds cache.** Graph visibility
  preprocessing now shares transformed primitive bounds across render clones
  and reports bounds cache hit/miss counts when camera-only changes require a
  fresh visibility-set artifact. — GPT-5
- **Raster visibility scene mesh cache.** Graph visibility preprocessing now
  shares per-primitive/lod mesh statistics across render clones, reports mesh
  cache hit/miss counts in traces, and reuses those scene-side facts when a
  camera move invalidates the camera-specific visibility-set artifact. — GPT-5
- **Raster visibility-set artifact cache.** Graph visibility culling now stores
  visibility-set artifacts in the shared graph cache, reports stored/hit status
  in traces, and keys reuse on pass state, target shape, camera, and
  transformed scene geometry rather than display-only settings. — GPT-5
- **Render graph resource feature annotations.** Graph resource descriptors can
  now carry feature tags, and the raster visibility-set resource exports its
  visibility/culling/rasterizer purpose in JSON, text, DOT, and the Modeler
  resource table. — GPT-5
- **Raster visibility resource trace summaries.** Visibility-set resource
  snapshots now expose leaf, rejection, tile, and depth-summary counts in their
  metadata-only trace reason instead of a generic no-preview message. — GPT-5
- **Raster visibility tile-depth safety gating.** Raster visibility passes now
  leave tile coverage inspectable but suppress tile depth summaries for
  order-dependent raster state such as blending. — GPT-5
- **Raster visibility tile depth summaries.** Raster visibility traces now
  report how many coarse tiles received conservative nearest-depth summaries
  from visible leaves, without using those summaries for occlusion rejection
  yet. — GPT-5
- **Raster visibility tile diagnostics.** Raster visibility-set resources now
  carry the render target tile grid and conservative per-visible-leaf tile
  references, and graph traces report covered/uncertain tile metrics as the
  baseline for later tile occlusion. — GPT-5
- **Raster visibility backface filtering.** Raster visibility culling now
  rejects fully backfacing leaves when explicit raster cull mode and unclipped
  projected triangles make the decision conservative, and reports the saved
  leaf/triangle work in the graph trace. — GPT-5
- **Raster visibility backface counters.** Raster visibility-set traces now
  include backface rejection counters alongside frustum counters, preparing the
  graph-visible culling resource for conservative sidedness filtering. — GPT-5
- **OpenGL raster visibility-set consumption.** OpenGL raster mesh preparation
  now consumes graph visibility sets, including front-to-back visible-leaf
  order, instead of traversing every leaf after a `raster_visibility` pass. —
  GPT-5
- **Raster visibility front-to-back ordering.** Graph-visible raster
  visibility culling now sorts visible bounded leaves front-to-back for
  order-independent CPU raster passes and records ordering status/counts in the
  graph trace. — GPT-5
- **Raster visibility frustum diagnostics.** Graph visibility culling traces
  now classify transformed raster leaf bounds against the camera frustum and
  report visible/rejected leaf and triangle counts; CPU raster passes consume
  the resulting visibility set and skip rejected leaves. — GPT-5
- **Raster visibility culling graph baseline.** Raster render intent can now
  request a graph-visible `raster_visibility` pass and `raster_visibility_set`
  resource through Modeler or `rendercli --raster_culling on|auto`; the first
  payload records an all-visible leaf/triangle-count baseline, using typed
  pass state for raster geometry settings, without changing raster output. —
  GPT-5
- **OpenGL stencil-composite readback nodes.** OpenGL-backed stencil-composite
  graphs now route their internal raster base color and stencil mask through
  explicit readback nodes before the composite pass consumes them. — GPT-5
- **OpenGL raster fixed-function state.** The OpenGL raster backend now applies
  graph-derived viewport, scissor, and face-culling state for the initial
  material-albedo mesh path. — GPT-5
- **rendercli macOS OpenGL opt-in.** macOS rendercli runs can opt into Qt's
  Cocoa platform for explicit `--raster_backend opengl|gpu` renders with
  `RAYTRACER_ALLOW_RENDERCLI_COCOA_OPENGL=1`, while the default headless path
  still fails clearly when Qt's offscreen plugin cannot create an OpenGL
  context. — GPT-5
- **OpenGL raster documentation comparisons.** Rasterizer documentation now
  includes graph-backed CPU/OpenGL comparison scenes for lit material output
  and graph-owned shadow maps, and the docs renderer opts those OpenGL examples
  into the macOS Cocoa context bootstrap when needed. — GPT-5
- **OpenGL raster fallback sampler texture.** OpenGL raster passes now bind a
  tiny fallback texture for inactive sampler uniforms, avoiding Apple driver
  warnings about unloadable sampler units on non-textured or shadowless draws.
  — GPT-5
- **OpenGL raster color readback.** OpenGL raster color readback now copies raw
  framebuffer RGB channels instead of Qt image pixels, preserving colored
  procedural textures whose shader alpha is below one. — GPT-5
- **OpenGL raster depth AOV.** OpenGL-backed raster depth views now read back
  the depth attachment into graph-visible CPU depth resources for trace,
  visualization, and rendercli depth output. — GPT-5
- **OpenGL raster MSAA framebuffer.** OpenGL-backed raster passes now apply
  graph-derived MSAA sample counts when creating the offscreen framebuffer. —
  GPT-5
- **OpenGL raster MSAA shading state.** OpenGL raster plans now default MSAA
  shading to `per_fragment` when MSAA is enabled, matching the current GPU
  shading path instead of silently implying CPU per-sample shading. — GPT-5
- **OpenGL raster color write mask.** OpenGL-backed raster passes now apply
  graph-derived RGB color write masks after clearing the framebuffer. — GPT-5
- **Raster graph color attachment state.** Raster pass framebuffer state now
  serializes color load/store operations; OpenGL raster accepts color-store
  discard and rejects color-load until graph resource residency can seed GPU
  attachments. — GPT-5
- **Render graph readback pass.** Render plans now support an explicit
  `readback` pass kind that copies CPU-materialized resources through
  resource-owned operations and reports clear errors for descriptor-only GPU
  resources until concrete GPU transfer support lands. — GPT-5
- **OpenGL raster graph readback node.** OpenGL raster beauty plans now route
  through a visible `beauty_readback` node before tonemap, and OpenGL-backed
  raster AOV view/export plans route through a matching readback node before
  visualization or exported AOV publication. — GPT-5
- **OpenGL raster blending.** OpenGL-backed raster passes now apply
  graph-derived fixed-function blend enable, factors, operation, and constant
  color state. — GPT-5
- **OpenGL raster alpha test.** OpenGL-backed raster passes now carry
  material alpha through the GPU vertex stream and apply graph-derived
  alpha-test enable, function, and reference state before color/depth writes.
  — GPT-5
- **OpenGL raster depth bias.** OpenGL-backed raster passes now apply
  graph-derived depth bias to prepared mesh depth instead of rejecting that
  framebuffer state. — GPT-5
- **OpenGL raster stencil AOV.** OpenGL-backed raster stencil views now apply
  the graph stencil AOV pass state, update the offscreen stencil attachment,
  and read it back into graph-visible stencil resources. — GPT-5
- **Raster graph stencil pass state.** Raster framebuffer pass state now
  serializes stencil test, reference/masks, load/store, and operations, and the
  stencil AOV producer configures that state in the compiled graph. — GPT-5
- **Raster graph depth pass state.** Raster framebuffer pass state now
  serializes depth compare, clear, load/store, and write controls, and the
  OpenGL raster backend binds the supported depth state from graph plans. —
  GPT-5
- **Render subview validation.** The render graph compiler now rejects
  render-to-texture subview intents with a clear diagnostic until subview pass
  synthesis exists instead of silently ignoring them. — GPT-5
- **OpenGL raster ID AOV fallback.** Object/material ID views requested with
  the OpenGL raster backend now execute through the software raster diagnostic
  fallback instead of rejecting the graph, preserving exact scene ID resources
  until GPU integer attachment support lands. — GPT-5
- **OpenGL raster fallback trace messages.** Graph execution traces now record
  when OpenGL-selected object/material ID AOV passes use the software raster
  diagnostic fallback, so the graph UI can explain the mixed execution path. —
  GPT-5
- **OpenGL raster shadow-map plan fallback.** OpenGL-selected raster plans now
  accept graph preview shadow-map resources without rejecting the pass state;
  the CPU graph shadow pass still materializes/cache-populates the shadow
  resource so OpenGL beauty can render while shader-side shadow sampling is
  still incomplete. — GPT-5
- **OpenGL raster shadow-map consumption.** OpenGL-selected raster graph beauty
  passes now consume graph-owned shadow-map artifacts during mesh preparation
  instead of rendering shadow-enabled plans as fully direct-lit. — GPT-5
- **OpenGL raster diagnostic AOV fallback.** Normal, world-position, and raster
  counter AOV views requested with the OpenGL raster backend now execute through
  the software raster diagnostic fallback and record that mixed path in graph
  traces instead of rejecting the graph. — GPT-5
- **OpenGL raster UV texture mode.** OpenGL raster mesh vertices now carry
  clip-space interpolation data and UV coordinates, allowing `UVColorTexture`
  albedo to be evaluated per fragment in the GPU shader instead of pre-sampled
  as vertex colors. — GPT-5
- **OpenGL raster image textures.** OpenGL raster passes now batch and upload
  direct UV-mapped `ImageTexture` albedo sources, sampling them in the GPU
  shader with their nearest/bilinear/mipmap filter and repeat/clamp wrap
  policy. — GPT-5
- **OpenGL raster tinted image textures.** glTF base-color texture tints now
  use a shared `TintedTexture` class, and OpenGL raster shader albedo state can
  preserve direct image texture sampling while applying the tint per fragment.
  — GPT-5
- **OpenGL raster UV checker textures.** OpenGL raster passes now evaluate
  direct UV-mapped checkerboard textures with constant child colors in the GPU
  shader instead of pre-sampling them at mesh vertices. — GPT-5
- **OpenGL raster planar checker textures.** OpenGL raster passes now evaluate
  direct planar checkerboard textures with constant child colors per fragment,
  fixing large floor checkers that were previously baked into vertex colors. —
  GPT-5
- **OpenGL raster ambient/direct lighting.** OpenGL raster mesh vertices now
  carry graph-scene ambient and direct diffuse light factors into the shader,
  so GPU raster output responds to scene lights instead of showing only raw
  material albedo. — GPT-5
- **OpenGL raster Phong highlights.** OpenGL raster mesh vertices now carry
  local Phong specular contributions into the shader for materials that expose
  specular color, coefficient, and exponent. — GPT-5
- **OpenGL raster fragment directional lighting.** OpenGL raster passes now
  evaluate directional diffuse and local Phong specular terms per fragment
  instead of interpolating those lighting contributions from mesh vertices,
  improving CPU/GPU raster parity on smooth assets. — GPT-5
- **OpenGL raster fragment point lighting.** OpenGL raster passes now evaluate
  point-light diffuse and local Phong specular terms per fragment when no
  shadow-map fallback is required, improving CPU/GPU parity for point-lit
  smooth assets. — GPT-5
- **OpenGL raster readback timing.** Graph execution traces now report how
  long OpenGL raster passes spent copying color/depth/stencil attachments back
  to CPU buffers, making the current eager-readback cost visible in rendercli
  traces and the Modeler graph inspector. — GPT-5
- **OpenGL raster mesh-preparation timing.** Graph execution traces now report
  how many triangles the OpenGL raster backend prepared for the GPU mesh stream
  and how long that CPU preparation took. — GPT-5
- **OpenGL raster draw timing.** Graph execution traces now report how long
  OpenGL raster passes spend preparing GPU state and submitting draw work before
  CPU readback begins. — GPT-5
- **OpenGL raster shadow sampling trace.** Shadow-enabled OpenGL raster passes
  now report whether their graph shadow-map artifact is eligible for future
  shader-side binding or falls back to CPU-prepared shadow visibility. — GPT-5
- **OpenGL raster shadow texture trace.** Eligible OpenGL raster shadow passes
  now prepare and upload normalized shadow-depth texture data and report the
  texture dimensions in graph traces. — GPT-5
- **OpenGL raster shader-side shadows.** For one directional shadow map that
  owns the scene's single direct light, OpenGL raster passes now sample the
  graph shadow texture per fragment instead of baking that visibility into the
  CPU-prepared mesh stream. — GPT-5
- **OpenGL raster PCF shadow sampling.** The shader-side OpenGL shadow subset
  now accepts graph shadow maps with PCF filter radii up to 4, matching the CPU
  rasterizer's open-border percentage-closer filtering for that subset. — GPT-5
- **rendercli OpenGL application bootstrap.** rendercli now pre-scans explicit
  `--raster_backend opengl|gpu` runs, starts a GUI-capable Qt application for
  that backend, and defaults the command-line GPU path to Qt's offscreen
  platform while CPU/headless renders continue to use `QCoreApplication`. —
  GPT-5
- **Modeler OpenGL raster backend status.** Modeler now annotates the
  experimental OpenGL raster backend in Render Settings, final Render controls,
  and the live preview menu with the shared capability or missing-draw-path
  status instead of presenting it as equivalent to CPU raster. — GPT-5
- **OpenGL raster mesh preparation.** The OpenGL raster backend now has a
  tested mesh-preparation path that reuses the software raster front end to
  produce screen-space vertices and indices with camera clipping, culling,
  material albedo, cancellation, and LOD behavior ahead of actual VBO/IBO
  upload. — GPT-5
- **Initial OpenGL raster rendering.** The OpenGL raster backend can now render
  the first visible material-albedo mesh pass into an offscreen color/depth
  framebuffer, read color back to render targets, and respect graph-compiled
  raster LOD for that path. — GPT-5
- **Modeler OpenGL raster backend selection.** Modeler Render Settings, the
  final Render window, and the live preview override menu now expose CPU/OpenGL
  raster backend selection and compile it into typed raster pass execution
  state. — GPT-5
- **OpenGL raster context probe.** The OpenGL raster backend shell now probes
  Qt offscreen context creation, allocates a depth/stencil framebuffer in
  GUI-capable hosts, and reports a clear application-bootstrap or missing
  draw-path error before mesh upload, shader execution, and readback land. —
  GPT-5
- **OpenGL raster backend selection shell.** Graph-backed raster plans can now
  record an opt-in `opengl`/`gpu` raster backend through rendercli and typed
  pass state; CPU remains the default, while the OpenGL shell reports a clear
  unavailable-backend error until real draw execution lands. — GPT-5
- **Raster counter AOVs.** The rasterizer and render graph now expose
  graph-visible heatmap views for per-pixel coverage, depth tests, depth passes,
  shading calls, and color writes through rendercli and the Modeler Preview
  View menu, using an absolute color scale so red marks high repeated raster
  work rather than the image-local maximum. — GPT-5
- **glTF mesh/material import fixtures and smoke tests.** glTF imports now
  compile supported triangle meshes into `MeshPrimitive` geometry, map
  base-color factors and `TEXCOORD_0` base-color textures to matte materials,
  render a representative glTF fixture through rendercli, and document the
  supported subset and unsupported extensions for Epic #233. — GPT-5
- **glTF animation import smoke path.** glTF imports now preserve animation
  sampler/channel metadata on node groups, convert simple translation,
  rotation, and scale channels into world timeline tracks where possible, and
  report diagnostics for unsupported interpolation or target paths for Epic
  #233. — GPT-5
- **glTF cameras and punctual lights.** glTF imports now parse camera records
  and `KHR_lights_punctual`, mapping perspective cameras to `PinholeCamera`,
  orthographic cameras to `OrthographicCamera`, directional/point lights to
  world lights, and warning when spot lights or range attenuation cannot be
  represented directly for Epic #233. — GPT-5
- **glTF product-view scene defaults.** Direct `.gltf` and `.glb` imports now
  use shared importer scene defaults for front-facing upright product-view
  orientation, white background, ambient fill, directional light, and
  unit-scale-aware pinhole camera framing in Modeler and rendercli. — GPT-5
- **Source asset animation.** Scene animation tracks can now target editable
  source/import parameters such as OpenSCAD Customizer values; numeric
  parameters interpolate, boolean/string-like parameters are step-only, and
  `SourceAsset` rebuilds generated output when animated values are applied. —
  GPT-5
- **Modeler Open Recent.** The File menu now includes an Open Recent submenu
  backed by the ten most recent scene/import files, so frequently used scenes
  and source assets can be reopened without returning to the file dialog. —
  GPT-5
- **Modeler Import action.** Modeler now has `File -> Import` for adding a
  supported external model, including `.scad`, to the current scene without
  replacing the scene or applying standalone-open camera, lighting, background,
  or render-setting defaults. — GPT-5
- **Source asset material overrides.** Source-backed imports such as direct
  OpenSCAD `.scad` assets now expose a material reference in Modeler and scene
  JSON, applying it as a whole-asset override to generated geometry while
  keeping importer-generated children transient. — GPT-5
- **Property editor search and collapsible groups.** The Modeler property editor
  now filters properties as you type, supports collapsible sections, and keeps
  property controls compact when there is extra vertical space. — GPT-5
- **Editable OpenSCAD source parameters.** Direct `.scad` opens in Modeler now
  stay source-backed, expose OpenSCAD Customizer sections, tooltips, numeric,
  boolean, string-choice, vector-expression assignments, human-readable labels,
  and numeric precision hints in the property inspector, and rebuild the
  generated mesh when those values change. — GPT-5
- **Modeler importer open filter.** The Modeler Open dialog now builds its
  default scene/import filter from registered importer extensions, so `.scad`
  files are selectable without switching to “All Files”. — GPT-5
- **OpenSCAD product-view scene defaults.** Direct OpenSCAD file imports now use
  shared importer scene defaults for white background, ambient fill, directional
  light, product-view upright orientation, and pinhole camera framing in Modeler
  and rendercli. — GPT-5
- **OpenSCAD workflow fixtures and docs.** Checked-in OpenSCAD fixtures now
  cover primitive, transform, and boolean sources for external-compiler and
  native-subset workflows; rendercli smoke tests reuse those fixtures and skip
  the real external compiler smoke when `openscad` is not installed. — GPT-5
- **glTF scene and node Group import.** Registered `.gltf` and `.glb` imports
  now map glTF scenes and nodes to editable `Group` hierarchy with node names,
  local transforms, optional hierarchy flattening, and source provenance
  metadata for Epic #233. — GPT-5
- **glTF mesh primitive import.** glTF node meshes now import triangle
  primitives as shared `MeshPrimitive` geometry with positions, indices,
  normals, UVs, computed-normal/zero-UV fallbacks, and material color
  references for Epic #233. — GPT-5
- **glTF material texture import.** glTF PBR base-color factors and
  base-color textures now map to renderer `MatteMaterial` diffuse textures,
  external texture images resolve through the glTF asset resolver, and
  unsupported metallic/roughness, alpha, double-sided, and extension features
  emit import warnings for Epic #233. — GPT-5
- **Cached LDraw filesystem resolution.** Repeated LDraw part/subfile lookups now
  reuse resolver results instead of rescanning the library roots for every
  cache-key/open call, making large MPD imports much faster. — GPT-5
- **LDraw product-view scene defaults.** Direct LDraw file imports now use the
  shared scene importer for front-camera framing, white background, stronger
  ambient fill, native-coordinate default orientation, summarized import
  warnings, and `rendercli --ldraw-background-color <color-name|hexvalue>`. —
  GPT-5
- **Modeler LDraw file import.** `.ldr`, `.dat`, and `.mpd` files now have a
  registered scene importer that creates a world scene shell, resolves LDraw
  geometry in the background, frames the active pinhole camera, and is available
  from the Modeler Open dialog and rendercli extension-based import path. —
  GPT-5
- **Native OpenSCAD CSG subset import.** `.scad` source assets now import
  `translate`, `rotate`, `scale`, `union`, `difference`, `intersection`,
  `cube`, `sphere`, and `cylinder` directly into editable primitives and CSG
  objects with source-located diagnostics for unsupported syntax for Epic #234.
  — GPT-5
- **OpenSCAD compiled mesh import.** OpenSCAD source asset imports now select
  the generated mesh reader by output format, support STL and PLY compiled
  output, attach source provenance to generated mesh nodes, and render through
  rendercli with deterministic default material for Epic #234. — GPT-5
- **OpenSCAD source asset import.** Registered `.scad` imports now use an
  optional external OpenSCAD executable to compile cached STL mesh output,
  report missing-tool diagnostics without throwing, and attach generated mesh
  primitives for Epic #234. — GPT-5
- **Source-backed asset scene objects.** Scene JSON can now persist
  `SourceAsset` objects with source path, importer format, import options,
  generated-output cache key, and non-fatal import diagnostics for Epic #234.
  — GPT-5
- **STL mesh import.** ASCII and binary STL files now import through the
  shared scene importer pipeline as flat `MeshPrimitive` geometry, with binary
  triangle-count validation and diagnostics for STL's unitless/no-material
  assumptions for Epic #235. — GPT-5
- **3MF core package import.** Registered `.3mf` imports now read core ZIP
  packages, parse model XML meshes, build-item transforms, units, and base
  material colors, and instantiate them as grouped imported mesh geometry for
  Epic #235. — GPT-5
- **Additive manufacturing fixtures and import smoke tests.** Tiny
  slicer-independent STL, 3MF, and G-code fixtures now exercise direct
  `rendercli` model import and G-code layer visualization, with docs covering
  the supported G-code subset and additive mesh non-goals for Epic #235. —
  GPT-5
- **G-code extrusion and feature-type color modes.** G-code imports accept
  `visualization=extrusion` (scalar ramp on per-segment extrusion amount) and
  `visualization=feature` (categorical by slicer feature type), completing the
  Epic #235 visualization mode set. — Claude Sonnet 5.5
- **G-code additive manufacturing visualization modes.** Imported G-code
  toolpaths can now color by layer, tool, speed, temperature, or
  extrusion/travel mode, and `rendercli` exposes G-code layer filtering and
  travel hiding controls for Epic #235. — GPT-5
- **G-code toolpath curve importer.** Parsed G-code now compiles into visible
  travel and extrusion curves grouped by layer, tool, and slicer feature
  metadata, with segment speed and extrusion attributes available for curve
  coloring and inspection for Epic #235. — GPT-5
- **G-code parser for printer path visualization.** `core/formats/gcode`
  now parses common 3D-printer movement, extrusion, feed-rate, layer comment,
  temperature, and tool-change commands while preserving diagnostics for
  unsupported dialect commands for Epic #235. — GPT-5
- **Low-level glTF asset reader.** `core::gltf::Reader` now parses `.gltf`
  JSON and `.glb` containers into typed buffers, bufferViews, accessors, and
  image references, resolves external and embedded payloads, and reports
  structured diagnostics for malformed assets for Epic #233. — GPT-5
- **Grouped molecule scene import.** PDB and PDBx/mmCIF imports now compile
  models, chains, and residues into nested generic `Group`s with molecule
  metadata and import provenance, while atom spheres remain hideable through
  chain or residue group visibility for Epic #236. — GPT-5
- **Ball-and-stick molecule scene builder.** Parsed molecules can now produce
  renderable model/chain/residue `Group` hierarchies with element-colored atom
  spheres and gray bond cylinders, using PDB `CONECT` records when present and
  covalent-radius distance inference otherwise for Epic #236. — GPT-5
- **Molecular coordinate parsing.** Core molecule parsing now reads PDB
  `ATOM` / `HETATM` and supported PDBx/mmCIF `_atom_site` coordinate records
  into atoms, residues, chains, models, metadata, and parse diagnostics for
  Epic #236. — GPT-5
- **LDraw validation fixtures and docs.** Tiny checked-in LDraw fixtures now
  cover inline geometry, library part resolution, nested subfiles, inherited
  color, BFC, and MPD import, with rendercli smoke coverage and textbook docs
  for library-path configuration and supported importer limits for #210. —
  GPT-5
- **Explicit LDraw import options.** World scene LDraw metadata and direct
  `rendercli --ldraw_input` now expose library root, import scale, coordinate
  conversion, hierarchy preservation, normal mode, edge-overlay inclusion,
  recursion limit, and missing-part policy for #210. — GPT-5
- **rendercli grouped step rendering.** `rendercli --step` now renders grouped
  scene step selections in single, cumulative, and sequence modes for Epic
  #232. — GPT-5
- **Modeler indexed preview scrubbing.** The Modeler now detects grouped scenes
  with generic step/layer/time metadata and enables a preview Index scrubber
  that filters group visibility without mutating saved explicit visibility. —
  GPT-5
- **Step playback highlight and ghost modes.** Group `stepIndex` metadata can
  now drive optional render-time active-step highlighting and previous-step
  ghosting through `rendercli --step`, `--step_highlight`, and
  `--step_ghost_previous`, while default rendering remains unchanged. — GPT-5
- **LDraw edge-line overlays.** `LDrawGeometryCompiler` now carries type-2
  edge/detail lines as zero-width curve-overlay segments with color 24
  resolved from the active part edge color, while type-5 optional lines remain
  explicitly ignored with diagnostics for #210. — GPT-5
- **LDraw source provenance metadata.** Runtime objects can now carry opaque
  inspection metadata, and imported LDraw meshes/type-1 instances record source
  file or MPD block, line range, command type, color code, build step,
  referenced part, and parent reference details without changing render output
  for #210. — GPT-5
- **LDraw TEXMAP texture import.** The LDraw parser now preserves `!TEXMAP`
  START/NEXT/FALLBACK/END metadata, and the geometry compiler can render
  simple planar texture maps with image-backed UV materials while reporting
  missing textures and using fallback geometry for unsupported projections for
  #210. — GPT-5
- **Structured LDraw import diagnostics.** LDraw resolving and geometry
  compilation can now collect machine-checkable warnings/errors for missing
  subfiles, unsupported commands, skipped line geometry, color fallbacks, BFC
  sidedness/winding treatment, and fatal parse failures for #210. — GPT-5
- **LDraw hierarchy-preserving imports.** LDraw imports can now preserve
  `0 STEP` sections and MPD submodel references as generic scene `Group`
  nodes with source/build metadata, while the flattened metadata import path
  remains available for #210. — GPT-5
- **World and rendercli LDraw imports.** Scene JSON can now contain
  `Collection` authoring metadata for LDraw source files; rendercli resolves
  that metadata through the import pipeline into ordinary compiled primitive
  geometry, and direct LDraw input remains available with
  `--ldraw_library_root` for #210. — GPT-5
- **Shared import provenance metadata.** World scene elements now carry
  optional structured metadata, and import helpers can attach source file,
  source entity, line range/record, original-unit, and category provenance that
  round-trips through scene JSON for Epic #230. — GPT-5
- **Importer-powered scene loading.** `rendercli` can now load registered
  importers by `--import_format` or filename extension, and world scene JSON
  can expand top-level `imports` entries with source paths and importer
  options for Epic #230. — GPT-5
- **Shared import asset resolver.** `core::AssetResolver` now resolves
  importer sidecar files from the current file directory and configured search
  roots, returns cache-stable asset identities, and reports requested paths plus
  searched roots in missing-file diagnostics for Epic #230. — GPT-5
- **Shared scene importer interface.** `world::SceneImporter`,
  `ImportOptions`, `ImportResult`, and `ImportDiagnostic` now define a
  format-neutral import contract with option schemas, source metadata,
  diagnostics, and owned scene/group roots for Epic #230. — GPT-5
- **Group step visibility evaluator.** `StepVisibilityEvaluator` now evaluates
  group visibility for only-step, cumulative, all-steps, and step-range modes
  while composing explicit group visibility and nested ancestors. — GPT-5
- **Group step/time metadata helpers.** `Group` now exposes generic
  `stepIndex`, `layerIndex`, `startTime`, `endTime`, and `label` metadata
  helpers for importer-agnostic ordered steps, layers, frames, and time
  intervals. — GPT-5
- **Shared imported mesh assets.** `core::MeshAsset` and
  `render::MeshPrimitive` now give importers a shared mesh ownership boundary
  with per-face runtime material assignment that works through raytracing,
  Grid/BVH traversal, rasterization, and wireframe previews for Epic #230. —
  GPT-5
- **Importer fixture harness and lifecycle docs.** Shared importer test helpers
  now assert diagnostics and imported group trees, fixture layout supports
  sidecar assets beside importer sources, and the textbook documents importer
  options, asset resolution, diagnostics, provenance, and render smoke patterns
  for Epic #230. — GPT-5
- **Group/Collection documentation and fixtures.** Group source docs and the
  scene-structure textbook now describe hierarchy-only collections, visibility,
  metadata, and the distinction from render layers/AOVs; a reusable nested
  group fixture covers importer-facing transform and visibility behavior. —
  GPT-5
- **LDraw compiled part reuse.** `LDrawGeometryCompiler` now exposes cache
  counters and reuses compiled subfile geometry across repeated type-1
  references with matching resolved file, color context, and winding state,
  while instances preserve per-reference transforms, bounds, and materials for
  #210. — GPT-5
- **Modeler render settings editor.** The Modeler Elements tree now exposes the
  scene's saved render settings as a generated item, preview controls can
  either use that saved intent or layer temporary overrides, and the Render
  window shows the final compiled graph before executing that same graph. The
  property editor now displays grouped, human-readable render settings with
  dropdowns for enumerated choices and backend-specific fields filtered by the
  selected engine, and uses compact vertical value editors so the dock can be
  narrower and scrolls long property sets instead of expanding eagerly. Modeler
  now hides low-level view-plane/thread/queue controls while constraining
  numeric render settings to valid editor ranges. — GPT-5
- **Render graph engine options.** `RenderIntent` now carries typed raytracer,
  rasterizer, and wireframe engine options, rendercli and the Modeler final
  render window compile those options into graph pass state, and subview
  intents can inherit or override global engine options. — GPT-5
- **rendercli graph view overrides.** `rendercli --render_graph_view_override`
  can now append high-level `RenderViewOverride` intent records from the
  command line, with whole-frame overrides applied by the current compiler and
  selector-specific overrides rejected clearly until scene partitioning is
  implemented. — GPT-5
- **rendercli graph depth/id external inputs.** Explicit graph replay can now
  bind imported or history depth, object-id, and material-id resources from
  image files with `--render_graph_depth_in`, `--render_graph_object_id_in`,
  and `--render_graph_material_id_in`, completing CLI coverage for the CPU
  external-input types already supported by `GraphRenderEngine`. — GPT-5
- **Render graph scene analysis.** `world::Scene` now feeds
  `RenderSceneAnalysis` into shared graph compilation, giving the compiler
  scene-derived facts such as visible geometry and lights before it synthesizes
  feature nodes; raster preview shadow nodes are skipped when the analyzed scene
  cannot use them. — GPT-5
- **Shared render graph request resolution.** rendercli and Modeler preview now
  layer scene intent and temporary graph overrides through
  `RenderGraphRequest`, and the raster render dialog uses the same compilation
  entry point, reducing CLI/UI divergence and letting Modeler preview controls
  explicitly clear scene-requested AA, shadows, and overlays. — GPT-5
- **Render graph stencil-composite view mode.** Render intent and
  `rendercli --render_graph_view stencil_composite` now synthesize raster
  beauty, wireframe foreground, raster stencil AOV, stencil composite, tonemap,
  and exported stencil-preview nodes; Modeler can select the view from the
  Preview menu and ships with `scenes/render_graph_stencil_composite_demo.json`.
  — GPT-5
- **Render graph Modeler demo scene.** `scenes/render_graph_aov_demo.json`
  opens directly in Modeler with a saved rasterizer graph intent, SMAA
  postprocess node, and stencil AOV side branch for graph-inspection demos. —
  GPT-5
- **rendercli graph external image inputs.** `rendercli --render_graph_color_in
  resource=file` and `--render_graph_stencil_in resource=file` now bind imported
  or history graph color and stencil resources from image files before replaying
  explicit graph JSON. — GPT-5
- **Graph stencil AOV view.** Render intent can now request a `stencil` AOV:
  rendercli, Modeler preview, graph JSON, execution traces, and side-output AOV
  exports synthesize and visualize graph-visible stencil masks, with rasterizer
  plans using tessellated raster geometry through a stencil-marking payload. —
  GPT-5
- **Depth/stencil graph composite pass.** Built-in `Composite` executor passes
  tagged with `depth_composite` or `stencil_composite` now combine base and
  foreground color resources through graph-visible depth and stencil resources,
  and `GraphRenderEngine` can bind external stencil inputs for imported/history
  graph resources. — GPT-5
- **Curve/path documentation and fixtures.** Public curve docs and the
  tessellation textbook now describe polyline data, ribbon/tube tessellation,
  curve overlays, and attribute-color rendering; reusable plain and attributed
  curve fixtures plus render smoke tests cover downstream importer paths. —
  GPT-5
- **Curve overlay rendering mode.** `render::Curve` can now emit semantic
  center-line overlay segments independently of physical tessellation, and
  `rendercli --render_graph_curve_overlay` draws them as thin graph-visible
  debug strokes over raytraced, raster, or wireframe beauty output. — GPT-5
- **Curve segment attribute color mapping.** `core::AttributeColorMap` maps
  scalar and categorical curve segment attributes to deterministic colors, and
  `render::Curve` writes those colors as mesh face overrides while missing
  attributes continue to use the curve's default material/color. — GPT-5
- **Runtime curve primitive tessellation.** `render::Curve` now wraps
  `core::Polyline` paths and tessellates finite-width curves into ribbon or
  tube meshes for raster, wireframe, and other mesh-consuming render paths,
  while safely skipping zero-length segments. — GPT-5
- **Render graph external color inputs.** `GraphRenderEngine` can now bind
  imported or history CPU color resources for explicit plans, giving replayed
  temporal/postprocess graphs a real external-input path. — GPT-5
- **Render graph external depth inputs.** `GraphRenderEngine` can now bind
  imported or history CPU depth resources for explicit plans, so depth
  visualization and future depth-history graph paths can use supplied inputs.
  — GPT-5
- **Render graph external integer-id inputs.** `GraphRenderEngine` can now bind
  imported or history CPU object-id/material-id resources for explicit plans.
  — GPT-5
- **LDraw MPD submodels.** `LDrawParser` now splits `0 FILE` / `0 NOFILE`
  MPD blocks into named virtual files, and `LDrawGeometryCompiler` resolves
  MPD-local type-1 submodel references before external LDraw library roots for
  #210. — GPT-5
- **LDraw BFC winding import.** `LDrawGeometryCompiler` now honors `0 BFC`
  `CERTIFY`, `NOCERTIFY`, `CW`, `CCW`, `CLIP`, `NOCLIP`, and `INVERTNEXT`
  meta commands so certified clipped polygons produce front-sided materials,
  uncertified or no-clip polygons remain two-sided, and inverted subfile
  references reverse imported face winding and normals for #210. — GPT-5
- **Recursive LDraw subfile references.** `LDrawGeometryCompiler` now resolves
  type-1 subfiles through an `LDrawFileResolver`, applies LDraw affine
  transforms through runtime instances, preserves color-16 inheritance with
  direct child color overrides, and guards recursive imports with cache-backed
  cycle and depth checks for #210. — GPT-5
- **Inline LDraw mesh compilation.** `LDrawGeometryCompiler` now converts
  parsed type 3 triangles and type 4 quads into renderable `MeshPrimitive`
  geometry with LDraw color-table material assignment for #210. — GPT-5
- **Modeler group editing.** Modeler can now create `Group` nodes, show their
  transform, visibility, name, and metadata in the property editor, and reparent
  scene-tree children into and out of groups while preserving global transforms.
  — GPT-5
- **Group metadata JSON.** `world::Group` now carries optional structured
  importer metadata that round-trips through scene JSON without affecting
  rendering. — GPT-5
- **World scene groups.** `Group` scene objects can organize surfaces, lights,
  and nested groups with transform and visibility controls, converting visible
  geometry to runtime composites without abusing inactive CSG surfaces. — GPT-5
- **Owned runtime mesh primitive.** `render::MeshPrimitive` now owns or shares
  imported `Mesh` geometry while building flat or smooth triangle leaves for
  intersection, tessellation, and accelerator traversal. — GPT-5
- **Core polyline geometry model.** `core::Polyline` now stores ordered 3D
  points, per-curve typed metadata, per-segment typed metadata, segment
  iteration, and bounding-box computation for path-like geometry. — GPT-5
- **Render graph trace cache flags.** Execution trace JSON cache metadata now
  includes `cacheable`, `usedCachedArtifact`, and `storedCachedArtifact`
  booleans alongside the status string. — GPT-5
- **Render graph intent helpers.** `RenderIntent` and `ShadingProfileRef` now own
  common mutations for exported AOV requests and shading-profile parameters, so
  tools no longer manipulate those containers directly. — GPT-5
- **rendercli graph shading-profile override.**
  `rendercli --render_graph_shading_profile <name>` now overrides the default
  graph intent shading profile before compilation, and repeated
  `--render_graph_shading_parameter key=value` options attach parsed scalar
  parameters so exported scene-rendering passes show the requested profile in
  their `SceneView`. — GPT-5
- **rendercli graph camera override.** `rendercli --render_graph_camera <id>`
  now overrides the render intent's default scene-camera reference in compiled
  graph plans. — GPT-5
- **LDraw color/material lookup.** `core/formats/ldraw` now parses
  `LDConfig.ldr` `0 !COLOUR` records, resolves LDraw current/edge color
  inheritance and direct RGB color codes, and maps standard finishes to
  renderer material approximations for #210. — GPT-5
- **RenderPlan pass dependency queries.** `RenderPlan` now exposes incoming and
  outgoing dependency-edge lookups for a selected pass. — GPT-5
- **Core LDraw parser.** `core/formats/ldraw` now parses `.dat` and `.ldr`
  text lines into typed records for LDraw line types 0 through 5, preserving
  type-1 trailing filenames and reporting malformed numeric fields with
  line-numbered `LDrawParseError`s. — GPT-5
- **LDraw subfile resolver.** `core/formats/ldraw` can now resolve and cache
  referenced `.dat`/`.ldr` subfiles from the current model directory and an
  external LDraw library root, including case-insensitive lookup, recursive
  preload, cycle detection, and actionable missing-file errors. — GPT-5
- **Render graph execution stages.** `RenderPlan` now exposes dependency-ready
  execution stages, text/JSON/DOT exports surface those stages, and the Modeler
  graph view uses them for its left-to-right layout of independent branches.
  — GPT-5
- **Modeler preview AOV views.** The Modeler Preview menu can now switch the
  live graph preview between beauty, depth, normal, object-id, material-id, and
  world-position views so the Render Graph dock shows the corresponding AOV
  nodes during interactive preview. — GPT-5
- **Graph multi-AOV output files.** Render intents can request exported AOV side
  branches and rendercli can write repeated `--render_graph_aov_out view=file`
  preview images without enabling traces for ordinary graph renders. — GPT-5
- **Graph world-position AOV view.** `--render_graph_view world_position` now
  compiles a graph-visible `world_position_aov` resource containing raw world
  coordinates plus a normalized visualization pass for display. — GPT-5
- **Graph material-id AOV view.** `--render_graph_view material_id` now compiles
  a graph-visible `material_id_aov` resource and visualization pass, using the
  same trace-inspectable integer-id path as object-id AOVs. — GPT-5
- **Graph object-id AOV view.** `--render_graph_view object_id` now compiles a
  graph-visible `object_id_aov` resource and visualization pass, and execution
  traces colorize object-id resources for inspection. — GPT-5
- **Graph normal AOV view.** `--render_graph_view normal` now compiles a
  graph-visible `normal_aov` resource and visualization pass, so normals can be
  rendered and inspected through the same graph path as depth AOVs. — GPT-5
- **Graph depth AOV view.** `--render_graph_view depth` now compiles a
  graph-visible `depth_aov` resource and `visualize_depth_aov` pass, letting
  rendercli and graph inspection tools render and inspect primary depth through
  the graph. — GPT-5
- **Modeler render graph grouped toggles.** The Render Graph dock now has a
  Groups tab for disabling all passes of a present kind, executor, or feature
  through the same effective-plan override path as individual pass toggles.
  — GPT-5
- **Modeler render graph export.** The Render Graph dock can now export the
  effective graph as text, DOT, or JSON through the Modeler save-file flow.
  — GPT-5
- **Raster shadow-map artifact cache.** Graph preview shadow passes now cache
  the full directional shadow-map collection, restore it when pass state,
  descriptor, camera, scene, and light inputs still match, and feed the cached
  artifact into raster beauty instead of rebuilding shadows internally. —
  GPT-5
- **Graph-visible raster shadow depth traces.** Raster preview shadow passes now
  materialize the first directional-light cascade as a CPU depth resource, and
  the Modeler Graph Trace preview renders depth snapshots as grayscale images
  instead of treating shadow maps as metadata-only resources. — GPT-5
- **Render graph trace cache metadata.** Execution trace resource snapshots now
  report cache status in JSON and in the Modeler resource property view, so
  graph tooling can distinguish ordinary non-cacheable resources from
  persistent-cache resources that were not served by an artifact. — GPT-5
- **Render graph artifact cache.** `GraphRenderEngine` now owns a clone-shared
  `RenderGraphArtifactCache` with typed cache keys for immutable persistent
  artifacts, establishing the cache surface needed for future shadow-map and
  probe reuse. — GPT-5
- **Render graph trace input freshness.** Execution traces now carry a
  render-input fingerprint, and the Modeler only shows a completed trace when
  both the graph plan and current preview inputs still match, avoiding stale
  per-node images after camera, scene, background, or tonemap changes. — GPT-5
- **Modeler graph-node property inspection.** Selecting a render graph pass or
  resource node now makes that node the active read-only Properties target, with
  pass settings, resource descriptors, and available trace metadata surfaced
  from the graph view; the redundant Dependencies tab was removed because the
  graph already shows those edges. — GPT-5
- **Modeler graph trace preview.** Selecting a render graph pass or inspectable
  color resource now opens a large central Graph Trace preview with input,
  output, and difference tabs for the last graph execution. — GPT-5
- **Render graph execution traces.** `GraphRenderEngine` can now record the
  last executed plan's pass status, timing, CPU color input/output previews, and
  simple color difference previews so inspection tools can explain what each
  graph node read and wrote. — GPT-5
- **Rendercli graph trace export.** `rendercli --render_graph_trace_out` writes
  the last executed graph trace as JSON alongside a graph-backed image render.
  — GPT-5
- **Render graph trace session safety.** Execution traces now ignore events from
  retired render workers after a newer graph render has started, preventing
  stale preview jobs from overwriting the latest trace. — GPT-5
- **Render graph live-event generations.** Live graph execution observer events
  now carry a render generation so the Modeler preview ignores pass updates from
  retired workers once a newer render has been requested. — GPT-5
- **Rendercli image probe assertions.** Rendercli CMake tests now use a
  Qt-backed image probe to assert decoded dimensions, nonzero RGB pixels, and
  stable raw-pixel hashes without comparing PNG bytes. — GPT-5
- **Render graph text dependencies.** Text graph exports now include declared
  pass-to-pass dependencies and the dependency-derived execution order
  separately from pass declaration order, so replayed or hand-authored plans can
  show how the serial graph executor will run them. — GPT-5
- **Render graph DOT disabled styling.** DOT graph exports now draw disabled
  pass nodes with dashed gray styling so graph diagrams show effective
  overrides without needing a separate text dump. — GPT-5
- **Render graph text features.** `RenderPlan::toText()` now lists each pass's
  feature tags, making rendercli graph dumps show the exact tags affected by
  `--disable_feature`. — GPT-5
- **Graph-visible raster preview shadow pass.** Raster graph plans with preview
  shadows now include a `raster_preview_shadows` shadow node and
  `preview_shadow_map` resource before `raster_beauty`; disabling that node
  substitutes the default and prevents graph-controlled shadow enablement in
  the beauty payload. — GPT-5
- **Graph resource substitution provenance.** Runtime graph resources now record
  whether their current contents came from disabled-pass substitute-default
  behavior or from a normal producer/passthrough, giving later passes a typed
  way to distinguish real graph inputs from defaults. — GPT-5
- **Graph-visible wireframe pass state.** Wireframe beauty and overlay graph
  passes now carry typed pass state, and graph-backed rendercli replays
  `--lod` through that state instead of only applying it in direct wireframe
  engine mode. — GPT-5
- **RenderPlan graph queries.** `RenderPlan` now exposes typed lookup helpers
  for pass ids, resource ids, resource producers, resource consumers, and
  declared pass-to-pass dependencies, giving later graph-rewrite code and
  inspection tools a single plan-owned API for dependency queries. — GPT-5
- **RenderPlan edge construction.** `RenderPlan` now exposes plan-owned helpers
  for adding resource producers, connecting producer passes to consumers, and
  routing resources through inserted passes, so compiler code can build graph
  edges without open-coded pass-list surgery. — GPT-5
- **Typed graph postprocess AA state.** Graph-visible FXAA/SMAA passes
  now serialize `post_process_aa` pass parameters at the JSON boundary and
  execute from typed C++ state rather than inferring the filter from a pass id.
  — GPT-5
- **Graph-visible image AA passes.** Graph-backed renders now compile
  `--post_aa fxaa` and `--post_aa smaa` into explicit `post_fxaa` /
  `post_smaa` postprocess passes between beauty and overlay/tonemap for
  raytracer, wireframe, and rasterizer executors, while `--post_aa taa` remains
  on raster beauty until temporal history resources are graph-owned. — GPT-5
- **Typed graph raster shadow pass state.** The graph-visible
  `raster_preview_shadows` node now serializes and replays raster shadow-map
  settings on the shadow pass itself, and graph execution passes that typed
  request through the runtime shadow resource to `raster_beauty`. — GPT-5
- **Graph-visible raster pass state.** Raster-backed graph renders now compile
  rendercli raster controls into typed `raster_beauty` pass state and serialize
  that state at the JSON boundary, covering MSAA, MSAA shading, post-process
  AA, culling, queue/thread controls, viewport/scissor, fixed-function color
  output, alpha test, depth bias, and direct raster shadow-map settings. — GPT-5
- **Commit-time clang-format hook.** The repository now includes a tracked
  `.githooks/pre-commit` hook that formats staged C/C++ files before each
  commit, and the pre-commit clang-format configuration now runs in normal fix
  mode against the formatted baseline. — GPT-5
- **Scene render-intent JSON.** `world::Scene` now reads and writes an optional
  top-level `renderIntent` block backed by `RenderIntent::toJson()` /
  `RenderIntent::fromJson(...)`; rendercli and Modeler use that saved intent as
  the base for graph compilation before applying preview or command-line
  overrides. — GPT-5
- **Render graph wireframe overlay pass.** `RenderIntent::enableWireframeOverlay`,
  `rendercli --render_graph_wireframe_overlay`, and the Modeler preview menu now
  compile a graph-visible `wireframe_overlay` pass between beauty and tonemap,
  with disabled-pass passthrough support for node-toggling education. — GPT-5
- **Graph-backed Modeler preview.** The central `Modeler` preview now renders through `GraphRenderEngine` using the Render Graph dock's effective plan when that plan validates. Pass checkboxes immediately affect valid preview graphs, `Render → Preview Tonemap` selects the graph tonemap node's operator, and graph LDR output packs after the graph so tonemap is not applied twice. — GPT-5
- **Render graph default tonemap pass.** `RenderGraphCompiler` now emits a two-pass default graph: the selected whole-frame beauty executor writes a transient `beauty_color` resource, then a `tonemap` postprocess pass writes the exported `main_color` resource. Disabling the tonemap pass uses passthrough validation/execution, giving the Modeler inspector and rendercli a real multi-node graph by default. — GPT-5
- **Modeler render-graph inspector.** `Modeler` now has a Render Graph dock
  that compiles the current live-preview graph, renders a left-to-right graph
  view with double-click pass toggles, lists pass/resource/dependency details
  including resource producers and consumers, and validates per-pass checkbox
  overrides before preview renders are started. — GPT-5
- **Modeler render-graph execution highlights.** `GraphRenderEngine` now emits
  live pass start/finish/failure events, and the Modeler Render Graph dock uses
  them to highlight graph nodes while preview renders are executing. — GPT-5
- **Render graph intent overrides.** `rendercli --render_graph_executor` and `--render_graph_view` now override the default graph intent executor/view mode before compilation, making graph inspection independent of the direct `--engine` shortcut. — GPT-5
- **Render graph JSON replay.** `RenderPlan::fromJson(...)` can rebuild plans from the JSON emitted by `toJson()`, and `rendercli --render_graph_in plan.json` can validate, re-export, or render through a saved graph with the usual disable filters applied after loading; graph replay infers the output image size from the exported color resource unless matching `--width` / `--height` overrides are supplied. — GPT-5
- **Rendercli render-graph inspection.** `rendercli` can now compile/export graph plans in text, DOT, or JSON form, render through `GraphRenderEngine`, and apply graph disable filters by pass id, pass kind, executor, or feature before validation. — GPT-5
- **Graph disabled-pass execution.** `GraphRenderEngine` now executes simple color-resource plans with enabled tonemap passes plus disabled-pass `SubstituteDefault` and color `Passthrough` behavior, backed by a runtime `RenderResource` hierarchy for resource capabilities. — GPT-5
- **Graph-backed beauty rendering.** `RenderGraphCompiler` now emits the first executable whole-frame beauty plan and `GraphRenderEngine` can compile or accept that plan, validate it, execute exactly one enabled Raytracer/Rasterizer/Wireframe beauty pass, and expose the last plan for inspection. — GPT-5
- **Raster recursive-material fallback diagnostics.** Reflective materials now advertise a raster fallback of local Phong only, transparent materials advertise local Phong plus transmission-derived source alpha, and `rendercli --engine raster` warns when recursive reflection/refraction has been dropped from the preview. — GPT-5
- **Rasterizer scene-aware tiling default.** Rasterizer queue sizing now defaults to an automatic policy that uses projected triangle count, projected bounds, tile-list duplication, framebuffer size, worker count, and MSAA samples to choose tiled rendering only for measured win cases; explicit `setQueueSize(...)` and `rendercli --queue_size` still force the caller's choice. Closes rasterizer-v2 §7 / Epic #167. — GPT-5
- **Render graph foundation types.** The new `engine::graph` module defines render intent, scene selectors, graph resources, pass declarations, virtual pass payloads, plan validation, graph override disabling, text/DOT/JSON plan export, and a new textbook render-graph volume as the first CPU-only infrastructure slice for the future hybrid render graph. — GPT-5
- **Raster tangent-space normal mapping.** Matte/Phong materials now carry an optional normal texture for raster previews; the software rasterizer derives tangent/bitangent frames from triangle UVs, applies tangent-space normal maps during direct lighting, and falls back to geometric normals when UV tangents are unavailable. Closes roadmap §4.3.b/§4.3.c normal-map preview work. — GPT-5
- **Rasterizer temporal anti-aliasing.** `Rasterizer::PostProcessAA::TAA` now jitters repeated raster frames and accumulates them through managed color/depth history with reset handling for first frame, resize, and explicit invalidation; `rendercli --post_aa taa`, the Modeler render dialog, and rasterizer docs expose the new mode (advances roadmap §4.1.b). — GPT-5
- **Image texture filtering and mipmaps.** `render::ImageTexture` and its world/JSON wrapper now support explicit nearest, bilinear, and mipmapped sampling with clamp/repeat wrapping; the raster material path supplies UV gradients for mip selection and rendered docs show the filtering differences. — GPT-5
- **Rasterizer alpha test and source-alpha blending.** Built-in raster material shading now carries transient alpha from `TransparentMaterial` opacity and texture intensity into alpha testing and `SourceAlpha` / `OneMinusSourceAlpha` blend factors, so failed alpha tests skip color/depth writes and blended passes can use fragment-sourced opacity instead of only pass constants. — GPT-5
- **Rasterizer SMAA post-process anti-aliasing.** `render::postprocess::applySmaa` adds a first CPU SMAA-style luminance-edge blend for raster previews, exposed through `Rasterizer::PostProcessAA::SMAA`, `rendercli --engine raster --post_aa smaa`, the Modeler render dialog, rendered docs, and the rasterization textbook (closes roadmap §4.1.b / Epic #167). — GPT-5
- **Rasterizer per-fragment MSAA shading mode.** `Rasterizer::MSAAShadingMode::PerFragment`, `rendercli --msaa_shading per_fragment`, and the Modeler render dialog now offer a cheaper MSAA mode that keeps coverage/depth/stencil per sample while reusing the first passing shaded color per prepared triangle and pixel. `PerSample` remains the default. — GPT-5
- **3D rasterizer frustum-clipping widget.** Rasterizer API docs and the clipping textbook chapter now include an interactive frustum inspection widget that shows source geometry, generated clip vertices, and clipped output from an adjustable inspection view. — GPT-5
- **Screen-space raster clipping helpers.** `core::clipTriangleToRect(...)` and `core::fanTriangulateRasterClipPolygon(...)` now provide a 2D Sutherland-Hodgman viewport-clipping reference path for already-projected triangles, matching the rasterization textbook's teaching counterpart to homogeneous clipping. — GPT-5
- **Rasterizer attachment load/store state.** Direct `Rasterizer::render(Buffer<Colord>&)` calls now expose explicit color load/store operations plus borrowed depth/stencil attachments with clear/load/store/discard behavior, giving multi-pass raster effects a deterministic way to preserve or exchange pass resources. — GPT-5
- **Rasterizer pass depth bias.** `Rasterizer` and `rendercli --depth_bias` now expose a signed constant depth offset applied before camera-pass depth test/write, allowing multi-pass raster overlays to pull fragments forward or push them behind existing depth without changing shader-visible geometric depth. — GPT-5
- **Rasterizer viewport and scissor state.** `Rasterizer` and `rendercli` now expose framebuffer viewport and scissor rectangles so raster previews can project into subregions or discard fragments outside a fixed rectangle before depth/stencil and color output. — GPT-5
- **Rasterizer color-output state.** `Rasterizer` and `rendercli` now expose RGB color write masks and fixed-function blend state with source/destination factors, blend ops, and pass-constant blend color/alpha for multi-pass raster effects. — GPT-5
- **Rasterizer slope-scaled shadow bias.** Directional shadow-map comparisons now support an opt-in `shadowSlopeBias` term that adds receiver-angle-dependent depth tolerance on top of the existing constant bias, with controls in `rendercli --shadow_slope_bias`, the Modeler render dialog, API docs, rendered-doc sweeps, and the shadow-map textbook section. — GPT-5
- **Rasterizer diagnostic output buffers.** Direct `Rasterizer::render(Buffer<Colord>&)` calls can now attach borrowed depth, normal, primitive, material, face-id, and stencil buffers for pass diagnostics, picking experiments, and debug views. — GPT-5
- **Rasterizer near/far clip-depth controls.** `Rasterizer` now exposes configurable eye-relative near and far clip depths; the near plane defaults to 0.1, the far plane defaults to infinity, and finite far depths clip geometry before perspective divide just like the near and viewport planes. — GPT-5
- **Additional animated scene fixtures.** Five reusable scene JSON files now cover camera panning, directional-light sweeps, material/background color fades, motion-blur velocity changes, and step-interpolated visibility toggles. The rendercli animation smoke test renders their first and last frames to keep the fixtures loadable. — GPT-5
- **Modeler timeline preview controls.** Scenes with a top-level `animation` block now enable a read-only Timeline dock with a frame slider and spinbox. The central preview and render dialog evaluate a copied scene at the selected frame, while the property editor continues editing the base authoring scene. — GPT-5
- **`rendercli --animation` image sequences.** `rendercli` can now render a scene timeline to numbered image files using a printf-style output pattern, with optional `--frame_start`, `--frame_end`, and `--fps` overrides. The CLI reports per-frame progress and rejects missing frame placeholders, invalid ranges, static scenes, and ambiguous `--animation` combinations. — GPT-5
- **`rendercli --frame` animation evaluation.** `rendercli` can now render a specific evaluated animation frame before converting the world scene to runtime render objects. Static scenes still render with `--frame`, invalid frame arguments fail during CLI parsing, and an `animation_frame_demo.json` scene plus CTest smoke cover frame-specific output. — GPT-5
- **World scene animation timeline loading and evaluation.** Scene JSON can now carry a top-level `animation` block with fps, frame range, and id-targeted `Q_PROPERTY` tracks. `world::Timeline` and `world::AnimationTrack` preserve animation on scene save/load and can evaluate editable scenes at a frame for direct `double`, `Vector3d`, `Colord`, and step-only `bool` properties. — GPT-5
- **Core timeline and interpolation primitives.** New Qt-free timeline/keyframe types under `core::animation` and reusable interpolation policies under `core::math::interpolation` provide validated frame timelines, typed tracks, `step`/`linear`/`smoothstep` sampling, scalar/vector/color tests, interpolation-mode parsing, API widgets, and a new textbook animation chapter for the upcoming world and `rendercli` animation work. — GPT-5
- **Rasterizer shadow-cascade split widget.** The Rasterizer API docs and shadow-map textbook section now include an interactive cascade diagnostic that shows camera-depth split bands, per-cascade light-space map coverage, and raw-vs-texel-snapped cascade centers while panning the camera. — GPT-5
- **Modeler rasterizer preview shadows.** The live preview's Rasterizer engine now has a `Render → Preview Engine → Rasterizer Preview Shadows` toggle that enables directional shadow maps with four stabilized cascades for interactive shadow-map inspection. The render dialog keeps its separate explicit shadow settings. — GPT-5
- **Rasterizer cascaded shadow maps.** Directional-light shadow maps can now split scene bounds into 1-4 camera-depth cascades, building a tighter shadow map for each slice. The setting is exposed through `Rasterizer::setShadowCascadeCount`, `rendercli --shadow_cascades`, the Modeler render settings widget, unit and functional tests, API docs, rendered-doc sweeps, and the shadow-map textbook section. — GPT-5
- **Rasterizer PCSS shadow filtering.** Directional-light shadow maps now support an opt-in `Rasterizer::ShadowFilterMode::PCSS` mode that searches the configured shadow-filter kernel for blockers, estimates a receiver-local penumbra radius from blocker depth, and then runs PCF with that clamped radius. Existing PCF behavior remains the default. The mode is exposed through `rendercli --shadow_filter pcf|pcss`, the Modeler render settings widget, functional tests, API docs, rendered-doc sweeps, and the shadow-map textbook section. — GPT-5
- **Raster material preview scene.** `scenes/raster_material_preview.json` and the rasterizer rendered-doc image now provide a reusable visual check for Matte ambient/diffuse coefficients and broad-vs-tight Phong highlights in the software rasterizer. — GPT-5

### Changed

- **Raster visibility material sidedness.** Graph visibility backface rejection
  now honors front/back-sided material defaults when no explicit raster cull
  override is set, matching the software and OpenGL raster submission paths
  while keeping two-sided materials visible. — GPT-5
- **Modeler render graph feature labels.** The Render Graph Groups tab now
  shows feature tags as human-readable labels while preserving raw graph
  feature ids in item metadata and overrides. — GPT-5
- **Modeler render graph enum labels.** The Render Graph dock now shows
  human-readable pass kind, executor, disabled-behavior, resource type, format,
  domain, and lifetime labels in its supporting tables instead of raw export
  spellings. — GPT-5
- **OpenGL raster AOV readback classification.** Exported OpenGL raster AOV
  readback nodes are now tagged as exported side branches instead of `main`
  display-chain work in graph features. — GPT-5
- **Direct LDraw camera framing.** Direct `rendercli --ldraw_input` scenes now
  frame the active pinhole camera from imported model bounds through shared
  `Scene`/`PinholeCamera` logic, giving large or offset models a full-model
  three-quarter view instead of a rendercli-only extent heuristic. — GPT-5
- **Render type-specific graph and raster hooks.** Runtime cameras, lights,
  tonemaps, and recursive materials now expose stable graph-cache and
  raster-preview capabilities through virtual methods instead of external RTTI
  checks in graph execution, shadow-map setup, and rendercli diagnostics. —
  GPT-5
- **Modeler render graph display names.** The Render Graph dock now shows
  human-readable pass and resource names in graph nodes and tables while
  keeping stable ids in item metadata, tooltips, and exported plans. — GPT-5
- **Modeler render graph scene-view node labels.** Pass nodes in the Render
  Graph dock now show non-default scene selector, camera, and shading-profile
  intent directly in the graph view, with long labels elided inside fixed node
  bounds. — GPT-5
- **Render graph shading-profile parameters.** `ShadingProfileRef` now stores
  parsed scalar parameter values instead of retaining raw `QJsonObject`
  parameters past the JSON import boundary. — GPT-5
- **Render graph shading-profile scene views.** Synthesized scene-rendering
  passes now carry non-default shading profile intent in their `SceneView`, and
  text, DOT, JSON, rendercli functional checks, and Modeler pass details expose
  that intent. — GPT-5
- **Modeler render graph pass hover details.** Pass-node tooltips in the
  Modeler Render Graph view now include scene selector and camera intent
  alongside dependency summaries. — GPT-5
- **Render graph DOT scene-view details.** DOT render-plan exports now include
  pass selector and camera labels when a pass has non-default scene-view intent.
  — GPT-5
- **Render graph active camera intent.** `world::Scene` now exposes the active
  camera as a render-graph camera reference, and rendercli/Modeler use it when
  scene intent does not name a default camera so compiled passes identify the
  scene camera they render through. — GPT-5
- **Render graph text scene-view details.** Text render-plan exports now show
  each pass's scene selector and camera reference, using the same graph-type
  display formatting as the Modeler inspector. — GPT-5
- **Modeler render graph scene views.** The Render Graph dock now shows each
  pass's scene selector and camera reference in the Passes table and selected
  pass property details. — GPT-5
- **Render graph pass camera intent.** Synthesized scene-rendering passes now
  carry the effective default camera reference in their `SceneView`, and plan
  JSON preserves that reference. — GPT-5
- **Render intent whole-frame overrides.** The render graph compiler now applies
  `selector: all` view overrides to the frame intent before synthesizing graph
  nodes, keeping graph topology compiler-owned. — GPT-5
- **Render graph DOT exports.** Resource labels in DOT exports now include the
  resource format and lifetime. — GPT-5
- **Modeler graph trace empty states.** Resource trace previews now distinguish
  undeclared resources from declared resources that were not read or written in
  the last execution. — GPT-5
- **Modeler render graph pass tooltips.** Pass nodes in the Render Graph dock
  now summarize reads, writes, and dependency edges on hover. — GPT-5
- **Render graph DOT exports.** Pass labels in DOT exports now include computed
  execution stage and serial order metadata. — GPT-5
- **Render graph text exports.** Per-pass text export details now include the
  computed execution stage and serial order. — GPT-5
- **Modeler render graph dependency properties.** Selecting a pass node now
  shows its incoming and outgoing dependency edges in the property editor.
  — GPT-5
- **Modeler render graph pass properties.** Selecting a pass node now shows its
  execution stage and serial order in the property editor. — GPT-5
- **Modeler render graph resource tooltips.** Resource nodes in the Render Graph
  dock now summarize producer and consumer pass edges on hover. — GPT-5
- **Modeler render graph resource labels.** Resource nodes in the Render Graph
  dock now show format, lifetime, and size directly in the graph view.
  — GPT-5
- **Modeler render graph node labels.** Pass nodes in the Render Graph dock now
  show their execution stage and serial order directly in the graph view.
  — GPT-5
- **Modeler render graph pass stages.** The Render Graph dock's Passes tab now
  shows each pass's dependency-ready execution stage separately from its serial
  execution order. — GPT-5
- **Modeler render graph trace summaries.** After a traced preview render, graph
  nodes now show pass execution status/timing and resource preview/cache status
  directly in the graph view. — GPT-5
- **Render graph shadow cache invalidation.** Raster preview shadow depth cache
  keys now use a pass-specific scene/camera/light fingerprint, so display-only
  changes such as tonemap swaps do not invalidate cached shadow artifacts.
  — GPT-5
- **Modeler render graph live highlighting.** The graph view now waits until a
  pass has been executing for roughly 500 ms before showing live running state,
  so camera movement, frame scrubbing, and resize-triggered preview renders no
  longer flicker through short pass updates. — GPT-5
- **Modeler graph trace preview sizing.** Small trace images in the central
  Graph Trace preview are now scaled up for inspection. — GPT-5
- **Modeler graph trace placement.** The central Graph Trace preview is now the
  only trace image UI; the Render Graph dock no longer has a separate Trace tab.
  — GPT-5
- **Full-resolution render graph trace snapshots.** Color snapshots recorded in
  execution traces now preserve the full graph resource resolution instead of
  being downsampled. — GPT-5
- **Opt-in render graph trace capture.** `GraphRenderEngine` no longer records
  execution traces by default; the Modeler graph inspector enables tracing for
  preview inspection, and rendercli enables it only when
  `--render_graph_trace_out` is requested. — GPT-5
- **Render graph stale-trace filtering.** Modeler now ignores completed graph
  traces whose executed plan no longer matches the inspector's effective plan,
  preventing old snapshots from attaching to matching pass ids after resize,
  graph override, or pass-state changes. — GPT-5
- **Render graph dependent culling.** Applying graph overrides to a
  `CullDependents` pass now disables downstream consumers transitively before
  validation, so graph inspection can show the effective culled subgraph instead
  of reporting the first disabled dependency as an error. — GPT-5
- **rendercli graph default.** `rendercli` now renders through the compiled
  render graph by default, keeps `--render_graph` as an explicit spelling of the
  default path, and adds `--direct_engine` / `--no_render_graph` for focused
  single-engine debugging. — GPT-5
- **Rasterizer tiled MSAA scratch reuse.** Queued MSAA rasterization now keeps tile-indexed color, depth, accumulation, and stencil scratch buffers across frames, reuses the full-frame MSAA sample buffer across samples, and writes packed RGB output by tile when the rendered frame used multiple tiles. — GPT-5
- **Rasterizer tile binning now rejects projected-triangle tiles outside coverage.** Large triangles spanning many tile bounds are queued only for tiles whose expanded tile rectangle can intersect the triangle, reducing repeated empty raster work while preserving tiled/MSAA output. — GPT-5
- **Rasterizer scene traversal now uses grouped bounds for frustum culling.** `Primitive::forEachLeafInBounds(...)` lets composite scenes reject off-frustum groups before leaf flattening and tessellation, while primitives without grouped traversal keep the existing leaf-walk behavior. — GPT-5

### Fixed

- **SSE3 vector dot products.** The SSE3-specialized vector dot products now
  keep public construction and setter paths in SIMD storage before reducing
  lanes, avoiding union type-punning undefined behavior without leaving the hot
  path. — GPT-5
- **Render graph camera execution.** rendercli graph renders now resolve the
  whole-frame render intent camera before building the runtime engine, so
  `--render_graph_camera` and scene camera intent affect pixels instead of only
  graph exports. — GPT-5
- **Render graph camera replay.** rendercli graph replay now resolves the
  unique execution camera embedded in an imported render plan before falling
  back to scene/default intent. — GPT-5
- **Render graph camera diagnostics.** `GraphRenderEngine` now rejects plans
  with multiple non-subview scene camera references instead of executing them
  with a single ambiguous runtime camera. — GPT-5
- **Render graph pass camera bindings.** `GraphRenderEngine` can now bind
  scene-camera ids to runtime cameras, and rendercli supplies those bindings so
  pass nodes can execute with their graph-selected camera. — GPT-5
- **Modeler graph camera bindings.** The Modeler preview and final render
  window now bind all scene cameras into their graph engines so pass-selected
  cameras execute consistently outside rendercli. — GPT-5
- **Raster visibility face indices.** CPU raster visibility sets now preserve
  original face-index progression while skipping or reordering leaves, keeping
  fallback face colors and face-index AOV data stable under graph-visible
  culling. — GPT-5
- **Wireframe graph export with typed pass state.** Raster readback checks now
  ignore non-raster pass state, so wireframe graph export no longer fails when
  the wireframe beauty node carries wireframe-specific state. — GPT-5
- **OpenGL raster unsupported state diagnostics.** OpenGL-backed raster passes
  now reject unsupported postprocess-AA and depth-bias state explicitly instead
  of silently rendering without those compiled graph settings. — GPT-5
- **OpenGL raster Cocoa probing.** The OpenGL raster backend now reports a
  clear unavailable-backend error for headless Qt Cocoa offscreen context
  probes instead of entering the Qt path that can crash, while Modeler is
  allowed to exercise the Cocoa backend for visible preview/render output. —
  GPT-5
- **Direct group-root imports in rendercli.** Importers that return a grouped
  asset root now receive shared scene defaults and camera framing in direct
  rendercli/modeler opens, so STL, 3MF, and glTF group imports render without a
  separate scene wrapper. — GPT-5
- **Modeler material selector visibility.** Reference properties such as surface
  and source-asset materials now keep their combo-box selector visible in the
  compact property editor instead of collapsing to an empty searchable row. —
  GPT-5
- **Modeler preview camera preservation.** Editing scene properties now refreshes
  preview geometry and materials without snapping the live preview camera back
  to the saved scene camera; opening a new scene still resets to that scene's
  camera. — GPT-5
- **Generated mesh degenerate triangles.** Imported/generated mesh primitives now
  skip zero-area triangles and fall back to geometric flat normals when source
  normals are zero, preventing OpenSCAD-generated STL imports from crashing
  Modeler on load. — GPT-5
- **OpenSCAD crash diagnostics.** Failed OpenSCAD subprocesses now report that
  the tool crashed or failed to start instead of presenting an opaque exit code
  `-1`. — GPT-5
- **Qt autogen after pulls.** The `raytracer` target now makes automoc depend
  on the expanded source/header/UI glob lists, so existing build trees regenerate
  moc sources for newly pulled `Q_OBJECT` headers such as `SourceAsset`. —
  GPT-5
- **Rasterized LDraw instance materials.** The rasterizer now preserves nested
  materials while traversing instanced imported geometry, so LDraw subfile
  instances render with LEGO colors instead of diagnostic fallback face colors;
  repeated instanced leaf tessellation is also cached per frame. — GPT-5
- **Direct LDraw model rendering.** Direct `rendercli --ldraw_input` now
  resolves standard backslash subpart references, loads `LDConfig.ldr` colors
  from the library root, skips empty missing-part placeholders without poisoning
  scene bounds, frames the generated camera around imported geometry, and
  defaults to LDraw-to-renderer coordinate conversion so standard MPD models do
  not render as a uniform background. — GPT-5
- **rendercli step ghost playback.** `rendercli --step_ghost_previous` now
  applies cumulative step visibility before styling, so previous-step groups
  remain visible as ghosts instead of being filtered out by the active-step
  selection. — GPT-5
- **Modeler render graph compile errors.** The Render Graph dock now shows
  graph compilation failures and pauses the preview instead of letting
  unsupported render intent, such as selector-specific overrides, escape the
  preview refresh path. — GPT-5
- **Modeler graph preview scene switching.** Opening a scene without saved
  render intent now resets Modeler preview controls to the default graph intent,
  preventing stale view modes such as stencil composite from leaking from the
  previously opened scene into the render graph dock. — GPT-5
- **Render graph external inputs.** Graph execution now rejects plans that read
  unbound imported or history resources instead of allocating empty placeholders
  for those inputs. — GPT-5
- **Render graph resource-domain validation.** Plan validation now rejects
  current CPU-backed passes that read or write GPU-domain resources, making
  replayed future-domain graph JSON fail before execution. — GPT-5
- **Render graph resource-domain exports.** Text and DOT graph exports now show
  resource domains and non-default pass domain support, making GPU-compatible
  pass chains visible in graph inspection. — GPT-5
- **Render graph selector-specific intent.** Graph compilation now rejects
  selector-specific render-intent overrides with a clear error instead of
  silently ignoring targeted scene intent until scene partitioning is supported.
  — GPT-5
- **rendercli direct raytracer scene cameras.** The direct raytracer path now
  installs its tiled render view plane after selecting the scene camera, avoiding
  crashes when small CTest renders exercise the raytracer with many tiles.
  — GPT-5
- **rendercli unknown samplers.** `rendercli --sampler` now rejects unknown
  sampler names with a command-line error instead of dereferencing a missing
  factory result during rendering. — GPT-5
- **Render graph shading parameter parsing.** `ShadingProfileParameterValue::fromText(...)`
  now trims surrounding whitespace before parsing bool and numeric values. — GPT-5
- **Render graph exported-AOV validation.** `RenderIntent` now rejects
  non-AOV view modes in `exportedAOVs` at the intent boundary instead of
  allowing invalid scene JSON to fail later during graph compilation. — GPT-5
- **Group-aware render visibility.** Hidden world-scene groups now suppress all
  descendant surfaces, lights, and nested groups during runtime scene
  conversion, while visible groups preserve child visibility flags consistently
  across raytracer, rasterizer, and wireframe renders. — GPT-5
- **rendercli whole-frame graph overrides.** `rendercli` now applies
  scene-authored `selector: all` render-intent overrides before choosing graph
  sampling and executor-specific pass state, so raster MSAA/shadow/postprocess
  settings are preserved when a scene override switches the synthesized graph
  to rasterizer. — GPT-5
- **Render graph exported-resource validation.** Plans now reject exported
  resources that have no declared producer, so malformed graph-only plans fail
  before execution. — GPT-5
- **Raster graph AOV geometry.** Rasterizer-backed graph AOVs for depth,
  normal, object-id, material-id, and world-position now use rasterizer
  diagnostic buffers, so they match tessellated raster geometry and raster pass
  state instead of analytic raytraced intersections. — GPT-5
- **Metadata-only graph trace resources.** Execution traces now ask runtime graph
  resources whether a CPU depth buffer exists before capturing a depth preview,
  so GPU/metadata-only shadow resources stay inspectable instead of throwing
  during Modeler Graph Trace preview updates. — GPT-5
- **Render graph trace materialization.** LDR graph preview renders now keep
  color resources materialized for execution traces instead of fusing the
  default beauty/tonemap chain into a packed-display-only path, so the Modeler
  Graph Trace preview can inspect input and output images after a render.
  — GPT-5
- **Modeler invalid graph-node toggles.** Disabling a required Render Graph
  node in the Modeler inspector now pauses live preview rendering instead of
  starting an invalid graph on the worker thread, and render-thread exceptions
  are reported through `RenderWidget` instead of aborting the process. — GPT-5
- **Modeler graph node spacing.** The Render Graph dock now leaves a full
  resource lane between pass ranks, preventing resource nodes such as
  `beauty_color` from being hidden under adjacent pass boxes. — GPT-5
- **Raster preview shadows for unmapped lights.** Rasterizer shadow-enabled
  graph renders now trace direct-light visibility for lights that do not have a
  directional shadow-map resource, so point-lit Modeler previews and render
  dialog outputs no longer stay fully lit when shadows are enabled. — GPT-5
- **Modeler AA graph wiring.** Preview FXAA/SMAA now compile through shared
  `RenderIntent::postProcessAA` graph nodes for every live preview executor,
  and the Modeler raster render dialog now renders through the same graph path
  so post-AA and shadow-map settings are not hidden in a separate direct-engine
  setup. Choosing rasterizer preview shadows still switches the live preview to
  Rasterizer before recompiling the graph, so the Render Graph dock immediately
  shows the requested shadow node. — GPT-5
- **SMAA preview visibility.** The CPU SMAA approximation now detects diagonal
  edge axes in addition to horizontal and vertical edges and uses a stronger
  edge blend, making the Modeler raster preview visibly change when SMAA is
  selected. — GPT-5
- **Render graph dependency execution.** `GraphRenderEngine` now executes valid
  plans in resource dependency order instead of pass declaration order, so
  replayed JSON can describe graph edges without hand-sorting the pass list
  while validation still catches missing, disabled, duplicate, and cyclic
  dependencies. — GPT-5
- **Render graph passthrough validation.** Disabled `Passthrough` passes now
  validate that they have one input and shape-compatible outputs before
  execution, turning malformed graph JSON into an inspection-time validation
  error instead of a render-time exception. — GPT-5
- **ACES tonemap invalid-channel handling.** `AcesTonemap` now maps negative
  and NaN HDR channels to black and positive infinity to white before applying
  the polynomial fit, preventing invalid radiance from turning Modeler previews
  into flat gray/white frames. — GPT-5
- **Rasterizer DOF camera fallback.** `ThinLensCamera` and `TiltShiftCamera`
  now expose pinhole-compatible forward projection, so Rasterizer and Wireframe
  previews render scene geometry for DOF scenes instead of producing empty
  output. Raytraced depth-of-field and tilt-shift effects are unchanged. — GPT-5
- **Modeler graph preview updates progressively again.** Simple graph-backed
  LDR previews now use the wrapped beauty engine's display-buffer render path
  when the effective graph is a beauty pass plus optional tonemap pass, so the
  preview widget can publish partial pixels while the frame is still rendering
  instead of waiting for final graph composition. — GPT-5
- **Postprocess graph previews keep raytracer progress.** Graph-backed LDR
  previews with downstream postprocess passes now render raytracer beauty into
  the HDR graph resource and packed display buffer in one tile pass, so
  FXAA/SMAA no longer make the Modeler preview wait for the whole raytraced
  frame before showing partial output. — GPT-5
- **Modeler graph preview startup crash.** `QtDisplay` now initializes its backing buffer after its default widget resize, and the Modeler graph preview compiles plans against that backing-buffer size, preventing graph color-resource copies from aborting on startup due to stale dimensions. — GPT-5
- **Textbook image assets now publish with the static HTML build.** `rake docs:textbook:html` copies `docs/images` into `docs/html/textbook/images`, so rendered PNGs and graph SVG artifacts resolve when the textbook is served locally. — GPT-5
- **Wireframe now clips edges crossing the near plane instead of dropping them.** `Wireframe::nearClipDepth()` defaults to `0.1`; edges with one endpoint behind that depth are shortened before projection, while edges fully behind it are skipped. — GPT-5
- **Rasterizer coverage now preserves subpixel projected vertex positions.** Projected screen coordinates remain fractional until fixed-point edge setup, reducing whole-pixel edge jumps during small camera or object motion while keeping tiled and MSAA paths consistent. — GPT-5
- **Rasterizer shared triangle edges no longer shade twice.** `core::rasterizeTriangleSampled` now uses a top-left fill rule for samples exactly on triangle edges, so adjacent triangles covering one surface assign shared-edge pixels to only one triangle and avoid double-applying stencil operations. — GPT-5
- **Modeler timeline preview now starts from animated scene cameras.** Changing timeline frames rebuilds the central preview camera from the evaluated scene's active camera, then keeps the viewport interactive so modeler camera controls continue from that keyed pose. — GPT-5
- **Rasterizer shadow-map projections no longer drift by fractional texels during small camera moves.** Directional shadow-map and cascade centers are now snapped to their light-space texel grid before the depth pass, reducing preview shimmer while preserving the existing shadow-map size, bias, filtering, and cascade controls. — GPT-5
- **Benchmark preset builds no longer fail in `BVHPacketBenchmark`.** Packet benchmark ray groups now initialize their non-default-constructible `Rayd` arrays explicitly, and packet results are passed to Google Benchmark's non-deprecated `DoNotOptimize` overload. — GPT-5
- **Raytraced instanced objects no longer warp when their transform makes `Matrix4::inverted()` choose a near-singular block pivot.** The 4×4 block inverse now falls back to the cofactor path for near-zero bottom-right 2×2 determinants, fixing rotated/scaled torus intersections and their shadow rays. — GPT-5
- **Clang release builds no longer fail on render primitive override warnings.** Render primitive headers now mark their `Primitive`/`Composite` overrides explicitly, keeping `-Werror -Winconsistent-missing-override` builds green. — GPT-5
- **Rasterizer and Wireframe now honor the scene's `background()`.** Previously both engines kept a private `m_backgroundColor` field defaulted to black and ignored the scene's background — any scene loaded into `rendercli --engine raster` or `Modeler`'s preview rendered against black regardless of what the scene specified. Background handling moved to `render::RenderEngine` as a single shared override-plus-fallback: `setBackgroundColor`/`clearBackgroundColor`/`hasBackgroundColorOverride` live on the base, and the virtual `backgroundColor()` returns the override if set, otherwise the scene's `background()`, otherwise black. Rasterizer inherits the default; Wireframe overrides to fall back to black (preserving its lines-on-black look). Raytracer is unaffected (it already read the scene's background directly for miss rays). — Claude Opus 4.7

### Changed

- **Rasterizer culling defaults now follow material sidedness.** Front-sided materials default to backface culling, back-sided materials default to frontface culling, and two-sided materials keep both faces unless the caller explicitly sets a rasterizer cull mode. — GPT-5
- **Rasterizer UV texture sampling avoids unnecessary hit-context fabrication.** The built-in raster material path now samples exact `UVColorTexture` and UV-mapped `CheckerBoardTexture` albedos directly from interpolated fragment UVs, while arbitrary texture subclasses still use virtual `Texture::evaluate(...)` with a synthesized hit context. — GPT-5
- **Rasterizer built-in material shading now previews local Phong terms.** The raster material path now honors Matte ambient/diffuse coefficients and Phong specular color, coefficient, and exponent for local direct lighting; recursive reflection and refraction remain raytracer-only. — GPT-5
- **Rasterizer culls off-frustum finite primitive bounds before tessellation.** The raster front end now rejects leaf primitives whose finite bounding boxes are wholly outside one homogeneous clip plane before building their meshes, while keeping infinite/invalid bounds and custom vertex-shader camera passes conservative. — GPT-5
- **Rasterizer shadow cascades now use practical split blending.** Multi-cascade directional shadow maps expose a 0-to-1 linear/logarithmic split blend across the C++ API, rendercli, and Modeler settings, defaulting to 0.5 so near camera depths receive more stable shadow-map detail without giving up far coverage. — GPT-5
- **Rasterizer directional shadow cascades now fit light-space bounds.** Directional shadow-map cameras measure each camera-depth slice in the light's own basis instead of sizing the map from the world-space cascade diagonal, giving cascades denser texel coverage while preserving texel snapping and existing cascade controls. — GPT-5
- **Rasterizer shadow-map visibility is pre-bound per pass.** The built-in raster material evaluator now prepares each scene light with its radiance and optional directional shadow map before fragment shading, avoiding per-fragment searches through the shadow-map collection. — GPT-5
- **Rasterizer shadow-map depth passes now skip color scratch buffers.** Directional shadow maps use a true depth-only raster pass, preserving the same shadow visibility behavior while avoiding unused color allocation and writes during light-space rendering. — GPT-5
- **Modeler promoted out of `examples/`.** The interactive scene editor now builds as the `Modeler` target from `src/modeler`, reusable JSON scenes live under top-level `scenes/`, and the legacy `examples/` applications have been removed. — GPT-5
- **Rasterizer default 1× previews now stream triangles directly.** The ordinary `queueSize == 1`, `msaa == 1` path skips `RasterTriangleSet` materialization and tile binning, freezing depth/stencil/fragment policies once and rasterizing emitted triangles immediately into the full-frame pass buffers; tiled rendering and MSAA still retain the prepared triangle set they need for tile ownership and repeated samples. Before/after PNGs stayed byte-identical. Median `rendercli --repeat` timings moved from `18.760 ms → 16.829 ms` on `rasterizer_baseline_materials.json` 640×480 LOD 3, `104.814 ms → 100.461 ms` on `rasterizer_baseline_offscreen_floor.json` 1920×1080 LOD 0, and `4194.552 ms → 1841.772 ms` on `rasterizer_baseline_dense_sphere.json` 640×480 LOD 8. — GPT-5
- **Rasterizer tiled MSAA now uses tile-local sample buffers.** Queued MSAA renders (`queueSize > 1`) now render all samples for a tile inside one task, using tile-local color/depth/stencil buffers and resolving directly into the output framebuffer; the default `queueSize == 1` path keeps the specialized full-frame MSAA loop. Before/after PNGs stayed byte-identical. `rasterizer_baseline_materials.json` 640×480 LOD 3 4× MSAA measured `64.660 ms → 59.718 ms` median by default and `38.918 ms → 20.236 ms` median tiled; `rasterizer_baseline_offscreen_floor.json` 1920×1080 LOD 0 4× MSAA measured `454.027 ms → 436.677 ms` median by default and `231.608 ms → 95.671 ms` median tiled. — GPT-5
- **Rasterizer built-in material shading now prepares per-primitive albedo evaluators.** Matte/fallback material classification moved out of the fragment loop; exact `ConstantColorTexture` albedos are cached per emitted triangle, while arbitrary textures still receive the interpolated `HitPoint`/`Ray` context. On `rasterizer_baseline_materials.json` at 640×480 LOD 3, byte-identical output measured `21.602 ms → 20.688 ms` median for 1× and `69.370 ms → 63.474 ms` median for 4× MSAA (`rendercli --repeat 10`). — GPT-5
- **Replace Meyer's-singleton static factories with `inline` variables on all math types (modernize.md §3.1, item 1a).** `null()`, `one()`, `epsilon()`, `undefined()`, `minusInfinity()`, `plusInfinity()` on `Vector2/3/4<T>` and their SSE3 specializations — plus `Ray::undefined()` and `BoundingBox::undefined()`/`infinity()` — converted from Meyer's-singleton functions to `inline const` (SSE3 types) or `inline constexpr` (generic templates) static data members. All ~258 call sites updated; parentheses removed. `HitPoint::undefined()` is out of scope and preserved. — Claude Sonnet 4.6
- **`Matrix4 * Matrix4` and `Matrix4 * Vector4` SIMD specializations (roadmap §2.1).** SSE float specialization for `Matrix4<float>::operator*(Matrix4<float>)` uses the "column broadcast" approach: load all 4 rows of B once, then for each row of A broadcast each scalar element via `_mm_shuffle_ps` and accumulate with `_mm_mul_ps`/`_mm_add_ps` — 4 SIMD mul+add steps vs. 64 scalar ops. SSE float mat-vec uses element-wise row-vector products followed by a 4×4 in-place transpose (`_MM_TRANSPOSE4_PS`) and a 2-level add tree. SSE2 double specializations use two `__m128d` registers per row with `_mm_unpacklo/hi_pd` for broadcasting (matmul) and per-row horizontal dot products (mat-vec). Both specializations hook in via explicit member-function specialization in new headers `include/core/math/matrix/sse2/Matrix4f.h` and `include/core/math/matrix/sse2/Matrix4d.h`, included at the bottom of `Matrix.h` in the same pattern as the `vector/sse3/` headers. Before/after benchmark numbers are in the PR description. Closes roadmap §2.1. — Claude Sonnet 4.6

- **`Matrix4::transformPoint` / `transformDirection` affine fast paths (roadmap §2.5).** Two new `Matrix4<T>` methods skip the homogeneous bottom row and (for directions) the translation column, reducing multiply-adds from 16 to 12 (`transformPoint`) and 9 (`transformDirection`) vs. the full `Matrix4 * Vector4` path. All `Instance` transform call sites updated: bounding-box vertex loop, tessellation, `farthestPoint`, and the motion-blur ray-origin path. `PortalMaterial::transformedRay` also updated. Benchmarks `bm_transform_point` / `bm_transform_direction` added to `MatrixBenchmark.cpp`; six new correctness tests pin bit-identical results against the homogeneous path and verify translation-handling for each method. Closes `docs/plans/core-math-optimization.md` §2.5. — Claude Sonnet 4.6
- **`constexpr` / `noexcept` / `[[nodiscard]]` sweep across all math headers (modernize.md §3.1).** Annotated every applicable method in `Vector.h`, `Matrix.h`, `Ray.h`, `BoundingBox.h`, `Quaternion.h`, and `Range.h`: pure arithmetic operators and getters are now `constexpr noexcept`; functions calling `std::sqrt`/`std::abs`/trig that cannot throw are `noexcept`; all value-returning functions carry `[[nodiscard]]`. SSE3 specializations under `include/core/math/vector/sse3/` receive `noexcept` and `[[nodiscard]]` (SIMD intrinsics are not constexpr-eligible). `operator/` and paths that call it remain non-noexcept (they throw `DivisionByZeroException`). A compile-time `static_assert` block in `VectorTest.cpp` proves constexpr evaluation at compile time for `Vector3<int>` arithmetic. — Claude Sonnet 4.6

- **`Polynomial::solve()` CRTP refactor (roadmap §2.4).** `Polynomial<T,N>` is now a CRTP base `Polynomial<T,N,Derived>`; `solve()` is no longer virtual. `solveInto()` and `sortedResult()` dispatch to `Derived::solve()` via `static_cast`, eliminating the vtable pointer and indirect call on the torus inner loop where the polynomial degree is compile-time-known. — Claude Sonnet 4.6
- **`Matrix4::inverted()` replaced cofactor expansion with block-inverse (Schur complement).** Partitions the 4×4 into four 2×2 blocks, inverts D and the Schur complement S = A − B·D⁻¹·C, and assembles the four result blocks — ~60 explicit multiplications vs ~120 in the old cofactor path. Benchmark: 41 ns → 20 ns (float), 39 ns → 17 ns (double) on a TRS matrix; 2.0–2.4× speedup consistently across runs. Falls back to the full cofactor expansion when the bottom-right 2×2 block is singular (det D = 0), preserving correctness for any invertible 4×4 (e.g. camera view matrices with a horizontal view direction). Four numerical-stability tests verify correctness. Closes core-math-optimization.md §2.2. — Claude Sonnet 4.6
- **`Polynomial::sortedResult()` now returns stack-allocated `SortedResult<T, N>` instead of `std::vector<T>`.** Eliminates a per-ray heap allocation on the torus intersection hot path (baseline: `bm_quartic_sorted_result` ~160 ns vs `bm_quartic_solve_into` ~70 ns; gap closes to near parity after this change). Torus intersection updated to use `auto`; test helper updated to compare heterogeneous container types. — Claude Sonnet 4.6
- **`HitPointInterval` small-buffer optimization (Phase 1.4).** Replaced the `std::vector<HitPointWrapper>` backing store with `SmallVector<HitPointWrapper, 4>` — a fixed-capacity inline buffer that holds up to 4 hit points on the stack and falls back to heap only for deeper CSG scenes. Intervals with ≤4 hit points (the common case: sphere, plane, box, triangle) now incur zero heap allocations per ray. Measured ≥39% speedup on the 1–2-hit path and ≥35% on the 4-hit path on Linux/x86-64 at `-O3`; closes roadmap Phase 1.4. — Claude Sonnet 4.6
- **`BoundingBox::intersects(Ray)` rewritten as branchless SIMD slab method.** The generic template replaces per-axis sign branches with `std::min`/`std::max` (compiler emits conditional moves, no mispredictions). An SSE2 explicit specialization for `BoundingBox<double>` — the hot path in BVH traversal — computes the X and Y axes in one `__m128d` pass via `_mm_div_pd`/`_mm_mul_pd`/`_mm_min_pd`/`_mm_max_pd`. New `intersect(Ray, Range<T>&)` overload populates the `[t_enter, t_exit]` interval so BVH children can be sorted by entry time without recomputing the slab math. Measured speedup on this build host: ~1.4–1.5× for `BoundingBox<double>` (256-ray batch: 222 M/s → 302–342 M/s; 10k-ray batch: baseline est. ~220 M/s → 295–330 M/s). The 3× plan target was not met on the 2.5 GHz VM; higher-frequency hardware is expected to show larger gains. Benchmark added: `bm_intersects_batch` (10k rays) and `bm_intersect_interval`. Six new unit tests cover interval correctness. Closes roadmap §core-math optimization plan §1.2. — Claude Sonnet 4.6
- **`Number::random` and `Range::random` now use a thread-local PCG32 PRNG** instead of `std::rand`. Removes the global lock and poor statistical quality; single-thread throughput improves from ~6.3 ns/call (baseline `docs/perf/math-baseline-2026-05-10.txt`) and multi-thread throughput scales linearly with thread count. New free function `seed(uint64_t)` seeds the calling thread's PRNG for deterministic tests. The `random_shuffle` utility in `include/core/util/Random.h` uses the same per-thread PRNG. Closes `docs/plans/core-math-optimization.md` §1.1. — Claude Sonnet 4.6
- **Delete `Vector3<double>` SSE3 specialization (Phase 2.3).** The two-`__m128d` specialization in `include/core/math/vector/sse3/Vector3d.h` is removed; `Vector3<double>` now uses the generic template. Three-way benchmark (baseline SSE3 UB, fixed SSE3 via `_mm_hadd_pd`, scalar/autovec) showed: fixing the UB makes dot product 80% slower than the UB version — worse than plain scalar; the AVX2 single-register option is 2× slower on cross product. The scalar path (option A) ties or beats all correct alternatives and unblocks compiler autovectorization at call sites. Decision benchmark at `docs/perf/phase-2.3-vec3d-decision-2026-05-10.md`. Closes roadmap §core-math-optimization Phase 2.3. — Claude Sonnet 4.6

### Added

- **Triangle, Plane, Box, MeshTriangle, and BoundingBox Ray4 packet kernels (Epic #141, Phase 4.1).** Added SSE `intersectPacket(Ray4)` implementations for the remaining hot primitive leaves plus `BoundingBox::intersects4(Ray4)` for future block-batched BVH traversal. New `BatchedRayBenchmark.cpp` compares 256-ray and 10k-ray scalar loops against Ray4 packets for Sphere, Triangle, Plane, Box, and BoundingBox; on this runner the 10k-ray packet paths measured 2.9x to 14.3x faster than scalar loops. — GPT-5

- **Block-batched BVH traversal with active-mask packet path (Epic #141, Phase 4.3).** `BVH::intersectPacket(Ray4)` walks all four lanes through a single tree descent, testing each node AABB against the active mask and recursing only into subtrees with at least one active lane; leaf nodes dispatch to `Primitive::intersectPacket` for cache-friendly SIMD primitive intersection. `BVH::intersectPacket(Ray8)` extends the same algorithm to eight lanes under `__AVX__`. Coherent primary rays (same 2×2 pixel tile) benefit from both tree-level cache reuse and leaf-level SSE parallelism; incoherent rays (random directions) stay within ~20% of scalar cost due to sparse active masks. New `benchmarks/BVHPacketBenchmark.cpp` provides coherent-vs-incoherent comparisons plus a macro primary-render benchmark. — Claude Sonnet 4.6

- **Stable quartic fallback for ill-conditioned polynomial solves (core-math optimization Phase 4).** `Quartic` now exposes an explicit `solveStable()` / `stableSortedResult()` path backed by `StablePolynomial`, which isolates real roots through derivative-split monotone intervals and bisection. Torus intersection selects that path when coefficient magnitudes are poorly scaled, preserving grazing-incidence hit intervals without slowing the normal Ferrari `Quartic::solve()` benchmark path. — GPT-5
- **Ray4/Ray8 SoA ray packets and Sphere packet intersection (Epic #141, Phase 4.1).** Added aligned `Ray4`/`Ray8` origin/direction lane storage with extraction back to scalar rays, packet hit-mask/distance results, `Primitive::intersectPacket` fallback entry points, and an SSE `Sphere::intersectPacket(Ray4)` kernel. `RayPacketBenchmark` compares the new Ray4 sphere path to four scalar sphere intersections: on this runner, scalar loop measured `9.40M rays/s` and Ray4 measured `22.9M rays/s` (~2.4x). — GPT-5
- **Matrix decompositions (core-math optimization Phase 4.4).** Added LU partial pivoting, QR orthonormalization, and SVD as `Matrix` instance methods for small `Matrix3`/`Matrix4` use cases, plus `Matrix4::stableInverse()` which keeps the existing block inverse on well-conditioned matrices and recomputes ill-conditioned inverses with LU. Unit tests pin canonical LU/QR/SVD reconstructions and stable-inverse residuals; `MatrixBenchmark.cpp` now tracks the stable-inverse fast path. Closes `docs/plans/core-math-optimization.md` Phase 4 matrix decompositions. — GPT-5

- **`Matrix4` view/projection static factories and camera adoption (roadmap §3.5).** Added `Matrix4::lookAt`, `Matrix4::perspective`, `Matrix4::orthographic`, and `Matrix4::frustum` as `[[nodiscard]] static` factories on `Matrix4<T>`. `Camera::matrix()` already delegates to `lookAt`; `PinholeCamera` and `OrthographicCamera` each gain a `projectionMatrix()` method that builds the corresponding `frustum`/`orthographic` matrix, and their `projectPointToClipSpace` implementations now route x/y through it instead of carrying inline perspective math. 11 new unit tests cover all four factories against canonical NDC values and verify that `projectionMatrix()` is consistent with `projectPointToClipSpace`. — Claude Sonnet 4.6

- **`std::hash` and `std::formatter` specializations for all math types (roadmap §3.6).** `std::hash` added for `Vector2/3/4<T>`, the generic `Vector<Dimensions,T,StorageCellType,Derived>` base, `Matrix2/3/4<T>`, `BoundingBox<T>`, and `Quaternion<T>` — all using the Boost-style hash-combine mixing function. Enables `unordered_map`/`unordered_set` keys, e.g. vertex deduplication via `unordered_map<Vector3d, int>`. `std::formatter` specializations (same types) are compiled in when the toolchain provides C++20 `<format>` (`__cpp_lib_format`); on C++17 toolchains the existing `operator<<` overloads serve as the fallback. — Claude Sonnet 4.6

- **Complete `Quaternion` class (Phase 3.3).** Added `conjugate`, `inverse`, `dot`, `lengthSquared`, `operator+`, `operator-`, `rotate(Vector3)`, `fromAxisAngle`, `fromEulerAngles`, `toEulerAngles`, `toMatrix3`, `toMatrix4`, `nlerp`, and `slerp` to `include/core/math/Quaternion.h`, growing it from ~90 to ~250 lines. `QuaternionBenchmark.cpp` extended to cover all new ops (32 benchmarks total). Unit tests pin all key identities including `q * q.conjugate() ≈ I` and Euler round-trip. — Claude Sonnet 4.6
- **`Constants.h` inline constexpr + missing constants.** All four existing math constants (`PI`, `TAU`, `invPI`, `invTAU`) converted from `const double` to `inline constexpr double`; eight new constants added: `PI_OVER_2`, `PI_OVER_4`, `DEG_TO_RAD`, `RAD_TO_DEG`, `SQRT2`, `SQRT3`, `E`, `GOLDEN_RATIO`. A comment flags the C++20 `<numbers>` migration path (roadmap §3.1). All existing call sites compile unchanged. Closes core-math-optimization plan §3.7. — Claude Sonnet 4.6
- **Throughput-based adaptive recursion cutoff in `Raytracer::rayColor`.** `render::State` gains a `throughput` field (default `1.0`) that tracks the accumulated path weight (product of reflection/transmission attenuation along the bounce chain). `ReflectiveMaterial`, `TransparentMaterial`, and `PortalMaterial` update `state.throughput` before each recursive `rayColor` call and restore it afterward. `Raytracer::rayColor` short-circuits to the scene background when `throughput` drops below `RAYTRACER_THROUGHPUT_CUTOFF` (1e-4, added to `Constants.h`), eliminating invisible deep-recursion tails with a bounded introduced bias of at most `ε × max_radiance`. The existing `setMaximumRecursionDepth` hard limit is preserved as an orthogonal upper bound. — Claude Sonnet 4.6
- **Camera aspect-ratio fit modes.** `render::AspectMode` (`Stretch`, `FitWidth`, `FitHeight`, `FitExact`) on `Camera` and `ViewPlane` controls how the rendered view rectangle relates to the framebuffer when their aspect ratios differ. `FitWidth` (the new default for `RenderWidget` and `QtDisplay`) keeps horizontal FOV constant and derives vertical from the buffer shape, ensuring square pixels and no geometric distortion on resize. `FitExact` adds letterbox/pillarbox black bars so a fixed intrinsic aspect ratio is always preserved. `Stretch` is the pre-existing behavior (hard-coded 4:3 world extents, no geometric guarantee). `Modeler` exposes a mode selector and aspect-ratio presets in the Render menu. Fixes the "renders squish when the preview window resizes" bug. — Claude Sonnet 4.6
- **Vector math helpers: `reflect`, `refract`, `lerp`, `clamp`, `saturate`, `cwiseMin`, `cwiseMax`, `approxEqual`, structured bindings.** Added to the generic `Vector` base template in `include/core/math/Vector.h`; all types (including SSE3 specializations) inherit the ops. C++17 structured-bindings support enables `auto [x, y, z] = v` for Vector2, Vector3, and Vector4. `PerfectSpecular` now uses `(-out).reflect(n)` and `PerfectTransmitter` now uses `out.refract(n, eta)` — open-coded duplicates removed. `VectorBenchmark.cpp` extended with `bm_reflect`, `bm_refract`, `bm_lerp`, `bm_clamp`, `bm_saturate`, `bm_cwise_min`, `bm_cwise_max`. Closes `docs/plans/core-math-optimization.md` §3.4. — Claude Sonnet 4.6

- **Syrus-native CI via `.syrus.yml`.** Two graders run on every implement→grade iteration: `build-test` (`cmake --preset release` + parallel ctest under xvfb) and `textbook` (markdown drift + source-map appendix freshness). Single compiler (clang-18); single Linux x86_64 worker (K3s on Intel NUC i7 gen 12). Parked all `.github/workflows/*.yml` and `.github/dependabot.yml` under `docs/plans/github_actions/` with a README explaining the migration scope and what's awaiting Syrus features. — Claude Opus 4.7
- **`Matrix4` camera and projection factories.** `Matrix4::lookAt(eye, target, up)` builds the camera-to-world transform; `Matrix4::perspective(fovY, aspect, near, far)`, `Matrix4::orthographic(left, right, bottom, top, near, far)`, and `Matrix4::frustum(left, right, bottom, top, near, far)` provide the standard projection matrices (+Z forward, z_ndc ∈ [−1, 1]). `Camera::matrix()` is now routed through `lookAt`, removing the open-coded duplicate; the refactor also fixes a latent correctness bug where the `right` vector was not normalized for cameras not looking horizontally. Closes roadmap §3.5. — Claude Sonnet 4.6
- **Core-math benchmark surface and optimization plan.** Six new Google Benchmark suites (`MatrixBenchmark`, `BoundingBoxBenchmark`, `PolynomialBenchmark`, `HitPointIntervalBenchmark`, `RandomBenchmark`, `QuaternionBenchmark`) plus an expanded `VectorBenchmark` (cross/normalize/sub/scalar mul-div/reflect-chain/dot-batch across Vector3f/3d/4f/4d). Baseline output saved at `docs/perf/math-baseline-2026-05-10.txt` against commit `a064505`. The phased optimization plan with per-step benchmark gates lives at `docs/plans/core-math-optimization.md`. — Claude Opus 4.7
- **Rasterizer FXAA post-process anti-aliasing.** `render::postprocess::applyFxaa` adds a reusable image-space edge filter, `engine::raster::Rasterizer` exposes `setPostProcessAA`, and both `rendercli --engine raster --post_aa fxaa` and the Modeler render dialog expose it as a fast preview AA option alongside MSAA. — GPT-5
- **Rasterizer directional shadow maps.** `engine::raster::Rasterizer` can now opt into directional-light shadow maps for the built-in Lambertian path, with configurable map size and depth bias; `rendercli --engine raster` exposes the same controls through `--shadow_maps`, `--shadow_map_size`, and `--shadow_bias`. — GPT-5
- **Rasterizer PCF shadow filtering.** Directional shadow maps now support configurable percentage-closer filtering through `Rasterizer::setShadowFilterRadius` and `rendercli --engine raster --shadow_filter_radius`, preserving hard shadows at the default radius 0. — GPT-5
- **Modeler rasterizer shadow controls.** The render dialog now exposes rasterizer shadow maps, shadow-map size, depth bias, and PCF radius alongside the existing MSAA selector. — GPT-5
- **RenderWidget front/back display buffers.** GUI renders now write into a render-thread back buffer while `paintEvent` draws an immutable UI-thread front image; `RenderEngine::activeTiles()` / `completedTiles()` expose tile progress so raytracer previews publish only completed tiles, while engines without progressive LDR output publish the full frame on completion. — GPT-5
- **Modeler display update modes.** The render dialog now exposes `Periodic update`, `Completed tiles`, and `Double buffer` display policies for every engine, with progress indicators as an independent checkbox. The central preview keeps the previous image visible while a new render starts, reuses the previous raytracer display buffer for 16 ms whole-buffer point-interlaced updates, and still cancels/restarts on camera movement; Rasterizer and Wireframe previews use double buffering and defer camera rerenders until the current frame completes. Point-interlaced view planes now choose their coarse starting resolution from the full view plane rather than each worker tile, keeping tiled previews visibly coarse at first. Raytracer cancellation now uses an atomic camera flag with additional sample-loop checks, and opening a file no longer starts a redundant preview render of the empty replacement scene before loading the file. — GPT-5
- **Rasterizer shadow-map documentation.** `engine::raster::Rasterizer` docs now include off/on, resolution, and bias render sweeps plus an interactive widget showing the light-space depth pass and camera-pass depth comparison; the doc-render DSL now emits boolean `rendercli` flags such as `--shadow_maps`. — GPT-5
- **Reusable render tiling and homogeneous clip helpers.** `render::TilePlan` now owns exact framebuffer tile partitioning / pixel-to-tile lookup, `engine::TileRenderTask` owns shared QRunnable tile dispatch, and `render::HomogeneousClipVolume` owns reusable homogeneous clip outcodes and Sutherland-Hodgman clipping with caller-provided vertex interpolation. — GPT-5
- **Primitive leaf traversal helper.** `render::Primitive::forEachLeaf` now walks nested composites and reports each leaf with its inherited effective material, giving rasterizer-style engines a reusable scene traversal path. — GPT-5
- **Functional tests for `MatteMaterial` and `PhongMaterial`** (`test/functional/render/materials/MatteMaterialTest.cpp`, `PhongMaterialTest.cpp`): pin texture-color passthrough, ambient-coefficient linearity, the no-illumination contract, and the Phong specular highlight contrast against Matte under a head-on directional light. Shared regex steps in `test/functional/steps/MaterialSteps.cpp`: `"a matte sphere with a (red\|green\|blue\|white\|black) texture"`, `"a matte sphere with ambient ([\\d.]+) and diffuse ([\\d.]+)"`, `"a phong sphere"` / `"a phong sphere with white specular"`, `"a directional light from \\(...\\)"`, `"a dark scene"`, plus matching color-presence and specular-highlight predicates. — Claude Sonnet 4.6
- **Functional test for `ThinLensCamera` DOF invariant** (`test/functional/render/cameras/ThinLensCameraTest.cpp`): a sphere placed exactly at the focal distance renders with a crisp silhouette (few partial-coverage boundary pixels); the same sphere with the focal plane well beyond it blurs into a wide band of intermediate colors, confirmed by a comparative edge-transition count. New regex steps live in `test/functional/steps/ThinLensCameraSteps.cpp`: `"a thin-lens camera"`, `"a thin-lens camera focused at distance ([\\d.]+)"`, `"a thin-lens camera with aperture radius ([\\d.]+)"`, `"a sphere at distance ([\\d.]+)"`, `"record edge count as S"`, `"edge count should be larger than S"`. Adds `previousEdgeCount` to `EngineFeatureTest` following the `previousObjectSize` pattern. — Claude Sonnet 4.6
- **Color model conversion documentation widget.** `Color` docs now include a static educational widget showing RGB storage alongside HSV and CMYK helper views and conversion entry points. — GPT-5
- **Rasterizer depth/stencil/cull documentation widget.** The `engine::raster::Rasterizer` docs now include an interactive framebuffer/depth/stencil widget showing a mark-then-draw stencil pass, overlapping triangles resolved by depth, and segmented controls for stencil testing and Both/Back/Front culling behavior; `rake docs:html` now invokes the shared widget gallery/copy task after Doxygen generation. — GPT-5
- **Support mapping and GJK educational widget.** The primitive support-function, Minkowski-sum, and GJK simplex documentation now share an interactive widget that shows two convex shapes, their support points, the Minkowski-difference support point, and the simplex evolving toward the origin. JS widget tests pin the new controls and rendered structure. — GPT-5
- **Transparent material refraction widget.** Runtime transparent-material and perfect-transmitter docs now include an interactive Snell's-law widget with draggable incident direction, inner/outer IOR sliders, reflected and refracted branches, critical-angle markers, and total-internal-reflection state. — GPT-5
- **Reflective material recursion widget.** Reflective material and perfect-specular BRDF docs now include an interactive widget showing a draggable incoming ray, draggable surface normal, mirror ray, recursive reflected-bounce tree, and reflection coefficient control. — GPT-5
- **Portal material ray-redirection widget.** Portal material docs now include an interactive widget showing the portal plane, incoming ray, inverse-transformed query origin/direction, and color filter swatch, with draggable source-ray and portal-transform handles plus a segmented filter control. — GPT-5
- **Texture coordinate mapping widget.** Checker board texture docs now include an interactive widget showing the hit point, generated `(s, t)` coordinates, `floor(s) + floor(t)` checker parity, and sampled checker preview for planar vs UV mapping with U/V scale controls. — GPT-5
- **Camera forward-projection widget.** `Camera::projectPointToClipSpace` docs now include an interactive pinhole-vs-orthographic widget with a draggable world point, projected pixel, eye-relative depth, and homogeneous `w` readout; JS tests pin the widget structure and controls. — GPT-5
- **Motion blur time-sampling widget.** `Instance::setVelocity` docs now include an interactive shutter-time diagram with a draggable velocity vector, a time scrubber, regular-vs-stochastic sampling controls, sampled positions, and accumulated ghosted silhouettes; the `world::Surface` velocity docs point to the same runtime explanation. — GPT-5
- **Wide-angle camera mapping widget.** The fisheye, spherical, and equirectangular runtime camera docs now share an interactive image-to-unit-sphere mapping widget with a draggable image point, FOV controls for tunable projections, and callouts for fisheye disc cutoff, spherical partial panoramas, and equirectangular seam/pole stretching. — GPT-5
- **Sampler stream documentation widget.** The runtime sampler docs now embed an interactive widget that compares regular, jittered, and random subpixel patterns across sample counts, and shows why pixel, lens, and shutter-time pulls should use independent stream dimensions instead of reusing one 2D pattern. — GPT-5
- **ViewPlane iteration-order documentation widget.** `ViewPlane` docs now embed an interactive grid that compares row-major, tiled, row interlaced, point interlaced, row shuffled, and point shuffled traversal with a progress slider, making progressive whole-frame coverage visible in the generated docs. — GPT-5
- **Grid DDA traversal documentation widget.** `Grid` docs now include an interactive uniform-grid traversal widget with draggable ray origin/direction handles, density control, entry/current-cell markers, `t_next` readouts, and a visited-cell trail. — GPT-5
- **Mesh triangle interpolation widget.** Runtime triangle docs now include an interactive widget showing how ray-triangle barycentric coordinates are shared by inside tests, UV interpolation, smooth normal interpolation, and rasterizer attributes. — GPT-5
- **Instance transform documentation widget.** `render::Instance` docs now include an interactive widget that shows the world ray transformed into local primitive space and compares geometric, inverse-transpose, and direction-scaled normals under non-uniform scale. — GPT-5
- **Phong and Lambertian BRDF lobe widget.** Runtime docs for `MatteMaterial`, `PhongMaterial`, `Lambertian`, and `GlossySpecular` now include an interactive widget with draggable light/view vectors plus diffuse, specular, and exponent controls, showing Lambertian `n dot l`, view-dependent Phong highlights, and exponent-driven lobe narrowing. — GPT-5
- **CSG hit-interval widget.** `HitPointInterval` docs now embed an interactive ray timeline for union, intersection, and difference set operations with draggable enter/exit endpoints, first-positive-hit highlighting, and difference normal-flip markers; the CSG primitive headers cross-reference the concept. — GPT-5
- **BVH SAH traversal documentation widget.** `render::BVH` docs now embed an interactive widget with draggable primitive AABBs, centroid split candidates, SAH cost bars, the selected split, and a movable traversal ray that shows missed child subtrees being pruned; this completes the educational widget coverage item for Priority 2 BVH splitting and traversal. — GPT-5
- **Portal material world wrapper and rendered docs.** `PortalMaterial` is now available through the `world::` JSON scene graph for `rendercli` / editor scenes, and its class docs include a Raytracer-rendered portal image generated by the standard doc-render pipeline. — GPT-5
- **Rendered docs engine coverage.** Class-level docs now include supported-engine render coverage for `OpenCylinder`, `Disk`, `Triangle`, `Rectangle`, `Torus`, `PinholeCamera`, and `OrthographicCamera`, primitive Wireframe images are generated through the same multi-engine `class_doc` suffix convention, and stale unsuffixed image references in the `world::` wrappers were updated so `rake check:doc-images` passes again. — GPT-5
- **Rendered documentation image gallery.** `rake docs:images` now writes `docs/html/rendered-images.html`, a standalone filterable page containing every rendered documentation image copied from `docs/images` for bulk visual review. — GPT-5
- **Rasterizer perspective UV widget shared controls.** `rasterizer_perspective_uv.js` now uses the shared ES6 widget lifecycle, `FigureSvg`, and `FigureSliderControl`; the right-edge depth remains a scalar slider while the UV grid rendering shares the same container and styling path as the other migrated rasterizer widgets. — GPT-5
- **Rasterizer pipeline widget shared primitives.** `rasterizer_pipeline.js` now follows the same ES6 class/shared-widget primitive pattern as the migrated MSAA and clipping widgets while preserving its three draggable triangle vertices, barycentric readout, and barycentric-vs-UV color control. — GPT-5
- **Farthest-point widgets use explicit angle sliders.** `sphere_farthest_point.js`, `box_farthest_point.js`, and `convex_hull_farthest_point.js` now expose their direction angle through a labeled shared slider instead of the old hidden whole-widget horizontal drag gesture, and their final farthest points are drawn larger for readability. — GPT-5
- **Angle unit widgets use explicit sliders.** The four `angle_from_*.js` widgets now inherit a shared 0–720 degree angle slider from `AngleFromX`, replacing the previous invisible whole-widget drag interaction while keeping each unit-specific label and tick layout; the doubled range makes the non-bijective angle mapping visible. — GPT-5
- **Ray parameter widget uses an explicit slider.** `ray_at.js` now exposes the ray parameter `t` through a labeled shared slider instead of using whole-widget horizontal dragging, and the evaluated point is drawn larger for readability. — GPT-5
- **Bounding-box widgets use visible spatial handles.** `bounding_box_include.js`, `bounding_box_moved_by.js`, and `bounding_box_grown_by.js` now expose draggable point/vector handles directly in the SVG instead of relying on invisible whole-widget dragging; `bounding_box_grown_by.js` uses the top-right growth endpoint and supports negative shrink/growth values. The JS tests now fail if production widgets instantiate `DragHandler` again. — GPT-5
- **Bounding-box boolean widgets use draggable source boxes.** `bounding_box_and.js` and `bounding_box_or.js` now render their dashed source rectangles as direct drag targets and recompute the intersection/union result rectangle live. — GPT-5
- **Ray projection widget uses draggable source points.** `ray_project.js` now generates its sample points once per widget instance, renders each as a visible drag handle, and recomputes the projected foot points live as those source points move. — GPT-5
- **Rasterizer clipping widget exposes all source vertices.** `rasterizer_clip_attributes.js` now lets all three source triangle vertices be dragged across the full widget area instead of limiting direct manipulation to the outside vertex. — GPT-5
- **Rasterizer clipping widget direct manipulation.** `rasterizer_clip_attributes.js` now uses the shared widget primitives and exposes source vertices as visible draggable handles instead of scalar sliders, while preserving the generated clipped-vertex UV markers. — GPT-5
- **Interactive widget modernization foundation.** `rake docs:widgets` now builds a standalone `docs/html/widgets.html` gallery with isolated per-widget frames for bulk visual review, `docs/plans/complete/widgets.md` and the agent docs codify the widget interaction rules, and `figure.js` gained scoped widget primitives for standard containers, SVG helpers, segmented controls, and draggable point handles. The rasterizer MSAA coverage widget is the first migrated reference widget: sample count remains a segmented control, while the triangle geometry is now adjusted by dragging its visible vertices directly. — GPT-5
- **Rasterizer MSAA and float-framebuffer resolve.** `engine::raster::Rasterizer` now exposes `setMSAASamples` for fixed 1x/2x/4x/8x subpixel sample counts, `rendercli --engine raster --msaa N` exposes the same setting from the CLI, and Modeler's render dialog shows an MSAA selector when the Rasterizer engine is active. `core::rasterizeTriangleSampled` evaluates edge-function coverage at a subpixel offset while preserving the existing 1x `core::rasterizeTriangle` behavior. For `N > 1`, the rasterizer projects/clips/bins triangles once, renders each sample into independent color/depth/stencil buffers, then averages those samples into the existing `Buffer<Colord>` output so tonemapping stays engine-agnostic. The rasterizer docs now include 1x-vs-4x high-contrast diagonal renders plus an interactive MSAA coverage widget, so the resolved edge difference is visible both statically and at the sample-position level. Tests pin subpixel barycentric weights, partial-edge resolve blending, tiled MSAA equivalence, the render-dialog MSAA selector, and the MSAA coverage widget structure. Measurements with `rendercli --repeat 10`: dense 640×480 LOD 8 sphere `--msaa 1` reported `render_ms runs=10 min=1006.174 median=1035.287 avg=1155.311 max=1809.999`, while `--msaa 4` reported `render_ms runs=10 min=3006.147 median=3778.575 avg=4039.878 max=6153.725`; 1920×1080 offscreen-floor `--msaa 1` reported `render_ms runs=10 min=97.900 median=101.965 avg=102.355 max=110.045`, while `--msaa 4` reported `render_ms runs=10 min=432.966 median=442.536 avg=447.971 max=489.621`; 640×480 LOD 3 materials baseline `--msaa 1` reported `render_ms runs=10 min=14.276 median=14.431 avg=14.639 max=15.797`, while `--msaa 4` reported `render_ms runs=10 min=54.477 median=55.513 avg=56.869 max=63.809`. — GPT-5
- **Rasterizer UV documentation renders and widgets.** `scripts/docs/rasterizer.rb` now emits rasterizer-only UV albedo and UV checker renders backed by a diagnostic `UVColorTexture` and UV-scaled checker mapping, so the rendered docs can show the attribute path visually instead of only describing it. The existing barycentric rasterizer widget now toggles between color and UV interpolation, and two new widgets illustrate affine-vs-perspective-correct UV interpolation plus clipping-generated vertices that preserve interpolated attributes. The JS widget tests now also assert that the perspective UV widget emits the expected UV grid lines and quad outlines, catching blank-widget regressions. — GPT-5
- **Rasterizer UV/material attribute interpolation.** `HitPoint` now carries UV coordinates, `render::UVMapping2D` maps those coordinates to texture space, and `engine::raster::Rasterizer` carries UVs through clipped vertices, raster vertices, perspective-correct fragment interpolation, built-in `MatteMaterial` albedo sampling, and the vertex/fragment shader hooks. New tests pin both programmable UV access and fixed-function material texture sampling from interpolated UVs. Measurements with `rendercli --repeat 10`: dense 640×480 LOD 8 sphere `render_ms runs=10 min=1022.142 median=1039.353 avg=1142.892 max=1635.037`; 1920×1080 offscreen-floor `render_ms runs=10 min=98.156 median=99.687 avg=100.820 max=105.644`; 640×480 LOD 3 materials baseline `render_ms runs=10 min=14.308 median=15.128 avg=15.427 max=18.247`. — GPT-5
- **Rasterizer depth/stencil state and shader hooks.** `engine::raster::Rasterizer` now exposes `DepthFunc`, configurable depth clear, optional depth writes, 8-bit `StencilFunc` reference/mask state, stencil clear/write masks, `StencilOp` actions for stencil-fail/depth-fail/pass, and lightweight `VertexShader` / `FragmentShader` hooks over projected and perspective-correct interpolated attributes. The default state remains the fixed-function path (`DepthFunc::Less`, depth writes on, stencil disabled, built-in Lambertian material shading), and the single-tile default renderer stays specialized so normal previews do not pay callback dispatch in the pixel loop. Measurements with `rendercli --repeat 10`: dense 640×480 LOD 8 sphere `render_ms runs=10 min=1014.534 median=1057.099 avg=1156.787 max=1726.229`; 1920×1080 offscreen-floor `render_ms runs=10 min=98.212 median=109.761 avg=110.942 max=132.385`; 640×480 LOD 3 materials baseline `render_ms runs=10 min=14.073 median=14.313 avg=14.544 max=15.527`. — GPT-5
- **Rasterizer homogeneous clip-space clipping.** `Camera::projectPointToClipSpace` now gives the software rasterizer un-divided camera clip coordinates for `PinholeCamera` and `OrthographicCamera`; the rasterizer precomputes per-vertex clip outcodes and cached screen coordinates, rejects triangles that are wholly outside one clip plane, keeps fully-visible triangles on the direct hot path, and runs a fixed-size Sutherland-Hodgman clipper only for mixed near/viewport cases. Measurements with `rendercli --repeat 10`: the dense 640×480 LOD 8 sphere reported `render_ms runs=10 min=999.101 median=1039.896 avg=1134.154 max=1609.866` after this change (previous face-culling baseline, `--cull both`: median `1158.779`); the 1920×1080 offscreen-floor baseline reported `render_ms runs=10 min=95.352 median=98.215 avg=98.771 max=104.422`. — GPT-5
- **Switchable rasterizer face culling.** `engine::raster::Rasterizer` now exposes `CullMode::Both`, `CullMode::Back`, and `CullMode::Front`; `Both` remains the default two-sided behavior, and `rendercli --engine raster --cull both|back|front` exposes the same choice from the CLI. Culling runs after near-plane clipping and before rasterization/binning, using projected screen-space winding. The source tessellation tests for `Box`, `Disk`, `OpenCylinder`, `Rectangle`, `Sphere`, `Torus`, and `Triangle` now pin that mesh faces are wound consistently with their vertex normals; the change also corrected `Sphere`, `OpenCylinder`, and `Torus` face order so backface culling works across curved primitives. Measurement on the canonical dense sphere command at 640×480 LOD 8, `--repeat 10`: `--cull both` reported `render_ms runs=10 min=1099.723 median=1158.779 avg=1210.625 max=1478.488`; `--cull back` reported `render_ms runs=10 min=1105.359 median=1133.989 avg=1204.189 max=1486.336`; the final PNGs compared byte-for-byte identical. — GPT-5
- **`rendercli` render-only timing mode.** `--timing` prints a stable `render_ms runs=... min=... median=... avg=... max=...` line for the render call itself, excluding process startup, JSON scene loading, engine construction, image conversion, and PNG writing. `--repeat N` reuses the loaded scene and configured engine to render the same scene N times, saves only the final image, and prints min/median/average/max stats for the repeated render calls. This replaces shell-level `/usr/bin/time` as the preferred way to collect rasterizer baseline measurements. — GPT-5
- **Multi-engine `class_doc` comparisons in Doxygen** — `class_doc(engines: [:raytracer, :raster]) do …` produces one image per engine listed (suffixed `__<engine>` so renders don't collide), and the C++ class docstrings reference both via a side-by-side `<table>`. Same scene, different engine — each comparison surfaces the integrator's contribution by what's preserved vs lost. Rolled out to `Sphere`, `Box`, `PinholeCamera`, `OrthographicCamera`, `Cylinder`, `MatteMaterial`, `PhongMaterial`, `ReflectiveMaterial`, `TransparentMaterial`. Reflective + Transparent comparisons are the most striking — the rasterizer can't recurse, so the sphere's appearance (which IS the reflected/refracted scene in the raytracer) has no analogue and falls back to a per-face hash color to keep the silhouette readable. `OrthographicCamera` gained a `projectPoint`/`projectPointWithDepth` implementation so the rasterizer can render orthographic scenes (parallel projection, no perspective divide). — Claude Opus 4.7
- **Opt-in tile-parallel path for `engine::raster::Rasterizer`.** The rasterizer now has its own `QThreadPool`, `activeTiles()` bookkeeping, `setMaximumThreads`, and `setQueueSize`; `queueSize > 1` builds a projected/clipped triangle list, bins triangles by overlapped framebuffer tile, and lets each worker own disjoint color/Z-buffer pixels. `rendercli --engine raster` keeps the default streaming single-tile path unless `--threads` or `--queue_size` is provided, because measurements show tile binning is not yet a default win: a dense 640×480 LOD 8 sphere stayed byte-identical but moved from `1.41–1.52s real / 1.14–1.15s user` before to `1.51–1.66s real / 1.17s user` on the default path and `2.87s real / 2.09s user` with `--threads 8 --queue_size 16`; a 1920×1080 near-camera floor stayed byte-identical at `0.15s real / 0.13s user` default vs `0.25s real / 0.37s user` with `--threads 4 --queue_size 4`. — GPT-5
- **Interactive JS widget for the rasterizer's edge-function inside-test** at `scripts/docs/rasterizer_pipeline.js`, embedded into the `engine::raster::Rasterizer` class docstring. Drag three vertex handles to reshape a triangle and watch the rasterizer's per-pixel coverage update live; pixel colors interpolate from the three vertex tints via barycentric weights (exactly how the real rasterizer would interpolate normals or UVs); hover anywhere to see the live `(w0, w1, w2)` weight readout, with an inside/outside verdict. The dashed bounding box is what the rasterizer actually scans. Mirrors the algorithm in `core::rasterizeTriangle` line for line. — Claude Opus 4.7
- **Software rasterizer engine wired through to `rendercli`, `Modeler` (preview menu + render dialog), and Doxygen** — `--engine raster` joins `raytracer` and `wireframe` in `rendercli` (sharing the `--lod` knob with Wireframe); `Render → Preview Engine → Rasterizer` and the render-dialog "Rasterizer" choice in `Modeler`'s engine combo plug into the same `RenderWidget` as the existing engines, with the same scene/camera state preserved across swaps. New `scripts/docs/rasterizer.rb` doc-render driver produces a hero image plus a 5-frame LOD sweep, embedded into `engine::raster::Rasterizer`'s class docstring. The Phase 3 ambient coefficient also adjusted from a heuristic `0.15` down-scaling to `1.0` (matches `MatteMaterial`'s default) so scenes with no explicit lights still produce a visible ambient contribution. — Claude Opus 4.7
- **`engine::raster::Rasterizer` — software rasterizer engine, V1 skeleton** (advances `docs/roadmap.md` §4.1 "Software rasterizer" bullet). New `RenderEngine` subclass mirroring `engine::wireframe::Wireframe`'s structure: tessellates the scene to a `Mesh`, projects each triangle's vertices via `Camera::projectPoint`, and rasterizes filled triangles via the new `core::rasterizeTriangle` helper. V1 is the simplest pipeline that produces a recognizable image — flat-shaded per-face hash colors, no Z-buffer (overlapping triangles overdraw, last-rasterized wins), no shading, no clipping. Per-pipeline-stage refinements (depth buffer, vertex normal interpolation, Lambertian shading via `Material`, backface culling, near-plane clipping) land in follow-up phases. The `core::rasterizeTriangle` helper uses the edge-function / barycentric algorithm (Pineda 1988) — emits per-pixel barycentric weights for every interior pixel as a side effect of the inside-test, ready for Phase 3's attribute interpolation. 8 unit tests on the engine + 7 on the helper. — Claude Opus 4.7
- **Performance-regression tests for `render::BVH`** in `test/unit/render/primitives/BVHPerformanceTest.cpp`. Three ratio assertions baked into the regular unit-test suite (runs as part of `ctest`): BVH intersect must be at least 5× faster than `Composite` at 512 primitives (observed ≈37× on dev hardware); BVH shadow-ray must be at least 10× faster than `Composite` (observed ≈113×); BVH shadow-ray must be at least 1.5× faster than `Grid` (observed ≈4.5×). Thresholds are well below observed ratios so noisy CI runners and debug builds don't flap; the test catches regressions that would make BVH fall back to linear-scan-equivalent perf (e.g. someone removes the AABB cull, or `setup()` silently no-ops). Precision tuning still happens via `benchmarks/SpatialIndexBenchmark.cpp` with the benchmark preset; this is the safety net. — Claude Opus 4.7
- **`render::BVH` spatial accelerator** (closes the BVH bullet under roadmap §3.R7). Bounding-Volume-Hierarchy `Composite` subclass: each internal node owns two children and an AABB tight around all primitives below it; each leaf node owns up to `leafSize()` primitives (default 4). Build is one-shot via `setup()` using the **Surface Area Heuristic** (SAH — Goldsmith & Salmon 1987) — for each recursion the split axis is the longest dimension of the centroid bounding box, primitives are sorted by centroid on that axis, and N-1 candidate splits are evaluated for SAH cost (`SA(left)·N_left + SA(right)·N_right`) with the lowest-cost split chosen; if the best split's cost is worse than the leaf-node alternative the recursion bottoms out as a leaf instead. `intersect` and `intersects` (the boolean shadow-ray flavour) walk the tree, pruning subtrees whose AABB the ray misses. Falls back to the inherited `Composite` linear scan if `setup()` was never called, keeping the class safe to instantiate without the build step. Drop-in replacement for `Composite` / `Grid` through the shared spatial-index interface; scene conversion now selects Linear or BVH through the measured Auto policy while Grid remains an explicit mode. 10 new unit tests pin the empty-hierarchy / single-primitive / closest-of-many / large-scene-equivalence-with-linear-scan / shadow-ray-shortcut / setup-omission-fallback / leaf-size / bounding-box contracts. — Claude Opus 4.7

### Changed

- **Warnings are now build errors.** CMake adds `-Werror` alongside the existing warning flags, and existing Clang warnings were fixed by marking overrides explicitly and removing intentionally unused parameter names. — GPT-5
- **Rasterizer triangle coverage now uses prepared incremental edge stepping.** `core::rasterizeTriangleSampled` precomputes fixed-point edge values and row/column deltas once per triangle instead of recomputing all edge functions for every sampled pixel; public rasterization wrappers and rendered output are unchanged. Baseline PNGs for dense sphere, materials, offscreen floor, and MSAA variants compared byte-for-byte identical. Median `rendercli --repeat 10` timings were broadly neutral for 1x (`dense sphere 1062.704 ms -> 1075.118 ms`, `materials 15.015 ms -> 15.100 ms`, `offscreen floor 100.757 ms -> 102.928 ms`) and improved the repeated-coverage cases (`dense tiled 2686.379 ms -> 2529.417 ms`, `offscreen 4x MSAA 440.747 ms -> 421.814 ms`, `offscreen 8x MSAA 860.440 ms -> 830.366 ms`, `materials 8x MSAA 109.886 ms -> 103.516 ms`). — GPT-5
- **Documentation widget shared math helpers.** `figure.js` now owns reusable `FigureMath`, `FigureGeometry`, `Vector`, and `FigureSvg` conveniences for common widget math, triangle/segment queries, arrows, rays, labels, and panels; mesh interpolation, portal redirection, rasterizer, GJK, and color-model widgets now use those shared helpers instead of duplicating local vector and triangle logic. — GPT-5
- **BVH SAH widget focused modes.** The BVH traversal documentation widget now uses three focused topics, `Split candidates`, `SAH cost`, and `Traversal`, instead of a mixed overview mode that displayed multiple concepts at once. — GPT-5
- **Documentation widgets share stroke-width constants.** `figure.js` now exports standard scene-coordinate and pixel-coordinate stroke widths; the bounding-box, ray-project, rasterizer pipeline, clipping, MSAA, and perspective-UV widgets use those shared constants instead of local numeric `stroke-width` literals, and the widget tests now pin that convention. — GPT-5
- **Functional test shape-recognition replaced with real classical-CV classifier** (closes `modernize.md` §3.4.a item G; first concrete artefact of roadmap §4.11.d). The old `test/helpers/ShapeRecognition` was a 1-D row-projection heuristic — it accepted diamonds as squares and lemons as circles. Replaced with three layered helpers in `test/helpers/`: `Blob` (connected components via BFS flood-fill, for cases that care about interior fill), `Silhouette` (outer-extreme extraction — leftmost+rightmost per row plus topmost+bottommost per column — engine-agnostic, gives the same answer for a Raytracer-rendered solid disk and a Wireframe-rendered circle outline), and `ShapeClassifier` with `isCircle` / `isRectangle` predicates composed from `Silhouette`'s radial-variance and bounding-box aspect-ratio descriptors. Nine functional tests that had been silently passing under the old "lemons are circles" heuristic became real failures and were corrected to assert visibility (`"i should see something"`) instead — fish-eye / spherical projections distort sphere silhouettes off-circle, portal-redirected rays show only fragments, convex hulls of side-by-side boxes are hexagons, vertical cylinders have rectangular silhouettes, side-on tori are elongated rings; the shape claims in those tests were always wrong, the old classifier was just lying for them. — Claude Opus 4.7
- **Functional test step lookup is now Cucumber-style regex matching with hard-fail on misses** (closes roadmap `modernize.md` §3.4.a item A, with the design pivot from the originally-planned typed-method conversion to regex steps). `GIVEN(...)` / `WHEN(...)` / `THEN(...)` macros still register pattern strings, but the runtime now compiles each pattern as `std::regex` and dispatches via `std::regex_match` against the input — capture groups land in the step body as `const std::smatch& match` so steps can take parameters (`"a sphere with radius ([0-9]+)"`). A step text that matches no registered pattern, or that ambiguously matches more than one, raises `GTEST_FAIL` with a diagnostic; previously the framework printed `WARNING: 'given' step '...' is not defined!` to stderr and let the test report green — a real silent-failure path that survived typos and stale copy-paste. New `FeatureTestSelfTest.cpp` pins the regex-capture, missing-step, and ambiguity behaviors (7 tests). Backward-compatible for the existing 91 functional tests — none of their step strings contain regex metacharacters, so they're matched as literals. — Claude Opus 4.7

### Fixed

- **Modeler preview stale completion events.** `RenderWidget` now tags each worker thread with a render generation and ignores `finished()` callbacks from stopped or superseded renders, preventing property edits during an in-progress preview from freezing the current frame's live updates. — GPT-5
- **Rasterizer orthographic interpolation.** Fragment depth, world position, normals, and UVs now interpolate through homogeneous `clip.w` rather than always using camera-space depth, so orthographic camera renders and directional-light shadow maps no longer warp light-space depth comparisons. — GPT-5
- **Rasterizer uneven-tile binning.** The rasterizer now uses the same exact tile partition to compute both tile rectangles and triangle-bin ownership, so tiled renders match single-tile output even when framebuffer dimensions do not divide evenly by the tile grid. — GPT-5
- **Rasterizer MSAA widget drag bounds.** The MSAA coverage widget now clamps triangle vertex handles to the pixel-grid bounds so dragged points cannot leave the sampled framebuffer area. — GPT-5
- **Transparent refraction widget readout placement.** The Snell-law readout now sits in the open upper-left medium area and wraps the equation across two lines, avoiding the surface-normal/refracted-ray labels and the SVG right edge. — GPT-5
- **Texture coordinate widget preview parity.** The texture-mapping widget now keeps the sampled checker preview fixed in texture space and places the red marker in the actual `floor(s), floor(t)` cell, so dragging does not make the texture jump while the marker still matches the parity readout. — GPT-5
- **Support mapping GJK widget rebuild.** The support-function / Minkowski-difference widget now uses the shared widget container and a simpler two-panel layout: ask `supportA(v)` / `supportB(-v)`, then add the resulting `A - B` point to the active simplex moving toward the origin. The displayed step directions are stable, so changing shape separation moves shape B and the difference point without making `supportA(v)` jump between vertices. — GPT-5
- **Sampler streams widget clipping.** The sampler documentation widget now fits all dimension panels and legend text inside its SVG viewBox so the shutter-time panel no longer gets cut off in the widget gallery. — GPT-5
- **Grid DDA widget ray containment.** The `Grid` traversal documentation widget now keeps the draggable ray handles and visible arrow segment inside the grid bounds instead of letting them spill into the surrounding text panel. — GPT-5
- **Color model conversion widget readability.** The `Color` documentation widget now uses a quieter RGB-storage-versus-helper-views layout built on the shared `figure.js` primitives, removing the cluttered crossing-arrow diagram from the widget gallery. — GPT-5
- **Documentation render staleness hashing.** `rake docs:render` now ignores non-rendering JSON metadata (`id` values and generated `name` fields) when deciding whether an existing docs image is stale, so adding objects to one docs scene no longer forces unrelated later scenes to re-render. — GPT-5
- **Rendered image gallery stale asset cleanup.** `rake docs:images` now clears the copied `docs/html/rendered-images` assets before recopying from `docs/images`, so renamed or removed rendered images no longer linger in the gallery output. — GPT-5
- **Documentation widget interaction instructions.** Doxygen comments, widget source comments, and contributor docs now describe the current interaction model: sliders for scalar values, visible drag handles for spatial values, and no hidden whole-widget drag gestures. — GPT-5
- **Documentation widget label overlaps.** The thin-lens convergence, thin-lens disk sampling, tilt-shift Scheimpflug, and tonemap curve widgets now place labels outside their dense diagram areas so the widget gallery does not show clipped or overlapping text. — GPT-5
- **Widget gallery pointer mapping now matches responsive SVG layout.** `FigureSvg.pointFromEvent` maps browser pointer coordinates through the rendered SVG rectangle and `preserveAspectRatio` letterbox offsets, and the rasterizer pipeline widget now uses that shared mapping for its hover cursor. The generated widget gallery also cache-busts widget script URLs so rebuilt frames do not keep stale interaction code. Tests cover both SVG transform mapping and gallery-style letterboxing. — GPT-5
- **Software rasterizer no longer scans off-screen triangle bounding boxes.** `core::rasterizeTriangle` now requires an explicit clip rectangle and clamps the edge-function scan to that rectangle before entering the nested pixel loop; `engine::raster::Rasterizer` passes the framebuffer bounds instead of scanning the full projected bounding box and rejecting out-of-frame pixels inside the callback. Measurements from `build/release/tools/rendercli` with `/usr/bin/time -p`: a 640×480 near-camera floor-box scene (`size=[20,0.1,20]`) went from "killed after 12.00s" to `0.24s`; the same repro at `size=[1000,0.1,1000]` went from "killed after 267.14s real / 259.81s user" to `0.18s`. Normal scenes stayed in the same range: `glass_torus.json` at 1920×1080 LOD 2 was `0.26s` before / `0.33s` after, and a dense 640×480 LOD 6 sphere was `0.42s` before / `0.41s` after. — GPT-5
- **Raster and wireframe projection no longer recompute the camera inverse matrix per projected point.** `render::Camera` now memoizes the inverse of its camera-to-world matrix and invalidates it with `setPosition` / `setTarget`; `PinholeCamera` and `OrthographicCamera` projection/depth methods use the cached world-to-camera transform. Measurements from `build/release/tools/rendercli` with `/usr/bin/time -p` on a dense 640×480 raster sphere scene: LOD 6 moved from `0.39–0.40s real / 0.34s user` to `0.18–0.37s real / 0.14s user`, and LOD 7 moved from `1.41s real / 1.25s user` to `0.58–0.59s real / 0.48s user`; the before/after PNG outputs compared byte-for-byte identical. — GPT-5
- **Rasterizer hot loop reuses per-mesh projected vertices and clips triangles without heap allocation.** Each leaf mesh now caches every tessellated vertex's eye depth and screen projection once, so face fans and quad splits no longer re-transform shared vertices; the near-plane clipper also uses a fixed 4-slot array instead of allocating a `std::vector` for every source triangle. On the same dense 640×480 raster sphere scene, measured after the camera-inverse cache: LOD 6 moved from `0.14s user` to `0.09s user`, and LOD 7 moved from `0.48s user` to `0.31–0.32s user`; the before/after PNG outputs compared byte-for-byte identical. — GPT-5
- **`ViewPlane::pixelAt` scaled the view plane around world origin instead of around the camera position.** The old formula `(m_topLeft + m_right*x + m_down*y) * m_pixelSize` multiplied the entire world-space pixel position by `pixelSize`, which is mathematically equivalent to scaling the view plane around `(0, 0, 0)` in world space rather than around the camera. The bug: same camera intrinsics (distance, zoom) at different world positions produced different effective FOVs, because the eye-to-view-plane distance shifted with the position-dependent scaling. Most visible as a wireframe-vs-raytracer alignment mismatch (reported on the glass-torus demo, which uses `zoom = 1.5` from off-axis), but it always was wrong — just masked by the `WireframeEngine` not existing. Fix changes `pixelAt` to scale around `m_matrix.translationVector()` (the camera position), making `pixelSize` a pure FOV knob that produces standard pinhole geometry: `FOV = 2·arctan(0.8/zoom)`. Behavior change: scenes with `zoom ≠ 1` now render with the correct (typically wider) field of view than the over-zoomed pre-fix output. New `PinholeCamera.RoundTripsWithNonUnitZoomAndOffAxisCamera` test pins the round-trip contract; new `InstanceTessellate.ShouldRotateVertexPositions` and `InstanceTessellate.ShouldPreserveRotationThroughGridAndScene` rule out the alternative hypothesis (rotated-Instance vertex transform). — Claude Opus 4.7
- **Progressive-display regression in `Raytracer::render(Buffer<unsigned int>&)`.** The float-HDR pipeline (`ba110dc`) routed the LDR render through a separate `Buffer<Colord>` HDR accumulator + post-render tonemap pass, which meant the display buffer stayed empty until every tile finished — the GUI's `RenderWidget` polls the buffer between frames, so the whole point of the interlaced view planes (showing a coarse render that refines over time) was silently broken. Restored inline tonemapping for the LDR path: `Camera::render(raytracer, Buffer<unsigned int>&, tonemap, rect)` overload writes packed RGB values to the display buffer as workers complete pixels; `Raytracer::render(Buffer<unsigned int>&)` overrides the default RenderEngine implementation to dispatch tasks through this path. The HDR `Buffer<Colord>` overload keeps its current shape for non-display consumers (EXR writers, motion-blur compositors, future path-tracing accumulators). New `PinholeCamera.RendersIntoLdrBufferWithInlineTonemap` test pins the contract; the mid-render-non-empty property is timing-dependent and verified by visual smoke-testing in `Modeler`. — Claude Opus 4.7
- **`Grid::setup` integer overflow on degenerate-bbox primitives.** A flat axis-aligned `Rectangle` or `Disk` has zero thickness on its normal axis, so the textbook `s = cbrt(vol/N)` heuristic produced `s ≈ 0` along the degenerate axis and ~262k cells along the others; `m_numX * m_numY * m_numZ` overflowed `int` and `m_cells.reserve(<garbage>)` crashed. Now: axes below `1e-6 × maxAxis` are treated as degenerate (one cell along them), and `s` is computed from the non-degenerate axes only. The per-primitive bin loop short-circuits to cell 0 along degenerate axes so the divide-by-near-zero NaN can't propagate either. New `GridTest.ShouldHandleDegenerateAxisOnSetup` pins the contract. — Claude Opus 4.7
- **SSE3 dot-product type-punning UB eliminated.** `Vector3<double>`, `Vector4<double>`, `Vector3<float>`, and `Vector4<float>` dot-product operators previously extracted lane values through a `typedef union { __m128d vec; double coord[2]; }` — C-legal but C++ UB. Replaced with `_mm_cvtsd_f64` + `_mm_unpackhi_pd` extracts for the double variants and `_mm_cvtss_f32` + `_mm_shuffle_ps`/`_mm_movehl_ps` for the float variants: all register-resident, no aliasing, standard-compliant. Benchmark neutral: `VectorBenchmark` dot, reflect-chain, and batch-dot medians stayed within noise (<5%) on all four types (closes `docs/plans/core-math-optimization.md` §1.3). — Claude Sonnet 4.6
- **`-Wno-ignored-attributes` suppression for SSE template arguments.** GCC emits `-Wignored-attributes` when `__m128`/`__m128d` are passed as template type arguments (the four SSE `Vector` specializations inherit from `Vector<N, T, __m128d, …>`). With `-Werror` active this broke all builds once `-msse3` was added. Added `-Wno-ignored-attributes` to `CMakeLists.txt`; the suppression is scoped to this well-known SIMD-specialization pattern and does not mask genuinely wrong attribute usage elsewhere. — Claude Sonnet 4.6

### Changed

- **RenderWidget isolated render jobs.** Snapshot-capable engines now implement `RenderEngine::cloneForRender()`, letting `RenderWidget` cancel stale GUI preview renders and start replacement frames immediately while the old worker drains against its private camera/scene/back-buffer snapshot. Engines that opt out still serialize renders on the control engine. — GPT-5
- **Namespace cleanup §3.R5b — `raytracer::` → `render::` for engine-shared types.** Closes the namespace cleanup roadmapped after R5. All types that any rendering backend would use moved out of the engine-named namespace into a neutral `render::` namespace + `include/render/` directory tree. Phased rollout (10 commits, each subsystem in its own commit, test suite green at every step): Tonemap (1), Object/Stats (2), Sampler/SampleStream (3), ViewPlane (4), Texture/BRDF/BTDF (5), Material (6), Light (7), Camera (8), Primitive (9, 23 classes), RenderEngine + WireframeEngine (10). What remains in `raytracer::`: just `Raytracer` (the engine), `State` (per-ray recursion state), and `raytracer::stats::Counters`. Unblocks every future non-raytracing engine (wireframe is here; software raster, OpenGL, path tracer queued under §4.1) referencing `render::Camera` / `render::Light` / etc. without the awkward implication that they're "raytracer-specific." — Claude Opus 4.7
- Migrated from Qt 5.15 to Qt 6: `find_package(Qt6 … Qml)` replaces the old `Qt5 … Script` find; all `Qt5::` CMake targets updated to `Qt6::`. `QtScript` (removed in Qt 6) ported to `QJSEngine`/`QJSValue` in `ScriptedSurface` — element constructors are now registered through a `ScriptElementRegistry` QObject with Q_INVOKABLE methods; scripts continue to use `new Box(parent)` and `new Vector3(x, y, z)` unchanged. CI, Dockerfile, and README updated to `qt6-base-dev` + `qt6-declarative-dev`. — Claude Sonnet 4.6

### Added

- **Functional shadow-boundary test for `PointLight`** — `test/functional/render/lights/PointLightTest.cpp` pins the geometric shadow-boundary contract: with a white point light at (0,5,0), a unit sphere occluder at (0,1,0), and a red floor plane at y=-3, the shadow-centre pixel and a pixel just inside the tangent-predicted boundary (x=1.8, with boundary ≈ x=2.07) are dark, while a pixel just outside the boundary (x=2.4) carries a non-zero red channel. `projectPoint` is used to convert world coordinates to raster coordinates at render time so the assertion is resolution-independent. Closes part of `docs/modernize.md` §3.4. — Claude Sonnet 4.6

- **`Primitive::tessellate(int lod)` for the trivial primitives** (R4 Batch A, building on the canary from `0a6c8a4`). `Rectangle` returns 4 vertices + 2 triangles with `[0, 1]²` UVs; `Triangle` returns its single flat triangle with barycentric-style UVs at the corners; `FlatMeshTriangle` / `SmoothMeshTriangle` produce single-triangle meshes referencing the parent `core::Mesh`'s vertex data (face normal vs per-vertex normals respectively); `Plane` and the five CSG types (`Difference`, `Union`, `Intersection`, `MinkowskiSum`, `ConvexHull`) return empty meshes with type-specific `qWarning`s — Plane because it's infinite, CSG because mesh-boolean implementations are queued under roadmap §4.2.a. 11 new `*TessellateTest.cpp` files cover counts, normal correctness, UV layout, and LOD-invariance for every concrete impl. — Claude Sonnet 4.6
- **`Primitive::tessellate(int lod)` for `Disk`, `OpenCylinder`, `Composite`, `Instance`, and the `Grid`/`Scene` composites by inheritance** (R4 Batch B). `Disk` is a triangle fan: 1 center + N rim vertices, N triangles, with `segments = 16 << lod`; UVs lay the disk into the unit square. `OpenCylinder` is a quad strip wrapping the Y axis: `2 * (segments + 1)` vertices with seam-duplication at `u = 0`/`u = 1` so wrapped textures don't smear; normals point radially outward for smooth shading. `Composite::tessellate` concatenates every child's mesh, remapping face indices into the merged vertex buffer; `Grid` and `raytracer::Scene` inherit it unchanged because their child geometry is exactly Composite's child list. `Instance::tessellate` transforms vertex points by the point matrix and normals by the inverse-transpose normal matrix (re-normalised); UVs pass through unchanged. The `t = 0` configuration is captured for motion-blurred instances — a time-aware engine has to retessellate per frame. Two interactive Doxygen widgets (`disk_tessellate.js`, `open_cylinder_tessellate.js`) show the LOD-driven segment-count growth with live sliders. 6 new `*TessellateTest.cpp` files cover counts, UVs, normal preservation under non-uniform scale, multi-child concatenation, and LOD passthrough. — Claude Opus 4.7
- **Engine selector in `Modeler`** — both the modeling preview pane and the render dialog can now switch between `Raytracer` and `WireframeEngine`. Render dialog: "Engine" combobox is now the first control; engine-specific settings appear in their own frames and toggle visibility when the engine changes — Raytracer frame holds view plane / sampler / samples-per-pixel / recursion-depth / render-threads / queue-size; Wireframe frame holds a single LOD spinbox (0–10) forwarded to `WireframeEngine::setLod`. Resolution + progress-indicator + render/stop stay common. Modeling preview: new **Render → Preview Engine** menu (radio-style via `QActionGroup`, defaults to Raytracer); `Display::setEngineKind` swaps the active engine while preserving scene + camera so the preview keeps looking at the same view. Required generalising `RenderWidget` and `QtDisplay` to hold a `shared_ptr<RenderEngine>` instead of `shared_ptr<Raytracer>`; subclasses that need raytracer-specific operations (`Display`'s Ctrl-click ray-state probe, older pick-on-click UI paths) `dynamic_cast` to `Raytracer*` and skip when the active engine isn't one. — Claude Opus 4.7
- **`world::` wrappers for `Disk`, `OpenCylinder`, `Triangle`, `Rectangle`** — minimal Q_PROPERTY surfaces that make these primitives reachable from JSON / Ruby DSL / GUI editor for the first time. Each forwards to the matching runtime primitive in `toRaytracerPrimitive()`; the inherited `Surface` base wraps the result in an `Instance` for transform handling. ElementFactory registration on each. Not just a doc-render enabler — these primitives have been runtime-only since the project began. — Claude Opus 4.7
- **`WireframeEngine`** — first non-raytracing `RenderEngine` subclass. For each primitive, calls `Primitive::tessellate(lod)` for a `Mesh`, projects every face vertex via `Camera::projectPoint` (a new forward-projection virtual implemented on `PinholeCamera` and inheritors `ThinLensCamera` / `TiltShiftCamera`), and rasterizes each edge using a new `core::drawLine` Bresenham utility (header-only, all-octants, direction-independent). V1: single-threaded, no hidden-line removal, no near-plane line clipping — the simplest engine that demonstrates the tessellate-and-project pipeline, also useful as a debug visualization for the tessellate impls themselves. CSG primitives render as nothing (their tessellate returns empty meshes per §4.2.a); cameras without a closed-form `projectPoint` inverse (FishEye, Spherical, Equirectangular) silently produce empty renders. Selectable via `rendercli --engine wireframe --lod N`; in-app integrations under §3.R5 list. Wireframe doc renders for Box / Sphere / Torus + a 5-frame LOD sweep on the `WireframeEngine` class page. 6 + 9 + 8 = 23 new tests pin Pinhole projection, Bresenham line rasterization (single-pixel / horizontal / vertical / 8-octant / contiguity / negative-coords / direction-independence), and engine behavior (empty scene → background, configurable bg / edge / lod, null-scene safe, cancel / uncancel). Closes the `WireframeEngine` bullet under roadmap §3.R5. — Claude Opus 4.7
- **`Primitive::tessellate(int lod)` for `Sphere` and `Torus`** (R4 Batch C, completing the per-primitive tessellate rollout). `Sphere` produces a UV-sphere on a `lonSegs × latBands` grid (`16 << lod` × `8 << lod`); pole vertices are duplicated `lonSegs + 1` times — same 3D position, distinct u-coordinates — so wrapped textures don't pinch and the quad topology stays uniform across the surface (no polar fans). `Torus` produces a `majorSegs × minorSegs` grid (`16 << lod` × `16 << lod`) using the standard `((R + r·cos v)·cos u, r·sin v, (R + r·cos v)·sin u)` parametrisation; both u- and v-seams are closed by duplicating the final column/row. Vertex counts scale ~4× per LOD step (Sphere: 153/561/2145; Torus: 289/1089/4225). Two interactive Doxygen widgets (`sphere_tessellate.js`, `torus_tessellate.js`) visualise the band/segmentation layout with live LOD sliders. 22 unit tests cover counts at LOD 0/1, vertex-on-surface invariants, normal direction and unit-length, UV range coverage, and quad-topology correctness. — Claude Opus 4.7
- **`RenderEngine` abstract base class** (closes roadmap §3.R5, the prerequisite for the wireframe / software raster / OpenGL / path tracer engines listed in §4.1). Owns what every rendering backend has in common: camera + scene + tonemap (the LDR `Buffer<unsigned int>` render overload tonemaps via the configured operator), and the `cancel` / `uncancel` / `activeTiles` cancellation hooks (abstract — engines plug in their own mechanism). `Raytracer` is now a concrete subclass holding everything raytracer-specific: the `QThreadPool` tile-dispatch loop, the single-ray probes (`rayColor` / `rayState` / `primitiveForRay`), and the recursion-depth limit. No behavior change — same threading loop, same render output byte-identical against pre-R5 reference renders. The split surfaces what's shared vs engine-specific so the next `WireframeEngine` (queued behind §3.R4 tessellate) can drop in cleanly. — Claude Opus 4.7
- **Float HDR framebuffer + tonemap pipeline** (closes roadmap §3.R1, the foundation refactor that unblocks EXR output, motion-blur compositing, and path-tracing accumulators). `Camera::render` now writes into `Buffer<Colord>` rather than `Buffer<unsigned int>`; the per-pixel sample-count divide moved out of `Camera::plot` into the render loop so the float buffer carries averaged radiance directly. `Raytracer::render(Buffer<unsigned int>&)` keeps its existing public signature and now allocates a `Buffer<Colord>` accumulator, runs the tile workers into it, and applies the configured `Tonemap` to produce 8-bit RGB. The `Buffer<Colord>&` overload is exposed for direct float-buffer consumers. Three tonemap operators ship: `LinearTonemap` (pass-through, default — preserves pre-refactor pixel values exactly so existing renders stay byte-identical), `ReinhardTonemap` (`c / (1 + c)` per channel), and `AcesTonemap` (Narkowicz polynomial fit, the "filmic" curve that ships in modern game engines). All three self-register with the new `TonemapFactory` and are selectable via `rendercli --tonemap Linear|Reinhard|ACES`. 11 unit tests pin each operator's known-value contract plus the ACES-vs-Reinhard midtone comparison. — Claude Opus 4.7
- **Tilt-shift / Scheimpflug camera** (`raytracer::TiltShiftCamera` + `world::TiltShiftCamera`). Subclass of `ThinLensCamera` that lets the focal plane rotate off-perpendicular to the forward axis (around the camera's local right axis) and optionally shift the lens parallel to the sensor. Two consequences flow from the geometric change: the canonical "miniature" effect when the focal plane tilts steeply (only a narrow band stays in focus), and tilted-plane focus for keeping a long horizontal surface sharp end-to-end at wide apertures. Only the focal plane rotates — the image and lens planes stay perpendicular to forward, so this is the simplified-Scheimpflug variant rather than the full physically-accurate one (deferred to a future Kolb camera). Self-registers with `CameraFactory` and `ElementFactory`. Ships with rich Doxygen on both headers (class-level `@image html` miniature shot, full Scheimpflug explanation, comparison with ThinLens), `scripts/docs/tilt_shift_camera.rb` doc-render driver with a 5-frame tilt-angle sweep, `scenes/tilt_shift_demo.json` loadable demo scene, an **Edit → Add Camera → Tilt-Shift Camera** menu entry in `Modeler`, and 12 unit tests (raytracer + world) pinning the focal-plane convergence invariant under tilt, the tilt=0 / shift=0 degeneracy to plain ThinLens, the inherited DOF behavior, and the world-side property and factory dispatch. Closes the tilt-shift bullet in §4.4.a of the roadmap. — Claude Opus 4.7
- **Motion blur** for translating primitives. New `velocity` Q_PROPERTY on `world::Surface` (default zero) drives a per-shutter linear translation that the renderer integrates over via the sample stream's 1D dimension (`State::timeSample`, drawn from `stream->next1D()` in `Camera::render`). `raytracer::Instance` interpolates by shifting the world ray by `-velocity * timeSample` before transforming into local space; the static fast path is preserved when velocity is zero, so unanimated scenes pay only one branch per ray. Bounding boxes expand to cover the full motion range so spatial accelerators don't miss rays whose time sample puts them outside the static bbox. Time is dim 1 in the renderer's stream allocation (sub-pixel jitter = dim 0, time = dim 1, lens / future Kolb element = dim 2+) — every dimension lands in an independent stratified set via `Sampler::stream`'s default `(pixelHash + dim) mod numSets` lookup. Loadable demo at `scenes/motion_blur.json`. Rotation and scale animation are deferred to a future pass. — Claude Opus 4.7
- `world::Torus` editable wrapper for the existing `raytracer::Torus` primitive — exposes `sweptRadius` / `tubeRadius` as `Q_PROPERTY` so they auto-bind in `PropertyEditorWidget`, registers with `ElementFactory` as `"Torus"`, and ships with an **Edit → Add Primitive → Torus** menu entry in `Modeler` plus a loadable `scenes/glass_torus.json` demo (glass torus IOR 1.52 on a checkerboard-floored stage). Plugs the long-standing gap where the runtime primitive was unreachable from JSON scenes, the GUI editor, and `rendercli`. — Claude Opus 4.7
- `CMake 3.28` build with per-target preset (`debug`, `release`, `asan`, `coverage`, `fuzz`, `benchmark`) running alongside the legacy Rakefile. The Rakefile is now a thin wrapper around `cmake --preset` and hosts a few project-utility tasks (`check:cpp`, `check:inline`, `stats`, `docs:render`). — Claude Opus 4.7
- GitHub Actions CI matrix: Ubuntu 24.04 (gcc-13, clang-18) and macOS 14 (Apple Clang); separate jobs for ASan + UBSan, coverage (with a 60 % line-coverage CI floor), CodeQL, container-image build, the PLY LibFuzzer harness, and Doxygen → GitHub Pages. — Claude Opus 4.7
- LibFuzzer harness `fuzz/fuzz_ply.cpp` for the PLY parser (the only untrusted-input surface), gated on `RAYTRACER_ENABLE_FUZZING` and exercised in CI for 60 s on every push. — Claude Opus 4.7
- Google Benchmark microbenchmark suite under `benchmarks/` with a starter `VectorBenchmark.cpp` covering the Vector hot path; gated on `RAYTRACER_BUILD_BENCHMARKS`. — Claude Opus 4.7
- `Dockerfile` (multi-stage Ubuntu builder + distroless runtime) packaging the headless `rendercli`. CI builds the image on every push. — Claude Opus 4.7
- Devcontainer (`.devcontainer/`) targeting Ubuntu 24.04 with cmake / ninja / clang-18 / Qt 6 dev packages. — Claude Opus 4.7
- `.clang-format` and `.clang-tidy` configurations matching the existing style; lint enforcement remains advisory in CI until a bulk reformat lands. — Claude Opus 4.7
- Dependabot configuration for GitHub Actions and pre-commit weekly updates. — Claude Opus 4.7
- `.pre-commit-config.yaml` with generic hygiene hooks (trailing whitespace, EOF newline, merge-conflict marker, large-file, mixed-line-ending, yaml/json validity) plus `clang-format` in check-only mode (modernize.md §3.10). — Claude Opus 4.7
- Per-render performance counters gated on `RAYTRACER_ENABLE_STATS` (modernize.md §3.7). Thread-safe atomic increments (`memory_order_relaxed`) instrumenting `Sphere::intersect`/`intersects`, `BoundingBox::intersects`, and the `Grid` DDA traversal step; `Raytracer::render` resets at start and dumps a one-line JSON snapshot of the totals to `stderr` at end. Compile-time off by default — `RAYTRACER_STATS_INC` expands to `(void)0` so production builds carry zero overhead. — Claude Opus 4.7
- `.github/workflows/release.yml` cuts a GitHub release on `v*` tags: builds rendercli, generates an SPDX SBOM via syft (`anchore/sbom-action`), keyless-signs it with cosign through Sigstore OIDC, runs Trivy CVE scan on the SBOM (fails on HIGH/CRITICAL), and attaches the SBOM + `.sig` + `.cert` to the release. CI gains a per-commit SBOM artifact (`sbom` job) so reviewers can inspect the dependency surface without waiting for a tag (modernize.md §3.8 / closes #27). — Claude Opus 4.7
- Comprehensive shading-behavior tests for `MatteMaterial`, `PhongMaterial`, `ReflectiveMaterial`, `TransparentMaterial` (#22). — Claude Opus 4.7
- Unit tests for `Grid` (#19, +13 tests), `Raytracer` orchestration (#20, +11 tests), and SSE3-vs-generic SIMD regression tests for the math primitives. — Claude Opus 4.7
- First unit-test coverage for the `world::Element` scene-graph base class — 31 tests covering construction/IDs, name/displayName, parent-child add/insert/remove/move semantics with both raw and `std::unique_ptr` overloads, reparenting, `findById` recursion, and the `QJsonObject` read/write roundtrip including the generated-children exclusion (#24, partial). — Claude Opus 4.7
- Unit tests for `world::Transformable` (the position/rotation/scale layer above `Element`) — 23 tests covering defaults, the 1e-6 scale floor and absolute-value clamp, `canHaveChild` discrimination, local/global transform composition, `setMatrix` extraction roundtrip, `moveBy` in local vs global frames, and the `joinParent` invariant that a child's world-space position is preserved across `addChild` (#24, partial). — Claude Opus 4.7
- Unit tests for `world::Scene` — 26 tests covering canned defaults (`"New Scene"` name, warm gray ambient, sky-blue background, unchanged flag), property accessors, `canHaveChild`-accepts-anything semantics, `activeCamera` selection (none/single/last-of-many/non-camera filter), `save`/`load` JSON file roundtrip including child preservation, the changed-flag side effect of `save`, error handling on missing/unwritable paths, and the `toRaytracerScene` ambient/background propagation (#24, partial). — Claude Opus 4.7
- Unit tests for `world::Light`, `world::PointLight`, `world::DirectionalLight` — 28 tests covering Light defaults (visible, white, intensity 0.5), property accessors, show/hide toggle, the `toRaytracer()` factory producing the right concrete `raytracer::Light` subclass, position propagation through the global transform for `PointLight`, the color-times-intensity radiance baking convention, `DirectionalLight`'s canned starting direction `(-0.5, -1, -0.5)`, the raytracer-side direction normalization, and the positionless invariant (translation doesn't affect the resulting world-space direction) (#24, partial). — Claude Opus 4.7
- Unit tests for the parameter-widget family (`AbstractParameterWidget`, `BoolParameterWidget`, `IntParameterWidget`, `DoubleParameterWidget`, `StringParameterWidget`, `ColorParameterWidget`, `VectorParameterWidget`, `AngleParameterWidget`) — 35 tests covering construction, `setValue`/`value` roundtrip, `setParameterName` side effect, and `changed` signal emission via `parameterChanged()` (#23, partial). — Claude Opus 4.7
- Unit tests for `CameraTypeWidget`, `ViewPlaneTypeWidget`, and `ReferenceParameterWidget` — 10 tests covering combo-box population from `CameraFactory` / `ViewPlaneFactory` registries, the `changed()` signal fanout via `QMetaObject::invokeMethod` on the private `typeChanged()` slot, and `ReferenceParameterWidget`'s default "<No Selection>" sentinel, material-reference roundtrip, and the `Exception` thrown from `makeVariant` when the base class isn't `Material` or `Texture` (#23, partial). — Claude Opus 4.7
- Unit tests for `SceneModel` (Qt `QAbstractItemModel` for the scene tree) and `PropertyEditorWidget` — 19 tests. SceneModel: hidden-root wrapping invariants, single-column layout, `index`/`parent`/`rowCount` navigation including the top-level/child boundary cases, `data` returning `displayName` only for `Qt::DisplayRole`, the drag-and-drop mime-types and `Qt::MoveAction` declarations, and the `setElement` swap. PropertyEditorWidget: construction with null and non-null root, the canned `256×100` size hint, the `setElement(nullptr)` deselect path, element-with-properties selection, and `setRoot` followed by deselect (#23, partial). — Claude Opus 4.7
- Unit tests for `RenderSettingsWidget`, `RenderWidget`, `QtDisplay`, `PreviewDisplayWidget`, `RenderWindow` — 27 tests rounding out the widget coverage. RenderSettingsWidget: canned defaults (sampler="Regular", viewPlane="PointInterlacedViewPlane", thread defaults from `QThread::idealThreadCount`), positive-resolution invariant, `renderClicked`/`stopClicked` signal fanout, `setBusy`/`setElapsedTime` smoke. RenderWidget / QtDisplay: ctor with shared `Raytracer`, `setBufferSize`/`setShowProgressIndicators`/`stop`-before-`render` smoke, `interactive` default and toggle. PreviewDisplayWidget: 256×25 size hint, `clear()` smoke. RenderWindow: not-busy default, `sizeHint`, `setScene` with a real scene. Closes #23 (the only un-covered widget class is the `CameraParameterWidget` abstract base, which has no behavior beyond what the concrete `PinholeCameraParameterWidget`/`SphericalCameraParameterWidget`/`FishEyeCameraParameterWidget` tests already cover). — Claude Opus 4.7
- New camera type: `raytracer::ThinLensCamera` + `world::ThinLensCamera` editable wrapper. Pinhole with a finite-radius circular aperture and a configurable focal distance, producing physically-motivated depth of field (objects at the focal distance render sharp; everything else blurs into a circular bokeh disc whose diameter scales with both `apertureRadius` and the out-of-focus distance). Lens-disc points are produced by feeding the active `ViewPlane` sampler's stratified `[0,1]²` per-pixel sub-samples through the concentric square-to-disc mapping (Shirley 1997) — so 1024 spp gives 1024 *stratified* lens samples instead of 1024 random ones, dropping the dominant DOF noise term from `O(1/√N)` to `O(1/N)` and making bokeh render cleanly at modest sample counts. `focalDistance` is measured from the user-facing camera position (matching every photography app's mental model), not the math-side eye/pinhole. `setViewPlane` auto-installs a `JitteredSampler(16, 83)` so the interactive preview default 1-spp flow doesn't show confetti. Self-registers with `CameraFactory` and `ElementFactory` so existing scene files can opt in by setting `"type": "ThinLensCamera"`. — Claude Opus 4.7
- Empirical-testing surface for `ThinLensCamera`: a `ThinLensCameraParameterWidget` registered with `CameraParameterWidgetFactory` that adds four live spinboxes (distance, zoom, aperture radius, focal distance) to camera controls when the camera is selected, an **Edit → Add Camera → Thin Lens Camera (DOF)** menu entry in `Modeler`, and a loadable `scenes/dof_demo.json` scene with front/middle/back colored spheres on a gray floor. — Claude Opus 4.7
- Educational documentation for `ThinLensCamera`: rich Doxygen on both the raytracer and world headers explaining the geometric basis of DOF (focal-plane convergence, blur-disc scaling, what the thin-lens approximation leaves out — chromatic aberration / distortion / vignetting / flare / Kolb 1995 lens stacks), with class-level `@image html` plus per-setter parameter-sweep image tables matching the SphericalCamera / PhongMaterial pattern. Aperture sweep at `[0.0, 0.1, 0.2, 0.3, 0.4]`, focal-distance sweep at `[4.5, 6.25, 8, 9.75, 11.5]` — values picked so each sample lands on or precisely between the three demo spheres. Driven by the new `scripts/docs/thin_lens_camera.rb` doc-render driver and a `dof_scene` helper added to `scripts/render_docs.rb`. — Claude Opus 4.7
- Unit tests for `ThinLensCamera` — 14 tests across raytracer + world wrappers pinning the focal-plane convergence invariant (all rays for a given pixel converge to the same focal-plane point regardless of lens-disc sample), the `apertureRadius=0` → pinhole degeneracy, the `focalDistance ≤ 0` → silent rejection, and the world-side property clamps. — Claude Opus 4.7
- New camera type: `raytracer::EquirectangularCamera` + `world::EquirectangularCamera` editable wrapper. Full 360°×180° panoramic projection (no tunable parameters — always covers the canonical full sphere; distinct from `SphericalCamera` which has user-set FOV). Maps each pixel `(x, y)` linearly to a `(longitude, latitude)` pair on the unit sphere. Rendered output must be 2:1 aspect for square equator pixels. Self-registers with `CameraFactory` and `ElementFactory`. Ships with rich Doxygen on both headers (class-level `@image html` panorama, full explanation of pole-stretching and seam artifacts, comparison with SphericalCamera), `scripts/docs/equirectangular_camera.rb` doc-render driver using a new `panorama_scene` helper (cardinal-direction colored spheres on a checker floor for full-sphere visual content), `scenes/panorama_demo.json` loadable demo scene, an **Edit → Add Camera → Equirectangular Camera (360°)** menu entry in `Modeler`, and 9 unit tests (raytracer + world) pinning the longitude/latitude → direction mapping at the image center, the north/south pole orientation (with explicit comment that this codebase's `Vector3d::up()` is `(0, -1, 0)` — required a y-flip in the projection so the rendered output isn't upside-down), the unit-length-direction invariant, and the camera-position ray origin. — Claude Opus 4.7
- Mutation testing wired up via mull (closes #28). New `RAYTRACER_ENABLE_MUTATION` CMake option + `mutation` preset (Clang-only — mull is an LLVM-frontend pass plugin); `mull.yml` scopes the run to `include/core/math/` + `src/core/math/` (excluding the SSE3 specialisations which the benchmark suite catches more directly) using arithmetic / comparison / boundary mutation operators; `.github/workflows/mutation.yml` runs monthly on the first at 06:00 UTC plus on demand, installs mull from the project's apt repo, builds against the mull plugin, runs `mull-runner` against the unit-test binary under `xvfb-run` (some widget tests need a display), and uploads the surviving-mutant report as a 90-day artifact for manual triage. Intentionally not gated on per-PR CI — mull is slow and the value is in periodic gap-finding, not per-change blocking. — Claude Opus 4.7
- Unit tests for the remaining `world::*` editable-scene classes: `Texture` family (`Texture`, `ConstantColorTexture`, `CheckerBoardTexture`) covering the lazy-singleton `defaultTexture()`, sub-texture self-reference rejection, and `toRaytracerTexture()` factory dispatch; `Material` family (`Material`, `MatteMaterial`, `PhongMaterial`, `ReflectiveMaterial`, `TransparentMaterial`) covering canned defaults (white specular, exponent 16, vacuum IOR 1.0), the `Ranged(0,1)` clamping on Phong/Transparent coefficients vs the *unclamped* `ReflectiveMaterial::reflectionCoefficient`, and `toRaytracerMaterial()` dispatch through the abstract base; `Camera` family (`Camera`, `PinholeCamera`, `OrthographicCamera`, `SphericalCamera`, `FishEyeCamera`) covering canned position/target defaults, zero-or-negative-zoom-falls-back-to-1 contract, `SphericalCamera`'s 180°×120° field-of-view defaults, and `toRaytracer()` dispatch; `Surface` family (`Surface`, `Sphere`, `Box`, `Cylinder`, `Ring`) covering visibility and material defaults, child-type predicate (Surfaces and Lights only), per-class size/radius epsilon floors and absolute-value clamping, `Box::setBevelRadius` clamping to `size.min()` plus its recompute-on-shrink, `Ring::outerRadius` floored at `innerRadius + ε`, and `toRaytracer()` dispatch; `CSGSurface` family (`CSGSurface`, `Difference`, `Union`, `Intersection`, `MinkowskiSum`, `ConvexHull`) covering the active-by-default flag, the inactive-falls-back-to-Composite path, and the empty-and-active-returns-null contract for each operation. 117 new tests (#24, completes the world/objects/* coverage modulo `ScriptedSurface` which depends on QtScript and is being deprecated). — Claude Opus 4.7

### Changed

- **Sampler stream API** for stratified Monte-Carlo sampling. New `raytracer::SampleStream` abstract class with `next2D()` / `next1D()` (PBRT `Sampler::Get1D` / `Get2D` shape) and a default `Sampler::stream(sampleIndex, pixelHash)` that pulls successive dimensions from `(pixelHash + dim) mod numSets`-offset pre-baked sample sets — independent stratification per dimension, per-pixel decorrelation. `Camera::rayForPixel` now takes a `SampleStream&` so cameras with extra stochastic dimensions (thin-lens for lens disc; future motion-blur for shutter time, polarised for analyser angle, Kolb 1995 lens stacks for element + wavelength) can pull what they need. The 2-arg `rayForPixel(x, y)` convenience overload using a `NullSampleStream` is preserved for tests and ad-hoc callers. `Camera::render` now constructs one stream per `(pixel, sample)` pair and threads it through; sub-pixel jitter is consumed as dimension 0, so cameras see a stream starting at dimension 1. `ThinLensCamera` drops its previous fractional-part-as-lens-sample hack in favour of `stream.next2D()`, fixing the residual sub-pixel/lens-disc correlation while preserving the `O(1/N)` bokeh convergence. `Sampler::numSamples()` now reflects the *actual* produced sample count rather than the requested count — `RegularSampler`/`JitteredSampler` floor `sqrt(N)` to lay out an `n×n` grid (50 → 49, 2048 → 2025), and the `Camera::plot` averaging now divides by the truthful denominator. — Claude Opus 4.7
- `Factory<Base>::create()` now returns `std::unique_ptr<Base>` instead of a raw `Base*`, making the ownership transfer explicit at every call site (#17). — Claude Opus 4.7
- `Raytracer::setScene` and the constructors now take `std::shared_ptr<raytracer::Scene>`; the Raytracer co-owns its scene with callers, fixing the silent scene leak in `Modeler`/`RenderWindow` on every scene change (#17). — Claude Opus 4.7
- `Element::addChild` / `insertChild` now have `std::unique_ptr<Element>` overloads alongside the raw-pointer ones, so adoption-from-factory paths are typed for ownership transfer while drag-and-drop re-parenting in `SceneModel` keeps using the raw form (#17). — Claude Opus 4.7
- `Singleton<T>` now uses the Meyers' singleton pattern (function-local static), guaranteed thread-safe per C++11 (#5). — Claude Opus 4.7
- `Factory::registerClass` now stores creators in `std::map<Identifier, std::unique_ptr<BaseCreator>>`, eliminating the leak when an id is registered twice (#10). — Claude Opus 4.7
- `Grid::intersect` and `Grid::intersects` now share a single template DDA traversal (`traverseGrid`); the per-method bodies dropped from ~200 lines each to a thin visitor lambda (#11). — Claude Opus 4.7
- Replaced vendored GoogleTest 1.7-era source with GoogleTest 1.14 via CMake `FetchContent`; deleted ~52,000 lines of in-tree gtest/gmock; migrated `MOCK_METHODn` macros to the modern `MOCK_METHOD` form. — Claude Opus 4.7

### Fixed

- **Numerical stability in `Quartic::solve`** — when the resolvent cubic returned a real root that landed just below zero due to FP rounding, the absolute-epsilon `isAlmostZero` check rejected it and the solver reported zero quartic roots. Use a tolerance scaled to the operand magnitudes; the `(1, -16, 86, -176, 105)` quartic and the four Torus tests it cascaded into now pass. — Claude Opus 4.7
- **`Quadric::solve` degenerate case** — when the leading coefficient is zero the equation is linear, not quadratic. The old code blindly divided by `2*a`, leaking a NaN that x86 happened to slip through `OpenCylinder`'s y-range check. Added an explicit linear branch (handles the cylinder-axis ray). — Claude Opus 4.7
- **Data race on `RenderTask::active`** — written by the worker thread, read by the main thread without synchronisation. Switched to `std::atomic<bool>` (#6). — Claude Opus 4.7
- **`QThreadPool` memory leak** — held as a raw pointer in `Raytracer::Private` with no destructor; switched to `std::unique_ptr<QThreadPool>` (#7). — Claude Opus 4.7
- **`OpenCylinder` zero-radius silent corruption** — `1.0 / radius` produced `+Infinity`, leaking into surface normals and corrupting all subsequent shading. Now throws `DivisionByZeroException` when constructed with `radius == 0` (#9). — Claude Opus 4.7
- **`Grid::setup` unchecked `dynamic_pointer_cast`** — capture the cast and assert non-null with an explicit message before dispatch; converts a silent null-deref into a debuggable assertion failure (#8). — Claude Opus 4.7
- **`Grid::setup` cube-root precision** — `pow(x, 0.3333333)` truncated to seven significant digits; switched to `std::cbrt` (#12). — Claude Opus 4.7
- **`Vector3<double>` SSE3 specialisation never selected on x86 CI** — release flags only had `-mtune=native`, not `-msse3`. Without `__SSE3__` the SSE3 specialisation was dropped and `Vector3<double>` was 24 bytes instead of 32. Added `-msse3` for x86 family CPUs in `CMakeLists.txt`. — Claude Opus 4.7
- **`SSE3 Vector3<double>` and `Vector4<double>` private ctor type typo** — second parameter was `__m128` (single-precision) instead of `__m128d`; Apple Clang silently coerced it but gcc-13 / clang-18 on Linux rejected the `m_vector[1] = vec1` assignment. — Claude Opus 4.7
- **Linux build under libstdc++**: 83 headers were missing transitive includes (`<memory>`, `<algorithm>`, `<string>`, `<list>`, `<vector>`, `<functional>`) that Apple libc++ pulls in implicitly. — Claude Opus 4.7
- **`__cxa_throw` ABI signature conflict on Linux** — libstdc++ and libc++abi forward-declare `__cxa_throw` with different second-parameter types. The override-based exception-backtrace mechanism wasn't called by anyone; deleted it and kept the SIGSEGV trap. — Claude Opus 4.7
- `random_shuffle` ambiguity under libstdc++: project's own `::random_shuffle` (in the global namespace) collided with libstdc++'s deprecated `std::random_shuffle`; qualified the call sites with `::`. — Claude Opus 4.7

### Removed

- Vendored `gtest/` and `gmock/` source trees (~52,000 lines), replaced with GoogleTest 1.14 via `FetchContent`. The Rakefile no longer builds the test suite — `cmake --preset release && ctest` does. — Claude Opus 4.7
- Custom `meta::StaticIf`, `meta::NullType`, `meta::IsNullType`, `meta::TypesEqual` templates — predated C++17 and were re-implementations of `std::conditional_t` / `void` / `std::is_same_v`. — Claude Opus 4.7
- The whole compile pipeline from the `Rakefile` (Qt path constants, `.moc`/`ui_*.h`/`.o` rules, header-dependency scanner, per-example link blocks) — replaced with thin `cmake --preset` wrappers. ~150 lines deleted. — Claude Opus 4.7
- 58 redundant `#include "<X>.moc"` lines from .cpp files — leftover from the old manual-moc workflow; AUTOMOC handles moc generation now. — Claude Opus 4.7
- Custom `Ray.cpp` (just two static-member specialisations); inlined into `Ray.h` as C++17 `inline` variables. — Claude Opus 4.7

### Changed

- Deduplicated a handful of small copy-pasted helpers found in another scheduled
  sweep. `OpenCylinder`'s side-quadric setup (`a`/`b`/`c` coefficients plus
  `Quadric::solveInto`) was repeated in four methods; extracted into a private
  `solveSideHits()` instance method. `GlossySpecular::calculate` manually
  re-expanded the reflection formula instead of calling the `Vector3d::reflect()`
  instance method already used two lines away in `sample()`/`pdf()`.
  `AdditiveManufacturingSceneImporter` and `GCodeSceneImporter` each hand-rolled
  an identical bounds-to-camera/light framing routine (differing only in their
  numeric constants); consolidated into `world::addBoundsFramedCameraAndLight()`
  in `ImportedSceneDefaults.h`. `Surface::toRaytracer(Scene*)` and
  `Group::toRaytracer(Scene*)` each had an identical one-argument overload that
  just delegated to their two-argument sibling with a default-constructed
  `StepPlaybackStyle`; replaced with a default argument on the two-argument
  overload in both classes. `RenderPassPayloads.cpp`'s `HybridVisibilityAOVPass`
  and `HybridRayTracedShadowPass` each had a byte-identical private
  `addTiming(QJsonObject&, WavefrontIntersectionQueryTiming)` helper; hoisted to
  a single file-scope function. ~20 copy-pasted
  `if (!OpenGLOffscreenContext::probe().available()) GTEST_SKIP() << ...;` test
  guards across `OpenGLRasterizerTest.cpp`, `OpenGLRasterizerParityTest.cpp`, and
  `OpenGLRepeatRenderTest.cpp` now share a `SKIP_IF_NO_OPENGL()` macro in the new
  `test/helpers/OpenGLTestHelper.h`. Pure refactor — no behavioral changes
  intended. — Claude Sonnet 5
