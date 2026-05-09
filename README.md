# Data-Driven BRDF Renderer

Your Name (Please replace with your name.)

Your SBU ID (Please replace with your 9-digit SBU ID.)

Your Email (Please replace with your email.)

CSE 328 Final Project — Spring 2026 (Professor Hong Qin)
Deadline: 5/10/2026

---

## 1. Project Overview

An interactive OpenGL renderer that demonstrates **data-driven BRDF rendering** using the **MERL 100 measured BRDF database** (Matusik et al. 2003). Seven geometric objects — sphere, rounded cube (superellipsoid), torus, trefoil knot, cinquefoil knot, cylinder, plus a bonus Newell Utah teapot — are each assigned a different measured material. Every shape has smooth normals so the measured BRDF varies continuously across the surface, revealing the material's full character; flat-faced shapes (cube, tetrahedron, octahedron) were intentionally replaced with smooth-normal procedural surfaces because each flat face would otherwise yield a uniform color (a single BRDF sample), hiding the very thing this project is meant to show. The scene is lit by one warm directional sun plus three colored point lights (key, rim, fill); one point light is interactively movable so you can watch how each measured material responds to changing illumination. The black backdrop is a deliberate "studio / dark-room" aesthetic that lets the BRDF highlights read cleanly without environmental clutter.

"Data-driven" means the BRDF `f(l, v)` in the rendering equation is sampled from measured data stored in 3D textures, not computed from analytical models such as Phong, Cook-Torrance, GGX, or Disney.

The full design and phase-by-phase implementation plan for this project lives in [`BRDF_PROJECT_SPEC.md`](./BRDF_PROJECT_SPEC.md). This README is the user-facing document.

## 2. The Rendering Equation

The mathematical centerpiece of the project. The full form (Kajiya 1986):

```
L_o(x, ω_o) = L_e(x, ω_o) + ∫_Ω f(x, ω_i, ω_o) · L_i(x, ω_i) · cos(θ_i) dω_i
```

Specialized for direct lighting from point/directional sources (what the fragment shader implements):

```
pixel_color = ambient_hack + Σ_k [ f(l_k, v) · L_k · max(0, n · l_k) ]
```

Where:
- `ambient_hack` — small constant standing in for indirect global illumination
- `f(l_k, v)` — **the BRDF; the slot filled by the MERL lookup**
- `L_k` — light k's color × intensity
- `max(0, n · l_k)` — Lambert's cosine foreshortening term
- `l_k`, `v`, `n` — unit vectors to light, to camera, surface normal

Each term in the equation maps directly to a line in `src/shader/merl.frag.glsl`.

## 3. Why Data-Driven

Analytical models like Phong (1975) capture lighting with empirical lobes and ad-hoc parameters (`k_s`, `k_d`, shininess exponent) that are tuned by hand and do not correspond to physical measurements. Even modern analytical models (Cook-Torrance, GGX, Disney) are simplifications fit to measured data. By looking up `f(l, v)` directly from MERL's measurements of real material samples, this renderer avoids the modeling error inherent in any closed-form BRDF — the price is a 33 MB lookup table per material instead of a handful of parameters.

## 4. The MERL Database

MERL (Matusik et al. 2003) is a database of 100 isotropic BRDFs measured from real material samples. Each material is stored as a 3D table of `90 × 90 × 180` RGB triplets indexed by Rusinkiewicz half-difference coordinates `(θ_h, θ_d, φ_d)` (Rusinkiewicz 1998), which concentrates samples near the specular peak. Files are little-endian binary: 12-byte header (`int32` dimensions) followed by `90·90·180·3` `double`s, with internal scale factors (`R/=1500`, `G/=1.15·1500`, `B/=1.66·1500`) that must be applied after reading.

## 5. Scene Composition & Materials

The scene contains **seven shapes**, all with smooth normals so each measured BRDF can show its full angular character. Three of the spec's flat-faced shapes (cube, tetrahedron, octahedron) were replaced with smooth-normal procedural surfaces (rounded cube, trefoil knot, cinquefoil knot); the originals' classes (`Cube.cpp`, `Tetrahedron.cpp`, `Octahedron.cpp`) remain in the codebase as available alternatives but are not instantiated by default. A bonus Newell Utah teapot (the canonical graphics test object since 1975) sits below the main grid as a hero piece.

Layout: **4 + 3 rows** — four shapes in the top row, three in the bottom row.

| Slot              | Shape                                     | MERL material                     | What it demonstrates                                              |
|-------------------|-------------------------------------------|-----------------------------------|-------------------------------------------------------------------|
| Top, slot 1       | Sphere                                    | `chrome.binary`                   | Pure metallic mirror — sharp specular peak on smooth normals       |
| Top, slot 2       | **Rounded cube** (superellipsoid)         | `specular-blue-phenolic.binary`   | Lacquered phenolic gloss; smooth-cubey silhouette with highlight sweep across rounded faces |
| Top, slot 3       | Torus                                     | `red-plastic.binary`              | Saturated diffuse + crisp specular ring                            |
| Top, slot 4       | **Teapot** (Newell Bezier patches)        | `specular-orange-phenolic.binary` | Lacquered orange phenolic — same family as the cube's blue-phenolic but in a warm gold-orange tone. Crisp specular highlights sweep across the body / spout / lid edges where lights reflect at the right angle |
| Bottom, slot 1    | **Trefoil knot** (torus knot p=2, q=3)    | `pearl-paint.binary`              | Pearlescent paint on a 3-lobed knot — every direction of curvature samples a different BRDF point |
| Bottom, slot 2    | **Cinquefoil knot** (torus knot p=3, q=5) | `green-acrylic.binary`            | Semi-gloss acrylic on a five-lobed knot — paired with the trefoil for a visual rhyme of "same family, different complexity" |
| Bottom, slot 3    | Cylinder                                  | `two-layer-silver.binary`         | Silver under a clear lacquer — smooth metallic falloff             |

The chrome sphere reads correctly as mostly-dark with floating highlights — chrome in a dark room *is* mostly dark since there is nothing for the mirror to reflect.

## 6. Build Instructions

Tested on Linux (Ubuntu/Mint). Dependencies:

```bash
sudo apt install build-essential cmake libglew-dev libglfw3-dev libglm-dev \
                 mesa-common-dev libglu1-mesa-dev mesa-utils \
                 libx11-dev libxi-dev libxrandr-dev
```

Build:

```bash
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make
cd ..
./build/hw3
```

The binary is currently named `hw3` because the CMake `project()` directive is inherited from the HW3 starter; it will be renamed to `brdf_project` as part of the implementation.

**Run from the project root**, not from `build/` — shaders, `var/` files, and the MERL `BRDFDatabase/brdfs/` directory are all loaded by paths relative to the working directory.

**VM / software-rendering note:** this project was developed on a Linux VM with `Mesa 21.2.6 (LLVMpipe / SVGA3D)`. The OpenGL tessellation pipeline is silently broken on that driver — see Section 8 (Implementation Notes) for the workaround. On hardware-accelerated drivers everything works as expected.

## 7. Controls

| Input                     | Action                                  |
|---------------------------|-----------------------------------------|
| `W` / `S` / `A` / `D`     | Move camera forward / back / left / right |
| `Up` / `Down`             | Move camera up / down                   |
| Mouse drag                | Rotate camera                           |
| Scroll wheel              | Zoom                                    |
| `I` / `K`                 | Move controllable point light along Z   |
| `J` / `L`                 | Move controllable point light along X   |
| `U` / `O`                 | Move controllable point light along Y   |
| `0`                       | Showcase mode: return to the 7-shape grid view (default) |
| `1` – `7`                 | Showcase mode: switch to single-shape view of shape *N*; camera auto-snaps to a tidy framing |
| `F1`                      | Toggle directional sun on / off |
| `F2`                      | Toggle **left** stage light (`pointLights[0]` warm orange — the interactive one) |
| `F3`                      | Toggle **center** stage light (`pointLights[1]` cool blue) |
| `F4`                      | Toggle **right** stage light (`pointLights[2]` cool sky) |

**Showcase / tab mode.** Press a number key from `1` to `7` to focus on a single shape (1=sphere, 2=rounded cube, 3=torus, 4=trefoil knot, 5=cinquefoil knot, 6=cylinder, 7=teapot). The selected shape floats centered against the black backdrop with the camera auto-snapped to a clean studio framing. The 3 point lights also "follow" the active shape so the rig's relative geometry matches what it would be at the origin in grid mode (the sun is direction-only and doesn't need to move). Press `0` to return to the grid. After snapping, you can still move the camera with `WASD`/`Up`/`Down` for a closer or angled look.

**Light toggles** (`F1` – `F4`). Each light can be turned on or off individually so you can study how a single material responds to one specific light at a time — essential for understanding measured BRDFs. Disabled lights upload `intensity = 0` (no shader code change required); the change is purely on the C++ uniform-upload side. Useful experiments: turn off everything except `F1` (sun-only) to see how each material reads under a single overhead key, or turn off the sun and rim to isolate `pointLights[0]` while you move it around with `I/K/J/L/U/O`.

## 8. Implementation Notes

- **Lighting**: 1 warm directional sun (intensity 12) + 3 point lights arranged as a **horizontal stage-light row** at `y=3, z=5`: warm orange at `x=-3` (intensity 8, interactive), cool blue at `x=0` (intensity 6), cool sky at `x=+3` (intensity 6). The left stage light is interactively movable with I/K/J/L/U/O. In showcase mode the row "follows" the active shape so each single-shape view sees the same relative rig.
- **Vertex shader** (`mesh.vert.glsl`, reused from starter) passes world-space position and normal to the fragment shader.
- **Fragment shader** (`merl.frag.glsl`) implements the rendering equation:
  1. Loops over the directional light and all active point lights.
  2. For each light, computes `l`, evaluates `f(l, v)` via MERL lookup, multiplies by light color × intensity × `max(0, n·l)`.
  3. Adds a near-zero ambient term (`(0.02, 0.02, 0.02)` for the black-room aesthetic), applies an exposure factor of 2.5, clamps to `[0, 1]`, then gamma-corrects to sRGB. Reinhard tone-mapping was tried but crushes mid-tones for measured BRDFs (whose diffuse `f` is small ~0.1); a simple clamp preserves vivid color while still letting highlights clip naturally.
- **MERL lookup** (`evaluateMERL` in the fragment shader):
  1. Compute half vector `h = normalize(l + v)`, then `θ_h = acos(h · n)`.
  2. Build an orthonormal frame around `h`, project `l` into it.
  3. Recover `θ_d` from the projected z-component; `φ_d = atan2(l_y, l_x)` folded into `[0, π]` via reciprocity.
  4. Apply MERL's nonuniform `sqrt` warp on `θ_h`.
  5. Sample the bound `sampler3D` at `(φ_d/π, θ_d/(π/2), sqrt(θ_h/(π/2)))`. Texture layout is `(width=180, height=90, depth=90) = (φ_d, θ_d, θ_h)`.
- **CPU side** (`MerlBRDF` class) handles file reading, scale-factor application (`R/=1500`, `G·1.15/1500`, `B·1.66/1500`), double→float conversion, negative-value clamping, and RGB-interleaved repacking for direct upload. `MerlTexture` calls `glTexImage3D` with `GL_RGB32F` internal format, `GL_LINEAR` filtering, `GL_CLAMP_TO_EDGE` on all axes.
- **Lights** (`Light.h`) are plain CPU-side structs (`PointLight`, `DirectionalLight`); each frame they are uploaded as struct-array uniforms.
- **Sphere geometry — note**: the spec assumed an OpenGL tessellation-pipeline sphere (vert + tesc + tese + frag). On this development machine (Mesa 21.2.6 LLVMpipe in a VM), the tessellation pipeline silently produces zero fragments — programs link cleanly, draws raise no GL error, but no triangles reach the rasterizer. As a workaround the sphere was rewritten as a procedural CPU-generated UV-sphere mesh (`Sphere.cpp`) using the same `mesh.vert + merl.frag` pipeline as the other shapes. The original tess shader files (`sphere.vert.glsl`, `sphere.tesc.glsl`, `sphere.tese.glsl`) and the unused `pSphereShader`/`pSphereMerlShader` programs in `App.cpp` remain in the codebase but are no longer referenced.
- **Teapot** (`Teapot.cpp`) is procedurally generated from the public-domain Newell Bezier patch data (32 cubic patches, 306 control points). CPU evaluator computes position and analytical normal `n = normalize(cross(∂P/∂u, ∂P/∂v))` for each grid point, then stitches into triangles. Same `Mesh` inheritance pattern as Torus and Cylinder.
- **Rounded cube** (`RoundedCube.cpp`) is a superellipsoid with squareness exponent 0.5 (i.e. implicit form `|x|⁴ + |y|⁴ + |z|⁴ = 1`). Parametric form uses sign-preserving fractional powers; the analytical normal is `(sign(x)|x|³, sign(y)|y|³, sign(z)|z|³)` normalized.
- **Trefoil knot** (`TrefoilKnot.cpp`) sweeps a circular cross-section along the (p=2, q=3) torus-knot curve. Frenet-style frames are propagated via Rodrigues rotation along the curve so the tube doesn't twist erratically; outward-radial direction in the local frame gives the per-vertex normal directly.
- **Cinquefoil knot** (`CinquefoilKnot.h`, a thin wrapper around `TrefoilKnot.cpp` with `(p, q) = (3, 5)`) reuses the same swept-tube generator with parallel-transported Frenet-style frames. With p=3, q=5 instead of trefoil's p=2, q=3, the curve winds three times around the major axis while making five revolutions of the tube cross-section, producing a five-lobed knot.
- **MSAA** (4×) is enabled via `glfwWindowHint(GLFW_SAMPLES, 4)` + `glEnable(GL_MULTISAMPLE)` for smooth edges.

## 9. Known Limitations

Per the spec's "Out of Scope" list (`BRDF_PROJECT_SPEC.md` §5):

- **No global illumination.** Indirect lighting is approximated by a tiny constant ambient term — there is no path tracing, radiosity, or other multi-bounce computation. Color bleeding between objects is therefore absent.
- **No shadows of any kind.** No shadow maps, no shadow rays, no occlusion test in the rendering equation. Every light contributes regardless of whether other geometry is between the surface and the light.
- **No image-based lighting / environment maps.** Lights are explicit point and directional sources only.
- **Ambient is a hack.** A constant scalar standing in for indirect bounce — physically unjustified but visually necessary to keep shadowed sides from being pure black.
- **MERL 100 is isotropic only.** Anisotropic materials (brushed metal, hair, fabric weave) are not representable in this database — the BRDF parameterization assumes rotational symmetry around the surface normal.
- **No area lights.** All lights are point or directional sources.
- **Single fixed window size**; no viewport resize handling.
- **Tessellation pipeline avoided** — see Implementation Notes for why the sphere is now mesh-based.

## 10. References

- Kajiya, J. T. (1986). "The Rendering Equation." *SIGGRAPH 1986.*
- Matusik, W., Pfister, H., Brand, M., & McMillan, L. (2003). "A Data-Driven Reflectance Model." *ACM Transactions on Graphics 22(3).*
- Rusinkiewicz, S. (1998). "A New Change of Variables for Efficient BRDF Representation." *Eurographics Workshop on Rendering.*
- Burley, B. (2012). "Physically-Based Shading at Disney." *SIGGRAPH 2012 Course Notes.*
- Phong, B. T. (1975). "Illumination for Computer Generated Pictures." *CACM.*
- Newell, M. E. (1975). The Utah teapot — Newell's classic graphics test object, defined as 32 cubic Bezier patches. Public-domain control-point data widely published.
- Official MERL `BRDFRead.cpp` reference implementation (in `BRDFDatabase/code/`) — used as authoritative source for file-format parsing and scale factors.
- Mitsubishi Electric Research Laboratories — MERL BRDF database (Matusik et al. 2003). Used under MERL's academic-use license (see `BRDFDatabase/MERLreadme.txt`).

See [`RESEARCH_NOTES.md`](./RESEARCH_NOTES.md) for a brief comparative review of how this implementation lines up with other open-source MERL renderers (Mitsuba's `MERL_BRDF.h`, Disney BRDF Explorer, etc.).

## 11. Screenshots

Three captured under default lighting (run `./build/hw3` from project root):

- `screenshots/01-hero-full-scene.png` — wide shot of all 7 shapes against the black-room backdrop (default grid view).
- `screenshots/02-sphere-showcase.png` — showcase mode (key `1`): chrome sphere floating in black, with all four light highlights — sun + warm key + cool rim + cool fill — visible on its surface.
- `screenshots/03-trefoil-showcase.png` — showcase mode (key `4`): pearl-paint trefoil knot. The three-lobed curvature lets a single measured BRDF be sampled at every `(l, v, n)` configuration on one mesh.
- `screenshots/04-teapot-showcase.png` — showcase mode (key `7`): gold-paint Newell Utah teapot. The body / spout / handle / lid each pose at different orientations to the lights, so a single material samples its full angular response on one canonical graphics shape.

## 12. Implementation Status

Phases below correspond to [`BRDF_PROJECT_SPEC.md`](./BRDF_PROJECT_SPEC.md) §6. Check `[x]` as each phase passes its verification criteria.

- [x] Phase 0 — HW3 starter builds and runs
- [x] Phase 1 — Code read and understood
- [x] Phase 2 — All 6 spec shapes implemented (Cube, Octahedron, Torus, Cylinder + existing Sphere, Tetrahedron). The 3 flat-faced shapes (Cube, Tetrahedron, Octahedron) were later replaced in the active scene with smooth-normal procedural surfaces (RoundedCube, TrefoilKnot, CinquefoilKnot) so each pixel samples a different BRDF point — see Section 5. Plus a **bonus Newell Utah teapot** as the hero piece.
- [x] Phase 3 — Multi-light Phong (1 directional + 2 point); later expanded to 1 directional + 3 point
- [x] Phase 4 — Full MERL 100 in `BRDFDatabase/brdfs/`; loader reads from there directly
- [x] Phase 5 — CPU MERL loader (`MerlBRDF`) reads and validates files
- [x] Phase 6 — Rusinkiewicz `(l, v, n) → (θ_h, θ_d, φ_d)` conversion verified on CPU (`tools/test_merl_load.cpp`)
- [x] Phase 7 — MERL data uploaded as `GL_TEXTURE_3D` via `MerlTexture`
- [x] Phase 8 — `merl.frag.glsl` renders MERL objects correctly
- [x] Phase 9 — Visual sanity checks against `RESEARCH_NOTES.md`-confirmed Mitsuba reference
- [x] Phase 10 — All 6 required objects + teapot use distinct MERL materials
- [x] Phase 11 — Interactive light movement (`I/K/J/L/U/O`) on `pointLights[0]`
- [x] Phase 12 — Polish: exposure + clamp + gamma, ambient tuning, 4× MSAA, black-room background
- [x] Phase 13 — README finalized with screenshots
- [ ] Phase 14 — Submitted to Brightspace
