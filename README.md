# Data-Driven BRDF Renderer

Your Name (Please replace with your name.)

Your SBU ID (Please replace with your 9-digit SBU ID.)

Your Email (Please replace with your email.)

CSE 328 Final Project — Spring 2026 (Professor Hong Qin)
Deadline: 5/10/2026

---

## 1. Project Overview

An interactive OpenGL renderer that demonstrates **data-driven BRDF rendering** using the **MERL 100 measured BRDF database** (Matusik et al. 2003). Six geometric objects (sphere, torus, cube, cylinder, tetrahedron, octahedron) are each assigned a different measured material (e.g., chrome, red plastic, gold paint, blue rubber, alumina ceramic, green fabric) and lit by one directional light plus two point lights, one of which the user can move interactively to watch how each measured material responds to changing illumination.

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

## 5. Materials Used

| Object       | MERL material              | Why chosen                                  |
|--------------|----------------------------|---------------------------------------------|
| Sphere       | `chrome.binary`            | Sharp specular metal, classic test case     |
| Torus        | `red-plastic.binary`       | Colored dielectric with broad highlight     |
| Cube         | `gold-metallic-paint.binary` | Colored metal, flake-like response        |
| Cylinder     | `blue-rubber.binary`       | Soft matte, near-diffuse                    |
| Tetrahedron  | `alumina-oxide.binary`     | White ceramic, mostly diffuse               |
| Octahedron   | `green-fabric.binary`      | Interesting grazing-angle behavior          |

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

**Run from the project root**, not from `build/` — shaders and `var/` data files are loaded by paths relative to the working directory. MERL `.binary` files must live in `materials/` at the project root (see Section 4).

If running on VMware and the window fails to render, try [disabling 3D acceleration](https://kb.vmware.com/s/article/59146).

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

## 8. Implementation Notes

- **Vertex shader** (`mesh.vert.glsl`, reused from starter) passes world-space position and normal to the fragment shader.
- **Fragment shader** (`merl.frag.glsl`) implements the rendering equation:
  1. Loops over the directional light and all active point lights
  2. For each light, computes `l`, evaluates `f(l, v)` via MERL lookup, multiplies by light color × intensity × `max(0, n·l)`
  3. Adds an ambient term, applies Reinhard tone mapping, and gamma-corrects to sRGB
- **MERL lookup** (`evaluateMERL` in the fragment shader):
  1. Compute half vector `h = normalize(l + v)`, then `θ_h = acos(h · n)`
  2. Build an orthonormal frame around `h`, project `l` into it
  3. Recover `θ_d` from the projected z-component, `φ_d = atan2(l_y, l_x)` folded into `[0, π]` via reciprocity
  4. Apply MERL's nonuniform `sqrt` warp on `θ_h`
  5. Sample the bound `sampler3D` at `(sqrt(θ_h/(π/2)), θ_d/(π/2), φ_d/π)`
- **CPU side** (`MerlBRDF` class) handles file reading, scale-factor application, double→float conversion, and `glTexImage3D` upload with `GL_RGB32F` internal format and `GL_LINEAR` filtering.
- **Lights** (`Light.h`) are plain CPU-side structs (`PointLight`, `DirectionalLight`); each frame they are uploaded as struct-array uniforms.

## 9. Known Limitations

- No global illumination — indirect lighting is approximated by a constant ambient term.
- No shadows of any kind (no shadow maps, no shadow rays).
- No image-based lighting / environment maps.
- Only point and directional lights; no area lights.
- MERL 100 is isotropic only; anisotropic materials (brushed metal, hair) are not representable.
- Single fixed window size; no viewport resize handling.

## 10. References

- Kajiya, J. T. (1986). "The Rendering Equation." *SIGGRAPH 1986.*
- Matusik, W., Pfister, H., Brand, M., & McMillan, L. (2003). "A Data-Driven Reflectance Model." *ACM Transactions on Graphics 22(3).*
- Rusinkiewicz, S. (1998). "A New Change of Variables for Efficient BRDF Representation." *Eurographics Workshop on Rendering.*
- Burley, B. (2012). "Physically-Based Shading at Disney." *SIGGRAPH 2012 Course Notes.*
- Phong, B. T. (1975). "Illumination for Computer Generated Pictures." *CACM.*
- Official MERL `readBRDF.cpp` reference implementation — used as authoritative source for file-format parsing and scale factors.

## 11. Screenshots

_To be added once Phase 10+ is complete:_
- Wide shot of all 6 materials under default lighting
- Close-ups of chrome and gold paint showing sharp specular response
- Same scene with the controllable point light moved to a grazing angle

## 12. Implementation Status

Phases below correspond to [`BRDF_PROJECT_SPEC.md`](./BRDF_PROJECT_SPEC.md) §6. Check `[x]` as each phase passes its verification criteria.

- [x] Phase 0 — HW3 starter builds and runs
- [ ] Phase 1 — Code read and understood
- [x] Phase 2 — All 6 shapes added (Cube, Octahedron, Torus, Cylinder + existing Sphere, Tetrahedron)
- [x] Phase 3 — Multi-light Phong (1 directional + 2 point)
- [x] Phase 4 — 6 MERL `.binary` files available (full MERL 100 in `BRDFDatabase/brdfs/`; loader reads from there directly, no copy into `materials/`)
- [x] Phase 5 — CPU MERL loader (`MerlBRDF`) reads and validates files
- [x] Phase 6 — Rusinkiewicz `(l, v, n) → (θ_h, θ_d, φ_d)` conversion verified on CPU (`tools/test_merl_load.cpp`)
- [ ] Phase 7 — MERL data uploaded as `GL_TEXTURE_3D`
- [ ] Phase 8 — `merl.frag.glsl` renders one MERL object correctly
- [ ] Phase 9 — Visual sanity checks against published MERL imagery
- [ ] Phase 10 — All 6 objects use distinct MERL materials
- [ ] Phase 11 — Interactive light movement (`I/K/J/L/U/O`)
- [ ] Phase 12 — Polish: tone mapping, gamma, ambient tuning, MSAA
- [ ] Phase 13 — README finalized with screenshots
- [ ] Phase 14 — Submitted to Brightspace
