# BRDF Project — Chat Context Dump

**Date saved:** 2026-05-08
**Deadline:** 2026-05-10 (2 days from save)
**Project root:** `/home/student/brdf_project`

This file captures the full state of work on the CSE 328 final project (data-driven BRDF renderer using MERL 100). Reading this should get a fresh Claude session up to speed without re-deriving everything.

---

## 1. Project Overview

CSE 328 final project (Stony Brook, Prof. Hong Qin). Interactive OpenGL renderer that uses the **MERL 100 measured BRDF database** (Matusik 2003) instead of analytical models like Phong. 6 shapes × 6 materials, 1 directional + 2 point lights, one light interactively movable.

Spec: `BRDF_PROJECT_SPEC.md`. Built on the HW3 starter (OpenGL 4.1 core, GLFW, GLEW, GLM, CMake). Runs on Linux/Ubuntu.

**Critical do-not-touch files** (per spec §4.2): `Renderable.h`, `GLShape.h`, `Camera.h`, `Shader.h`.

---

## 2. Phase Status

- ✅ **Phase 0** — HW3 starter builds and runs
- 🟡 Phase 1 — code read (assumed done in practice)
- ✅ **Phase 2** — all 6 shapes added (Sphere, Cube, Octahedron, Torus, Cylinder, Tetrahedron)
- ✅ **Phase 3** — multi-light Phong (1 directional + 2 point) — see issue #2 below
- ✅ **Phase 4** — full MERL 100 already on disk at `BRDFDatabase/brdfs/` (3.3 GB, 100 `.binary` files)
- ✅ **Phase 5** — CPU MERL loader (`MerlBRDF`) verified
- ✅ **Phase 6** — Rusinkiewicz `(l,v,n) → (θ_h, θ_d, φ_d)` conversion verified on CPU
- ✅ **Phase 7** — MERL data uploaded as `GL_TEXTURE_3D` (`MerlTexture`)
- ✅ **Phase 8** — `merl.frag.glsl` renders one MERL object correctly (alumina tetrahedron — visually verified, two faces with different brightnesses)
- ⏸ **Phase 9** — visual sanity checks against published MERL imagery (in progress, see issue #1)
- 🟡 **Phase 10** — all 6 shapes use distinct MERL materials (code in place, but appearance is dim/issue under investigation — see issue #1)
- ❌ Phase 11 — interactive light movement (I/K/J/L/U/O keys) — not started
- ❌ Phase 12 — polish (MSAA, ambient tuning) — not started
- ❌ Phase 13 — README finalized with screenshots — README mostly done from before, needs screenshots
- ❌ Phase 14 — submitted to Brightspace

---

## 3. Files I Added/Modified This Session

### Added
- `include/brdf/MerlBRDF.h` + `src/brdf/MerlBRDF.cpp` — CPU loader for `.binary` files. Validates dims (90×90×180), applies MERL scale factors (`R/=1500`, `G·1.15/1500`, `B·1.66/1500`), converts double→float, stores RGB-interleaved in `(phi_d=180, theta_d=90, theta_h=90)` layout. Provides `sample(int,int,int)`, `evaluate(l,v,n)` (CPU Rusinkiewicz mirror of `BRDFRead.cpp`), `interleavedData()`, `kThetaH/kThetaD/kPhiD/kSamples` constants, scale-factor constants.
- `include/brdf/MerlTexture.h` + `src/brdf/MerlTexture.cpp` — GPU 3D-texture wrapper. RAII, non-copyable, movable. Constructor uploads via `glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB32F, 180, 90, 90, 0, GL_RGB, GL_FLOAT, ...)`. `GL_LINEAR` filtering, `GL_CLAMP_TO_EDGE` on all axes. `bind(unit)` activates and binds.
- `src/shader/merl.frag.glsl` — fragment shader. Implements rendering equation per pixel: `ambient + Σ_k [ f(l_k, v) · L_k · max(0, n·l_k) ]`. `evaluateMERL(l,v,n)` does the half-vector + Rusinkiewicz conversion and texture lookup. UVW mapping: `uvw = (φ_d/π, θ_d/(π/2), sqrt(θ_h/(π/2)))` matching the texture layout. Reinhard tone-mapping then sRGB gamma.
- `tools/test_merl_load.cpp` — standalone CPU test, no GL deps. Loads any MERL `.binary` file and prints sample values + `evaluate(l,v,n)` for a few canonical cases. Verified working on red-plastic, chrome, blue-rubber, alumina-oxide, gold-metallic-paint.

### Modified
- `CMakeLists.txt` — added `BRDF` source set and `test_merl_load` executable target.
- `include/app/App.h` — forward-declared `MerlTexture`. Added `pMerlShader`, `pSphereMerlShader`, `merlTextures` (vector of unique_ptrs). Added explicit `~App()` declaration so destructor compiles in TU that has the complete `MerlTexture` type.
- `src/app/App.cpp` — included `brdf/MerlBRDF.h` and `brdf/MerlTexture.h`. Compiles `pMerlShader` (`mesh.vert + merl.frag`) and `pSphereMerlShader` (`sphere.vert + sphere.tesc + sphere.tese + merl.frag`). Defined `~App() = default` out of line. Bumped lighting (sun intensity 2→6, point lights 1→4 each — see notes). All 6 shapes now use MERL shaders. Material assignment per spec:
  - shapes[0] Sphere → chrome
  - shapes[1] Cube → gold-metallic-paint
  - shapes[2] Torus → red-plastic
  - shapes[3] Tetrahedron → alumina-oxide
  - shapes[4] Octahedron → green-fabric
  - shapes[5] Cylinder → blue-rubber

  In `render()`, calls `uploadLitShaderUniforms()` for both merl shaders, then `setInt("merlTexture", 0)` on each. In the loop, `merlTextures[i]->bind(0)` before each shape's `render()`.
- `src/shader/merl.frag.glsl` — `kAmbientStrength` raised 0.05 → 0.15 to keep shadowed regions visible with measured-data albedos.
- `README.md` — phase tracker updated through Phase 6.

### Memory files written
- `~/.claude/projects/-home-student/memory/MEMORY.md` — index
- `~/.claude/projects/-home-student/memory/brdf_project.md` — project context
- `~/.claude/projects/-home-student/memory/brdf_data_location.md` — data location
- `~/.claude/projects/-home-student/memory/brdf_resume_state.md` — earlier resume state (now superseded by this file)

---

## 4. Open Issues / Things to Debug Next Session

### Issue #1 — All 6 MERL shapes look "dull" and the sphere may be invisible
User feedback after Phase 10 wiring: *"the sphere isn't here at all, everything else is not here, they all look dull"*. Last attempt to brighten via lighting tweaks (sun 2→6, points 1→4, ambient strength 0.05→0.15) — user reported still dull and sphere still invisible.

**Hypotheses (ordered by likelihood):**
1. **`pSphereMerlShader` may have linking/compile issue silently.** The `Shader` class throws on compile errors, but a quick stderr capture of `./build/hw3` returned no output before the launcher closed — investigate by adding explicit `std::cerr` print after each shader construction, OR wrap in try/catch around `App::initializeShadersAndObjects()` and print `e.what()`. Look at the actual stderr the user sees in their terminal (NOT through Claude's launcher — Claude's `run_in_background` was returning exit-code-144 noise that obscured real errors).
2. **The merl shader's UVW frame convention may differ subtly from MERL's `BRDFRead.cpp` convention** — for isotropic materials this should be a no-op (rotation around N is symmetry), but if there's a bug producing NaN somewhere in `buildTangentFrame()` near the singularity, pixels could go black. Add a debug output that visualizes one of `theta_h`, `theta_d`, `phi_d` as a color and inspect.
3. **The chrome sphere is correct but visually unimpressive at the current camera angle**: chrome has ~0.001 off-peak f and only the specular peak is bright. Most of the sphere should look near-black. The "sphere isn't here at all" complaint might literally be that the sphere is **dim enough to blend with the dark background** — try changing `glClearColor` to a brighter color temporarily, or swap chrome for something more diffuse on the sphere just to confirm geometry/shading is wired up.
4. **The "dull" complaint about the other 5 may be aesthetic preference** — measured BRDFs simply have lower diffuse f than Phong's `(diff + 0.5*spec)`. Lights 6×/4× may not be enough. Consider sun=10, points=8, or skipping Reinhard tone mapping entirely so values clip naturally.

**Diagnostic that worked previously:** when only the alumina tetrahedron used MERL (Phase 8 single-shape), the user **could** see two faces with different brightnesses. So the merl pipeline DID render correctly for at least one shape, with at least one material, in that configuration. Comparing what changed between that working state and the current "all 6" state is the fastest path to root cause:
- Added `pSphereMerlShader` (new shader)
- Sphere model uses different shader pipeline than before
- 5 other materials added, 5 other textures uploaded

**Concrete next-session debug script:**
```bash
cd /home/student/brdf_project
./build/hw3 2>&1 | tee /tmp/hw3.log
# In another terminal, view the window and inspect /tmp/hw3.log for stderr.
```

### Issue #2 — Sphere phong rendering is dim (pre-existing, Phase 3 era)
Even before any Phase 7+ work, the sphere alone (using `pSphereShader = sphere.vert + sphere.tesc + sphere.tese + phong.frag`) renders dim/uniform compared to the other 5 shapes which use `mesh.vert + phong.frag` and look bright. The other 5 shapes render correctly. README marked Phase 3 done but it was apparently not visually verified.

The math in `sphere.tese.glsl`:
```glsl
ourNormal = vec3(transpose(inverse(model)) * vec4(pos, 1.0f));
```
For *pure translation* models, this expression reduces correctly to `pos` (the unit-sphere direction since `center=(0,0,0)`). So the normal IS correct for the current setup. The dimness is therefore likely due to `ourColor` being set to `(1.0, 0.5, 0.31)` which tints output dimmer than other shapes.

This issue becomes **moot** for the final project deliverable since Phase 10 puts the sphere on `pSphereMerlShader` (chrome) which doesn't use `ourColor` at all. So Issue #2 only matters if reverting any shape to phong as fallback.

---

## 5. Known Expected Behaviors (Don't "Fix" These)

- **Tetrahedron + chrome looks nearly black** — chrome is essentially a mirror. Flat faces have constant N, so each face sits at ONE point on the BRDF. Off-peak f for chrome is ~0.001; peak is ~722. The face flashes blindingly bright only when the camera/light geometry creates `h ≈ N` for that face. Verified via CPU test in `tools/test_merl_load.cpp`: `chrome.binary` mirror reflection at 45° = (722, 839, 240); off-peak grazing = (0.000557, 0.000436, 0.000434). The spec assigns chrome → sphere because a sphere's smoothly-varying N gives the highlight a continuous range of pixels to sit on, producing the iconic chrome look.
- **Tetrahedron with ANY MERL material is flat-shaded per face** — that's correct. Tetrahedron geometry uses one face normal per triangle (`fn = normalize(cross(v2-v1, v3-v2))` in `Tetrahedron.cpp`). Smooth shading would be physically wrong on flat-faced geometry.
- **No separate "diffuse" and "specular" code paths in `merl.frag.glsl`** — the user asked about this. In data-driven rendering, both lobes are baked into the measured `f(l, v)` itself. A material with broad slowly-varying f reads as "diffuse" (alumina, blue-rubber), sharp narrow peak reads as "specular" (chrome), both → "diffuse + specular" (red-plastic, gold-paint). The Lambert `cos(θ_i)` term in the rendering equation is *foreshortening* (geometric), not a diffuse-reflection term.
- **Diffuse f values around 0.1 are correct** — real measured albedos are << 1.0. Phong's hand-tuned `(k_d=1.0)` overestimates albedo. This is *why* MERL data looks "dimmer" than Phong with the same lighting setup.

---

## 6. Build / Run Commands (from project root)

```bash
# Configure (only after a fresh checkout or CMakeLists change):
cd build && cmake .. -DCMAKE_BUILD_TYPE=Release && cd ..

# Incremental build:
cd build && make -j && cd ..

# Run main app — MUST be from project root because shaders and data load via
# relative paths (e.g., "src/shader/merl.frag.glsl", "BRDFDatabase/brdfs/...").
./build/hw3

# CPU-only loader test (no GL context needed):
./build/test_merl_load BRDFDatabase/brdfs/red-plastic.binary
./build/test_merl_load BRDFDatabase/brdfs/chrome.binary
./build/test_merl_load BRDFDatabase/brdfs/alumina-oxide.binary
# ... etc, any of the 100 .binary files in BRDFDatabase/brdfs/
```

The CMake project is named `hw3` (legacy from HW3 starter). The compiled binary is `build/hw3`. The README notes this and that it'll be renamed to `brdf_project` later — but the executable name is not graded.

---

## 7. Important Implementation Details to Remember

### Texture layout & UVW mapping
The MERL `.binary` file stores 3 planar `double` arrays (R, G, B) with flat indexing `ind = phi_d_idx + theta_d_idx*180 + theta_h_idx*180*90`. So innermost varies = `phi_d`. After `MerlBRDF::loadFromFile`, data is repacked to RGB-interleaved with the same ordering, so it uploads directly to a `(width=180, height=90, depth=90)` 3D texture without any reshuffle. The shader's UVW must match: `uvw.s = phi_d/π`, `uvw.t = theta_d/(π/2)`, `uvw.r = sqrt(theta_h/(π/2))`. The original `BRDF_PROJECT_SPEC.md` had `glTexImage3D(... 90, 90, 180 ...)` and `uvw = (sqrt(thetaH/HALF_PI), thetaD/HALF_PI, phiD/PI)` which is **inconsistent** with the file's natural layout — my implementation chose the consistent ordering.

### MERL scale factors (don't forget!)
```cpp
static constexpr double kScaleR = 1.0  / 1500.0;
static constexpr double kScaleG = 1.15 / 1500.0;
static constexpr double kScaleB = 1.66 / 1500.0;
```
Applied in `MerlBRDF::loadFromFile()`. Without these, colors are wildly wrong (mostly looks dim/wrong-tinted).

### Negative-value clamping
The reference `BRDFRead.cpp` warns about "Below horizon" negative values. We clamp to 0 in `MerlBRDF::loadFromFile()` so the texture stays well-behaved.

### Why MerlTexture is separate from MerlBRDF
MerlBRDF has zero GL dependencies — `tools/test_merl_load.cpp` links against it without needing GL. MerlTexture pulls in `<glad/glad.h>` and is only needed by the main app.

### App destructor must be out-of-line
`App` holds `unique_ptr<MerlTexture>` with only forward declaration in `App.h`. The destructor needs the complete type, so it's declared in `App.h` and defined as `App::~App() = default` in `App.cpp` after the `MerlTexture.h` include.

---

## 8. Recommended Path to Completion (to hit 5/10 deadline)

1. **Fix Issue #1 (all 6 dim/sphere invisible).** Highest priority. Most likely a shader compile error on `pSphereMerlShader` or a NaN in `evaluateMERL`. Capture user-side stderr of `./build/hw3` (NOT through Claude's launcher). If sphere still doesn't render, temporarily replace `pSphereMerlShader` with `pMerlShader` (drop sphere tessellation, render with the basic mesh shader path even though the sphere class won't be friendly to it) — or flip the sphere onto Phong fallback to confirm geometry visibility.
2. **Phase 11 — interactive light movement.** Spec §6 has the full key bindings (I/K/J/L/U/O for one of the point lights). Trivial — modify `App::processKeyInput()` and update `pointLights[i].position` per frame. Also display a small wireframe sphere at the controllable light's position so the user can see where it is.
3. **Phase 12 — polish.** Reinhard already in shader. Gamma already in shader. Tune `kAmbientStrength` and ambient color. Enable MSAA via `glfwWindowHint(GLFW_SAMPLES, 4)` in `Window.cpp` (or wherever the GLFW window hints are set).
4. **Phase 13 — README screenshots.** Take 2–3 screenshots showing all 6 materials, then close-ups of chrome and gold-paint highlights, then the same with the controllable light moved to grazing.
5. **Phase 14 — submit to Brightspace.** Zip per `<sbuid>_brdf_project.zip` naming, upload before 5/10.

Time estimate: with Issue #1 fixed in ~1–2 hours, the remaining work is ~3–4 hours of straightforward additions. Should comfortably fit in 2 days.

---

## 9. References (cite in final README)

- Kajiya 1986 — "The Rendering Equation" — SIGGRAPH 1986
- Matusik, Pfister, Brand, McMillan 2003 — "A Data-Driven Reflectance Model" — TOG 22(3) — the MERL paper
- Rusinkiewicz 1998 — "A New Change of Variables for Efficient BRDF Representation" — Eurographics WR
- Burley 2012 — "Physically-Based Shading at Disney" — SIGGRAPH 2012 Course Notes
- Phong 1975 — "Illumination for Computer Generated Pictures" — CACM
- Official MERL `BRDFRead.cpp` — at `BRDFDatabase/code/BRDFRead.cpp` in this repo
