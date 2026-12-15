# SDL3 rendering and SPH feature map

Build a live, top-down view of a Physix system using SDL3 GPU. Verify the renderer with known input before drawing a central body, an orbiting body, and a small SPH disk or cloud in one live view. One camera pans and zooms from the whole system down to individual particles. Start with circular markers and diagnostic colors, then add smooth gas rendering. Use OpenSPH for rendering algorithms and SWIFT for SPH equations and interaction logic. Place each feature in the existing Physix design and review any interface change before implementing it.

Source checkouts used here are SDL GPU examples `c20307e`, OpenSPH `c2141cf5`, and SWIFT `676172539`. Links to those repos assume they are under `~/gh-clones/`.

## 1. SDL3 wrapper baseline

These are Physix implementation tasks. [OpenSPH's particle draw loop][particle] and [orthographic projection][camera] are references for the drawing behavior. Physix can use its existing [demo target helper][cmake] to build the first caller.

- [ ] Write the proposed call sequence from the demo. Let the demo own input and frame timing. Review how the SDL3 GPU wrapper acquires and releases its rendering resources. [Example launcher][sdlloop] · [Resource setup][sdlcommon]
- [ ] Agree on the frame input. Start with a read-only sequence of discs, each with world-space `x`, `y`, a visual radius, and resolved RGBA, plus a camera with a world center and zoom.
- [ ] Create the window and drawing resources. Surface initialization errors and release acquired resources on exit, including partial initialization failures.
- [ ] Process window events and handle quit in the demo loop.
- [ ] Acquire the swapchain texture and use its drawable dimensions to update the projection after resize. Handle a frame with no drawable. Verify drawable pixels and pointer coordinates on a Retina display. [Resize example][sdlresize]
- [ ] Clear the frame with a configurable background color.
- [ ] Project world positions around the drawable center. With world Y pointing up, screen Y decreases as world Y increases. Keep one pixels-per-world-unit scale on both axes.
- [ ] Convert a world-space visual radius to pixels using the same scale as the position. Keep the smoothing length `h`, the SPH support radius, and the display radius explicit at the point that chooses the disc size.
- [ ] Draw filled discs with their supplied RGBA values. Establish an overlap rule for the 2D demo and keep input order predictable.
- [ ] Present the completed frame. Allow an empty frame to show just the background.

**Done when** three known discs show the right positions, sizes, colors, and overlap. Put one at the camera center. Check that panning moves the view, doubling zoom doubles both screen offsets and radii, resizing keeps discs circular, and closing the window exits cleanly.

### SDL3 GPU draw path

Read `Draw` in [PullSpriteBatch][sdlpull] first. Follow the recurring buffer map, record fill, upload, vertex storage binding, camera uniform, and draw. Then read `SpriteInstance`, `Init`, and `Quit` for layout and ownership.

- [ ] Compile the HLSL assets with SDL_shadercross and stage them alongside the demo. Match each compiled format's entry point to the loader. The reference loader uses `main0` for MSL. Scope SDL3 and asset staging to the consuming target. [Shader build script][sdlcompile] · [Loader][sdlcommon] · [Example CMake][sdlcmake] · [Physix CMake helper][cmake]
- [ ] Define the CPU and HLSL disc record together. Verify field offsets, stride, and padding. Keep the example's SDL_shadercross handling of `StructuredBuffer` in mind when building the vertex shader. [CPU record][sdlpull] · [Vertex shader][sdlvert]
- [ ] Reuse the transfer buffer and vertex storage buffer across frames. Grow capacity when needed and upload only the active records. Follow the example's cycling on both the recurring map and destination upload. Skip the upload and draw when the active count is zero, and still clear and present the frame. [PullSpriteBatch `Draw`][sdlpull]
- [ ] Bind the vertex storage buffer and camera uniform. Draw six vertices per active disc. Vertex ID divided by six selects the disc and the remainder selects a quad corner. Center the quad at the supplied position and pass local coordinates to the fragment shader. [Vertex shader][sdlvert] · [Orthographic helper][sdlcommon]
- [ ] Mask quad corners with the local radial distance. Keep the blend state consistent with the fragment output. For a procedural fragment shader with no texture, set the resource counts and bindings to match. [Reference fragment inputs][sdlfrag] · [Pipeline blend state][sdlpull]
- [ ] For views with large absolute positions and small close-up details, subtract the camera center in double precision before converting to GPU floats. Use the same origin for disc and trail data and apply that camera translation once.

### Camera controls

- [ ] Pan with held WASD keys and frame delta. Convert the pan speed from pixels per second to world units per second by dividing by zoom. Keep camera input independent of the simulation clock. The example launcher already uses A/D to navigate examples, so rebind those keys if prototyping there. [Example launcher][sdlloop]
- [ ] Zoom around the view center with `+` and `−`, with vertical trackpad scroll as a shortcut. Keep zoom positive. At a zoom in pixels per world unit, the camera half-extents are `drawable_width / (2 * zoom)` and `drawable_height / (2 * zoom)`.
- [ ] Bind `F` to frame the visible scene. Test one body as well as bodies spread across the view. [OpenSPH `OrthoCamera::estimateFov`][camera]

## 2. OpenSPH particle rendering and color

| Feature | What to implement or verify in Physix | Source to read |
| --- | --- | --- |
| Snapshot handoff | [ ] Take one committed `GasSnapshot`, project its XY positions into the 2D view, and build the same disc input used by the baseline demo. Reuse the paused snapshot while changing camera or palette. Sampling evaluates the solver. | [Physix `System::sample_gas`][system], [snapshot fields][sampling], [OpenSPH `ParticleRenderer::initialize`][particle] |
| Display radius | [ ] Choose a constant marker size or a radius based on a particle field. OpenSPH's orthographic path projects `H` as a radius, then the particle draw loop applies a display scale. A constant pixel marker can be converted to world units with the current zoom. | [`OrthoCamera::project`][camera], [`ParticleRenderer::render`][particle] |
| Visibility | [ ] Once needed, skip fully offscreen discs while keeping partially visible discs. Treat camera-depth cutoff as a separate option for views of 3D data. | [`ParticleRenderer::initialize`][particle] |
| Scalar selection | [ ] Select a scalar before drawing. Start with a known diagnostic such as density or `particle.internal_energy`, and keep the selected field and range with the view. `u` is energy per unit mass. Apply the material conversion if the view displays temperature. | [`TypedColorizer::initialize` and `evalScalar`][colorizer], [Physix `GasSample`][sampling] |
| Palette endpoints | [ ] Map values below and above the palette range to the first and last colors. Decide what missing or nonfinite samples look like. | [`Palette::operator()`][palette] |
| Palette interpolation | [ ] Interpolate between adjacent stops. Check two endpoints and a known midpoint. Try the user's heat palette through the same path. | [`Palette::operator()`][palette] |
| Color reuse | [ ] Reuse resolved colors for repeated draws of the same snapshot. Rebuild them when the diagnostic, range, or palette changes. | [`ParticleRenderer::initialize` and `setColorizer`][particle] |
| Depth order | [ ] Add ordering by camera direction if a projected 3D view needs depth-dependent overlap. Preserve position, color, and particle identity across the sort. | [`ParticleRenderer::initialize` and `render`][particle] |
| Camera framing | [ ] Add fit-to-data after manual camera control works. Verify that the sample's bounds fit after a resize and handle zero or one particle. | [`OrthoCamera::estimateFov` and `project`][camera] |
| Optional particle overlays | [ ] When a view needs them, add a grid, selected-particle highlight, or selected velocity vector. Read the attractor and ghost branches only if Physix needs those drawable types. | [`ParticleRenderer::initialize` and `render`][particle] |

## 3. OpenSPH rendering paths to evaluate after the disc view

| Feature | Small step to try | Source to read |
| --- | --- | --- |
| Smooth particle footprint | [ ] Choose a radial falloff and a display radius, then verify that a single footprint fades to zero at its edge. Reuse the disc quad for soft alpha. | [`VolumeRenderer::initialize` and `shade`][volume], [SDL vertex shader][sdlvert] |
| Emission | [ ] Accumulate palette-colored footprints. Verify overlap with two particles and choose how brightness should change with radius. OpenSPH uses a ray chord and a reference radius derived from mass and material reference density, with corrections for enlarged support spheres. | [`VolumeRenderer::initialize` and `shade`][volume] |
| Absorption | [ ] If the view needs obscuration, study back-to-front attenuation before adding it. OpenSPH attenuates the accumulated color exponentially, then adds the current contribution. Check two particles at known depths. | [`VolumeRenderer::shade`][volume] |
| Smooth surface | [ ] Accumulate footprints into an offscreen scalar texture and composite a threshold with a soft edge for a continuous silhouette. Check a single particle and two overlapping particles. | [SDL offscreen passes][sdlbloom], [`RayMarcher::shade` and `intersect`][surface], [`ContourRenderer::render`][contour] |
| Contour or mesh diagnostics | [ ] Evaluate 2D isolines for a scalar plot, or 3D triangulation for a surface diagnostic, when the view requires either output. | [`ContourRenderer`][contour], [`MeshRenderer`][mesh] |
| Playback and export | [ ] Feed a sequence of accepted snapshots through the same live frame input. If image export is needed, define where a completed image is captured and saved. | [`AnimationJob::evaluate`][jobs], [`Movie::renderImpl`][movie] |

Additive 2D footprints are a first emission effect. The OpenSPH volume code also uses depth, attenuation, and occlusion. Select those steps according to the image the Physix view needs.

## 4. SWIFT SPH interaction map

Read the four stages in this order. Start with `FixedHSolver::evaluate` to follow the Physix call sequence, then use `AdaptiveHSolver::evaluate` for the closest comparison with SWIFT Minimal's per-particle `h`.

1. **Density.** SWIFT's `runner_iact_density` accumulates mass-weighted kernel values using each receiving particle's `h`. `hydro_end_density` adds the self contribution and applies the `h^-d` normalization in `d` dimensions. `runner_do_ghost` adjusts `h`, normally against a kernel-weighted number count. It also has a mass-weighted option that uses `rho / m` in the count. Physix's `sum_density` uses a shared `h` and octree queries. `solve_smoothing_length` uses a mass-density constraint in the adaptive solver. Compare the neighbor criterion and the grad-h term together. [SWIFT pair density][iact] · [density finalization][hydro] · [smoothing iteration][ghost] · [Physix fixed-h][fixed] · [Physix adaptive-h][adaptive]
2. **Pressure and sound speed.** SWIFT's `hydro_prepare_force` caches both quantities from the completed density and current `u`. With the ideal-gas EOS selected, pressure is `P = (gamma - 1) * rho * u`. Physix's `compute_thermodynamics` uses that form and selects `gamma` by material ID. [SWIFT force preparation][hydro] · [ideal-gas EOS][eos] · [Physix thermodynamics][fixed]
3. **Force and heating.** SWIFT's `runner_iact_force` combines both particles' `P / rho^2` terms, their individual kernel gradients, and grad-h corrections. It adds signal-velocity viscosity for approaching pairs, with a Balsara switch that reduces viscosity in shear. Physix's `accumulate_adaptive_rates` is the closest place to compare gradients and corrections. Both Physix paths use the existing Monaghan viscosity and accumulate viscous heating in the pair loop. SWIFT also accumulates pressure work there. Physix applies pressure work afterward in `finish_energy_and_timestep` as `-(P / rho) * div(v)`. [SWIFT pair force and energy][iact] · [Physix fixed-h pair rates and energy][fixed] · [Physix adaptive pair rates][adaptive]
4. **Advance internal energy.** SWIFT's `hydro_kick_extra` advances `u` using `u_dt` and applies thermal limits. In Physix, `System::evaluate_sph_derivatives` puts `energy_rate` into the packed state derivative for the selected integrator. Use this as a source comparison when checking coupled steps. [SWIFT thermal kick][hydro] · [Physix system integration][system]

Physix already has all four stages. Use the checks below to identify which behavior needs a change for a particular simulation.

| Feature | Current Physix code and next check | SWIFT reference |
| --- | --- | --- |
| Kernel support | [ ] Document the comparison before comparing kernel values. Physix uses support at `2h`. SWIFT uses `kernel_gamma * h`, with gamma set by kernel and dimension. Compare the same physical support radius. | [`kernel_gamma` and kernel evaluation][kernel], [`runner_iact_density`][iact] |
| Normalization and gradient | [ ] Check `kernel_normalization`, `kernel_shape`, and `kernel_gradient_factor` in [Physix][fixed]. Verify scaling and the zero-separation limit. A physically 2D solver would need an explicit dimension choice. XY rendering can use the current 3D solver. | [Kernel definitions][kernel] |
| Density neighbors | [ ] Keep the existing radius query. Check pairs inside and outside support and compare density with a direct sum on a small fixture. | [`runner_iact_density`][iact] |
| Density self term | [ ] Verify an isolated particle gives `rho = m * W(0, h)` in the [fixed-h sum][fixed]. SWIFT adds the self contribution during density finalization. | [`hydro_end_density`][hydro] |
| Adaptive smoothing | [ ] Compare how each scheme chooses `h` and handles bounds. Use an unequal-mass fixture to see how the default SWIFT number count and Physix mass-density constraint affect `h`. Check the alternative SWIFT mass-weighted option separately if evaluating it. | [`runner_do_ghost`][ghost], [Physix `solve_smoothing_length`][adaptive] |
| Grad-h correction | [ ] Compare Physix's per-particle `omega` and SWIFT's pair-dependent correction before changing pressure coefficients. Check a pair with unequal smoothing lengths and separation inside only one support. | [`hydro_prepare_force`][hydro], [`runner_iact_force`][iact] |
| Pressure and sound speed | [ ] Verify `compute_thermodynamics` against the intended material law. Physix currently derives pressure and sound speed from density, specific internal energy, and the material's adiabatic index. Review the user's material equations when a run needs another law. | [`hydro_prepare_force`][hydro], [Physix thermodynamics][fixed] |
| Symmetric pressure force | [ ] Check one unequal-mass pair and confirm equal and opposite forces by comparing `m * acceleration`. Read Physix's fixed and adaptive force loops alongside the SWIFT pair update. | [`runner_iact_force`][iact] |
| Artificial viscosity | [ ] Verify approaching and separating pairs in Physix's `standard_viscosity`. Compare the existing Monaghan coefficients with SWIFT Minimal's signal velocity and Balsara switch. Consider a switch only if a chosen case shows a need to suppress viscosity in shear. | [`runner_iact_force`][iact], [`hydro_prepare_force`][hydro], [Physix viscosity][fixed] |
| Pressure work | [ ] Check that compression raises specific internal energy and expansion lowers it in a pressure-only case. Trace the divergence accumulation into `finish_energy_and_timestep`. | [`runner_iact_force` energy terms][iact], [Physix energy finalization][fixed] |
| Viscous heating | [ ] Compare a converging pair with viscosity enabled and disabled. Check that dissipated mechanical energy contributes to specific internal energy and that each particle receives its mass-weighted contribution. | [`runner_iact_force` energy terms][iact], [Physix pair rates][fixed] |
| Hydro timestep | [ ] Compare SWIFT's signal-speed CFL limit with Physix's sound-speed and divergence limits. Use existing [system tests][tests] to choose a repeatable comparison. Route any change through the solver's current `suggested_dt` output. | [`hydro_compute_timestep`][hydro], [Physix timestep calculation][fixed] |
| Integration | [ ] Trace how [`System`][system] applies hydro acceleration and energy rates at trial states, and use its existing integrator interface for the first live run. Check that the rendered snapshot describes the accepted state. | [Physix `System`][system], [existing SPH integration tests][tests] |

## 5. Live mixed-system verification

- [ ] Verify static discs and laptop controls before connecting the solver.
- [ ] Draw a central body and an orbiting body from an accepted Physix state, then advance gravity. Keep a bounded trail of accepted positions for each selected body. Draw connected line segments with the same camera and keep each trail separate. [Asteroid belt demo][belt] · [Trajectory types][trajectory] · [SDL vertex upload example][sdllines]
- [ ] Draw a paused gas snapshot colored by density. Verify low, middle, and high palette values. Reuse the snapshot while panning or zooming. [Physix sampling][sampling]
- [x] Configure the SPH solver through `System::Builder` and advance the mixed system with `step(dt, integrator)`. Read ordinary bodies with `sample_bodies()` and gas with `sample_gas()` so each particle is drawn once. [Physix `System`][system] · [Mixed-state tests][tests] · [System renderer][renderer]
- [ ] Assemble mixed frames at one accepted simulation time. If diagnostic sampling runs less often than physics, keep the ordinary-body data from the same sampled time for the combined frame. Check the frame timestamp before drawing.
- [ ] Compare an overview and close-up of the same accepted state. If small orbiting bodies disappear at overview scale, try a minimum marker size in drawable pixels. Add the smooth gas view after the disc view works.
- [ ] Measure gravity, hydro, diagnostic sampling, upload, and drawing before increasing particle count. Use [indexed instancing][sdlinstance], [compute sprite preparation][sdlcompute], or [indirect drawing][sdlindirect] as references only when measurements point to that part of the frame.
- [x] Verify a scripted 10,000-particle split with GPU field readback. The current demo uses the same surface shader for a live post-impact debris disk. Softened Barnes–Hut gravity and inelastic contact mergers advance the parcels in dimensionless units. [Accretion demo](../demos/renderer.cpp) · [Surface shader](../render/shaders/surface.frag.hlsl)

[sdlpull]: ../../../gh-clones/SDL_gpu_examples/Examples/PullSpriteBatch.c
[sdlvert]: ../../../gh-clones/SDL_gpu_examples/Content/Shaders/Source/PullSpriteBatch.vert.hlsl
[sdlfrag]: ../../../gh-clones/SDL_gpu_examples/Content/Shaders/Source/TexturedQuadColor.frag.hlsl
[sdlloop]: ../../../gh-clones/SDL_gpu_examples/Examples/main.c
[sdlcommon]: ../../../gh-clones/SDL_gpu_examples/Examples/Common.c
[sdlresize]: ../../../gh-clones/SDL_gpu_examples/Examples/WindowResize.c
[sdlcompile]: ../../../gh-clones/SDL_gpu_examples/Content/Shaders/Source/compile.sh
[sdlcmake]: ../../../gh-clones/SDL_gpu_examples/CMakeLists.txt
[sdlbloom]: ../../../gh-clones/SDL_gpu_examples/Examples/Bloom.c
[sdllines]: ../../../gh-clones/SDL_gpu_examples/Examples/BasicVertexBuffer.c
[sdlinstance]: ../../../gh-clones/SDL_gpu_examples/Examples/InstancedIndexed.c
[sdlcompute]: ../../../gh-clones/SDL_gpu_examples/Examples/ComputeSpriteBatch.c
[sdlindirect]: ../../../gh-clones/SDL_gpu_examples/Examples/DrawIndirect.c
[particle]: ../../../gh-clones/OpenSPH/gui/renderers/ParticleRenderer.cpp
[camera]: ../../../gh-clones/OpenSPH/gui/objects/Camera.cpp
[colorizer]: ../../../gh-clones/OpenSPH/gui/objects/Colorizer.h
[palette]: ../../../gh-clones/OpenSPH/gui/objects/Palette.cpp
[volume]: ../../../gh-clones/OpenSPH/gui/renderers/VolumeRenderer.cpp
[surface]: ../../../gh-clones/OpenSPH/gui/renderers/RayMarcher.cpp
[contour]: ../../../gh-clones/OpenSPH/gui/renderers/ContourRenderer.cpp
[mesh]: ../../../gh-clones/OpenSPH/gui/renderers/MeshRenderer.cpp
[jobs]: ../../../gh-clones/OpenSPH/gui/jobs/RenderJobs.cpp
[movie]: ../../../gh-clones/OpenSPH/gui/objects/Movie.cpp
[iact]: ../../../gh-clones/SWIFT/src/hydro/Minimal/hydro_iact.h
[hydro]: ../../../gh-clones/SWIFT/src/hydro/Minimal/hydro.h
[ghost]: ../../../gh-clones/SWIFT/src/runner_ghost.c
[eos]: ../../../gh-clones/SWIFT/src/equation_of_state/ideal_gas/equation_of_state.h
[kernel]: ../../../gh-clones/SWIFT/src/kernel_hydro.h
[system]: ../core/system/system.h
[renderer]: ../render/system_renderer.h
[sampling]: ../core/sph/sampling.h
[fixed]: ../core/sph/sph.cpp
[adaptive]: ../core/sph/adaptive_sph.cpp
[tests]: ../tests/system_test.cpp
[cmake]: ../cmake/Physix.cmake
[belt]: ../demos/asteroid_belt.cpp
[trajectory]: ../core/plot/trajectory.h
