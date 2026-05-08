# Research Notes — Comparable BRDF / MERL projects on GitHub

Purpose: sanity-check our BRDF implementation, harvest lighting & README ideas before Phase 13. Read-only research; no code copied.

## 1. BRDF / MERL implementation — sanity check passed

Compared our code against three independent reference implementations:

| Source | Verdict |
|---|---|
| Official `BRDFRead.cpp` from MERL (in `BRDFDatabase/code/`) | Identical conventions |
| Mitsuba `MERL_BRDF.h` ([yongsen/mitsuba](https://github.com/yongsen/mitsuba/blob/master/MERL_BRDF.h)) | Identical conventions |
| Ours (`src/brdf/MerlBRDF.cpp`, `src/shader/merl.frag.glsl`) | — |

Confirmed identical across all three:

- **Scale factors**: `RED = 1.0/1500`, `GREEN = 1.15/1500`, `BLUE = 1.66/1500`, applied at lookup.
- **`theta_h` sqrt warping**: `temp = (theta_h / (π/2)) * 90 * 90; idx = sqrt(temp)`. Concentrates samples near the specular peak.
- **`theta_d` linear**: `idx = (theta_d / (π/2)) * 90`.
- **`phi_d` reciprocity fold**: `if (phi_d < 0) phi_d += π`. Range becomes `[0, π]`, so 180 stored slots.
- **Flat-array packing**: `phi_d_idx + 180·theta_d_idx + 180·90·theta_h_idx`.
- **`theta_h` formula**: `acos(half[2])` in a frame where the surface normal is the Z-axis ≡ our `acos(dot(h, n))`. Equivalent.
- **Tangent frame for `phi_d`**: Mitsuba/MERL rotate the world frame so `h` aligns with Z; we build a tangent frame around `h`. For isotropic data (all 100 MERL materials are isotropic) the difference is a no-op — the BRDF is invariant under rotation around `h`, so any consistent frame produces the same lookup.

**No bugs to fix; no improvements to retrofit.** The "lackluster" appearance of flat-faced shapes is purely geometric (constant N per face → uniform color per face), not a math error.

## 2. Lighting setup — observations from comparable projects

| Project | Lighting pattern |
|---|---|
| `wdas/brdf` (Disney BRDF Explorer, [link](https://github.com/wdas/brdf)) | Single point light + image-based slice plots; designed as a debugging tool, not a final demo |
| `BigDub/MERL_BRDF_renderer` ([link](https://github.com/BigDub/MERL_BRDF_renderer)) | Animated single-light demo — minimal scene, focused on mixing two BRDFs |
| `McNopper/OpenGL` Example32 ([link](https://github.com/McNopper/OpenGL/blob/master/Example32/shader/brdf.frag.glsl)) | Pure IBL — no explicit lights, only environment-map sampling |
| `SaschaWillems/Vulkan-glTF-PBR` ([link](https://github.com/SaschaWillems/Vulkan-glTF-PBR)) | IBL + occasional point light |
| **Ours** | 1 directional sun (warm) + 3 point lights (warm key + cool rim + cool fill); one interactively movable |

Our setup is **richer than most reference projects** and well suited to a course-final demonstration. IBL would be a meaningful upgrade (it samples reflectance from many directions, which interacts beautifully with measured BRDFs) but it requires shipping environment maps and adding a sampling pass — out of scope for our 2-day window. **Recommendation: keep our current 1+3 light rig.**

One small idea worth borrowing: the Disney BRDF Explorer's "image slice" view varies the half-angle along x and the difference angle along y, producing a 2D heat-map of the raw BRDF. We're not building such a UI, but for the **README's Phase 13 screenshots** a still of a single material under a swept light position (`pointLights[0]` moved to grazing) communicates the same idea visually — worth capturing.

## 3. README structure — template for Phase 13

Common skeleton seen across `rgl-epfl/brdf-loader`, `wdas/brdf`, `jdupuy/dj_brdf`, `SaschaWillems/Vulkan-glTF-PBR`:

1. **Title + one-line description**
2. **Hero screenshot** (right after the title)
3. **Features / What this is**
4. **Build instructions** (deps, CMake commands)
5. **Run / Controls** (key bindings, mouse)
6. **Material lineup / Scene description** — table of materials, what each demonstrates
7. **More screenshots / GIF of interactivity**
8. **Implementation notes** — coordinate conventions, scale factors, tone-mapping (brief)
9. **Known Limitations** — what's not implemented (no shadows, no GI, etc.) [our spec line 842 explicitly requires this section]
10. **References** — papers, datasets, predecessor code
11. **License / acknowledgements** — MERL data attribution is required per their license

We are missing or underweight on: hero screenshot, materials table with imagery, controls documentation past WASD, Known Limitations section, references list.

**Action items for Phase 13** (to apply when we get there):

- Write the Known Limitations section using the spec's wording: *"no global illumination, no shadows, ambient is a hack."*
- Add a 6-row materials table (chrome → sphere, specular-blue-phenolic → cube, …).
- Document the I/K/J/L/U/O bindings for `pointLights[0]` interactive movement.
- Add 3 polished screenshots: full scene, chrome highlight close-up, the same scene with the moveable light dragged to a different position.
- References block: Kajiya 1986, Matusik 2003, Rusinkiewicz 1998, Burley 2012, Phong 1975, plus MERL data attribution per their academic-use license.

## 4. Things explicitly NOT worth borrowing

- **Microfacet BRDF fitting** (`jdupuy/dj_brdf`) — our project is data-driven; analytic fitting is out of scope.
- **PBR / IBL pipelines** (`SaschaWillems/Vulkan-glTF-PBR`) — would require restructuring the shader pipeline.
- **Anisotropic mixing** (`BigDub`) — MERL 100 are all isotropic by construction; mixing two for anisotropy is a research project, not a final-project deliverable.

## Sources

- [yongsen/mitsuba MERL_BRDF.h](https://github.com/yongsen/mitsuba/blob/master/MERL_BRDF.h) — convention reference
- [wdas/brdf (Disney BRDF Explorer)](https://github.com/wdas/brdf) — UI inspiration
- [BigDub/MERL_BRDF_renderer](https://github.com/BigDub/MERL_BRDF_renderer) — most comparable project
- [jdupuy/dj_brdf](https://github.com/jdupuy/dj_brdf) — README structure
- [McNopper/OpenGL Example32](https://github.com/McNopper/OpenGL/blob/master/Example32/shader/brdf.frag.glsl) — shader structure
- [SaschaWillems/Vulkan-glTF-PBR](https://github.com/SaschaWillems/Vulkan-glTF-PBR) — README polish
- [rgl-epfl/brdf-loader](https://github.com/rgl-epfl/brdf-loader) — README clarity reference
- [boksajak Crash Course in BRDF Implementation](https://boksajak.github.io/files/CrashCourseBRDF.pdf) — theory reference (PDF wasn't text-extractable but is a known good reference)
