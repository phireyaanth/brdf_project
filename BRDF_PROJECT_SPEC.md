# Data-Driven BRDF Renderer — Project Specification

> **Audience:** This document is written for Claude Code (or any AI coding assistant) to execute incrementally. Each phase is independently testable. Do NOT skip phases or jump ahead.

> **Foundational reading:** Before starting, read `hw3/README.md`, browse the entire `hw3/` source tree, and read this entire document.

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Mathematical Foundation](#2-mathematical-foundation)
3. [Architecture & Tech Stack](#3-architecture--tech-stack)
4. [Source of Truth: The HW3 Starter](#4-source-of-truth-the-hw3-starter)
5. [Out of Scope](#5-out-of-scope)
6. [Implementation Phases](#6-implementation-phases)
7. [Acceptance Criteria](#7-acceptance-criteria)
8. [Common Pitfalls](#8-common-pitfalls)
9. [References](#9-references)

---

## 1. Project Overview

### 1.1 Goal
Build an interactive OpenGL renderer that demonstrates **data-driven BRDF rendering** using the **MERL 100 measured BRDF database** (Matusik et al. 2003).

### 1.2 What "data-driven" means here
The BRDF function `f(l, v)` in the rendering equation is sourced from **measured data** stored in lookup tables, not computed from analytical formulas like Phong, Cook-Torrance, or Disney. The renderer evaluates the BRDF for each pixel by:

1. Computing Rusinkiewicz coordinates `(θ_h, θ_d, φ_d)` from light direction `l`, view direction `v`, and surface normal `n`
2. Sampling a 3D texture containing the measured BRDF values
3. Combining with the cosine term and per-light loop per the rendering equation

### 1.3 What the user sees
- A 3D scene with **6 distinct geometric objects** (sphere, torus, cube, cylinder, tetrahedron, octahedron)
- Each object has a **different MERL material** assigned (e.g., chrome, red plastic, gold paint, blue rubber, alumina ceramic, green fabric)
- Multiple light sources illuminate the scene (1 directional + 2 point lights)
- The user can **interactively move a light source** and watch each measured material respond differently to the changing light direction
- Camera control via WASD + mouse (already implemented in starter)

### 1.4 Deadline & deliverable
- **Deadline:** 5/10/2026
- **Deliverable:** A C++/OpenGL application that builds with CMake on Linux, plus a README documenting the project
- **Submission target:** Stony Brook CSE 328 final project (Professor Hong Qin)

---

## 2. Mathematical Foundation

### 2.1 The Rendering Equation (Kajiya 1986)
The mathematical centerpiece of the project. Every term maps directly to shader code.

**Full form:**
```
L_o(x, ω_o) = L_e(x, ω_o) + ∫_Ω f(x, ω_i, ω_o) · L_i(x, ω_i) · cos(θ_i) dω_i
```

**Specialized for point lights (what the shader implements):**
```
pixel_color = ambient_hack + Σ_k [ f(l_k, v) · L_k · max(0, n · l_k) ]
```

Where:
- `pixel_color` — the fragment shader's output
- `ambient_hack` — a small constant (~0.05 × material color) added to prevent pitch-black shadows; this is a fake substituting for indirect global illumination
- `Σ_k` — sum over all light sources k
- `f(l_k, v)` — **the BRDF**; this is the slot filled by the MERL lookup
- `L_k` — light k's color × intensity
- `max(0, n · l_k)` — Lambert's cosine foreshortening term
- `l_k` — unit direction from surface point to light k
- `v` — unit direction from surface point to camera
- `n` — unit surface normal

### 2.2 The BRDF: MERL Data Lookup
The `f(l, v)` slot is filled by a measured BRDF, stored in MERL's `.binary` files. Pseudocode:

```
function f_MERL(l, v, n):
    h        = normalize(l + v)              # half vector
    θ_h      = acos(dot(h, n))               # elevation of h from n
    
    # Build orthonormal frame around h, project l into it
    tangent, bitangent = build_tangent_frame(h, n)
    l_proj   = vec3(dot(l, tangent), dot(l, bitangent), dot(l, h))
    
    θ_d      = acos(l_proj.z)
    φ_d      = atan2(l_proj.y, l_proj.x)
    if φ_d < 0: φ_d += π                     # fold using reciprocity
    
    # Apply MERL's nonuniform sampling warp on θ_h
    θ_h_warped = sqrt(θ_h / (π/2))
    
    # Convert to texture coordinates in [0, 1]^3
    uvw = vec3(θ_h_warped, θ_d/(π/2), φ_d/π)
    
    return sample_3d_texture(brdf_texture, uvw)
```

### 2.3 The Rusinkiewicz Parameterization
MERL stores BRDFs in the half-difference coordinate system from Rusinkiewicz 1998. This parameterization concentrates samples near the specular peak (small θ_h), giving better data layout. **You MUST use these coordinates because that's how MERL is stored.** There's no alternative.

The MERL data is a 3D table: 90 × 90 × 180 entries (θ_h × θ_d × φ_d), with 3 floats (RGB) per entry. ~1.46M RGB triplets per material. ~33 MB per material file.

### 2.4 What is NOT in the math
- **No Disney/Cook-Torrance/GGX/Fresnel/Smith formulas.** The MERL data already encodes all of those phenomena from real measurements. Adding analytical formulas on top would double-count the physics.
- **No `roughness`, `metallic`, `baseColor` parameters.** The "color" is baked into the measurement. There are no sliders.
- **No Disney lobes (sheen, clearcoat, subsurface).** All scattering behavior is in the measured data.

---

## 3. Architecture & Tech Stack

### 3.1 Tech stack (locked in by HW3 starter)
- **Language:** C++17
- **Build system:** CMake 3.16+
- **Graphics API:** OpenGL 4.1 core profile
- **Window/input:** GLFW 3
- **OpenGL function loading:** GLEW (NOT GLAD; the starter's `include/glad/` is misnamed but uses GLEW per CMakeLists.txt — verify this)
- **Vector/matrix math:** GLM
- **Target platform:** Linux (development on a Linux VM)
- **Distribution:** Source code with build instructions; no binary distribution

### 3.2 Project structure (extends HW3 starter)
```
brdf_project/
├── CMakeLists.txt              # build configuration (extend from hw3)
├── README.md                   # user-facing documentation
├── etc/                        # config files, if any
├── include/                    # all public headers
│   ├── app/                    # App, Window
│   ├── glad/                   # OpenGL loader (from starter)
│   ├── KHR/                    # OpenGL KHR (from starter)
│   ├── shape/                  # Shape classes (extend with new shapes)
│   │   ├── Renderable.h
│   │   ├── GLShape.h
│   │   ├── Mesh.h
│   │   ├── Sphere.h
│   │   ├── Tetrahedron.h
│   │   ├── Torus.h             # NEW
│   │   ├── Cylinder.h          # NEW
│   │   ├── Cube.h              # NEW (use existing var/cube.txt)
│   │   ├── Octahedron.h        # NEW (use existing var/octahedron.txt)
│   │   └── ...
│   ├── util/                   # Camera, Shader (from starter)
│   └── brdf/                   # NEW — MERL handling
│       ├── MerlBRDF.h          # NEW — MERL file loader
│       └── Light.h             # NEW — Light data structures
├── src/                        # all source files (mirrors include/)
│   ├── app/
│   ├── glad/
│   ├── shape/
│   ├── shader/                 # GLSL files
│   │   ├── line.vert.glsl      # (from starter)
│   │   ├── line.frag.glsl      # (from starter)
│   │   ├── mesh.vert.glsl      # (from starter)
│   │   ├── phong.frag.glsl     # (from starter — keep for fallback)
│   │   ├── merl.frag.glsl      # NEW — main BRDF rendering equation shader
│   │   └── ...
│   ├── brdf/                   # NEW
│   │   ├── MerlBRDF.cpp
│   │   └── Light.cpp
│   └── main.cpp
├── var/                        # geometry data files (from starter)
│   ├── cube.txt
│   ├── tetrahedron.txt
│   ├── octahedron.txt
│   ├── icosahedron.txt
│   └── dodecahedron.txt
└── materials/                  # NEW — MERL .binary files
    ├── chrome.binary
    ├── red-plastic.binary
    ├── gold-metallic-paint.binary
    ├── blue-rubber.binary
    ├── alumina-oxide.binary
    └── green-fabric.binary
```

### 3.3 Render loop architecture
- **Scene setup (once at startup):**
  - Load 6 geometry meshes (each with positions, normals, indices)
  - Load 6 MERL materials from `.binary` files into CPU memory
  - Upload each MERL material as a separate `GL_TEXTURE_3D` to the GPU
  - Define 1 directional + 2 point lights as data
  - Set up camera

- **Per-frame:**
  - Clear screen
  - For each of 6 objects:
    - Bind the object's geometry VAO
    - Bind the object's MERL 3D texture
    - Set uniforms: model matrix, material texture sampler, all lights, camera position
    - Issue draw call (GPU runs the BRDF fragment shader per pixel)
  - Swap buffers

- **Inputs handled:**
  - WASD / arrows / mouse drag — camera (already implemented in starter)
  - Designated keys — move the controllable point light
  - Number keys (optional) — toggle which lights are active

---

## 4. Source of Truth: The HW3 Starter

### 4.1 Read these files in this order
1. `hw3/CMakeLists.txt` — understand the build
2. `hw3/src/main.cpp` — entry point (very short)
3. `hw3/include/app/App.h` — what the App holds
4. `hw3/src/app/App.cpp` — render loop, scene setup, callbacks
5. `hw3/include/util/Shader.h` — shader compilation utility (can construct with vert+frag OR vert+tesc+tese+frag)
6. `hw3/include/util/Camera.h` — full FPS-style camera (already done)
7. `hw3/include/shape/Renderable.h` — base interface for renderables
8. `hw3/include/shape/GLShape.h` — base for GL-managed shapes (manages VAO/VBO)
9. `hw3/include/shape/Mesh.h` + `hw3/src/shape/Mesh.cpp` — generic mesh class with vertex format `{position, normal, color}`
10. `hw3/include/shape/Sphere.h` + `hw3/src/shape/Sphere.cpp` — tessellation-based sphere
11. `hw3/src/shader/phong.frag.glsl` — existing Phong shader (template for the new MERL shader)
12. `hw3/src/shader/mesh.vert.glsl` — existing vertex shader (likely reusable as-is)
13. `hw3/src/shader/sphere.vert.glsl`, `sphere.tesc.glsl`, `sphere.tese.glsl` — tessellation shaders for sphere

### 4.2 Files marked "STOP. Do not modify"
These files have a comment saying not to modify unless you know what you're doing. Respect that. They are infrastructure:
- `Renderable.h`
- `GLShape.h`
- `Camera.h`
- `Shader.h`

You inherit from these and use them — you don't modify them.

### 4.3 What the starter already gives you
- A working OpenGL 4.1 core profile context
- GLFW window with full callback wiring
- Shader compilation infrastructure (with tessellation support)
- A proper FPS camera with WASD/mouse/scroll
- A `Renderable` → `GLShape` → concrete-shape inheritance pattern
- An existing Phong fragment shader (will be replaced)
- Several existing shapes (Line, Mesh, Sphere, Tetrahedron)
- Geometry data files for cube, octahedron, icosahedron, dodecahedron in `var/`
- Depth testing already enabled
- A render loop that ticks per frame and dispatches to all shapes
- ONE hardcoded point light at `lightPos = {10, -10, 10}`, `lightColor = {1, 1, 1}`

### 4.4 What the starter does NOT give you
- Multiple light support (only one hardcoded point light)
- Directional light or spot light
- Light movement controls (only camera moves)
- Torus, cylinder, or cone shapes (but cube/octahedron/etc. data exists in var/)
- Anything related to MERL data
- 3D textures
- Tone mapping / gamma correction
- A way to assign different materials to different objects

---

## 5. Out of Scope

To prevent scope creep. Do NOT implement these:

- **Any analytical BRDF** (Phong is acceptable as Phase 0 fallback only; Disney, Cook-Torrance, GGX, etc. are out)
- **Disney lobes:** sheen, clearcoat, subsurface scattering, anisotropy
- **Material parameter sliders:** roughness, metallic, baseColor — none of these exist when using MERL
- **Image-based lighting (IBL):** environment maps, prefiltered cubemaps
- **Shadows:** shadow maps, soft shadows, shadow rays
- **Global illumination:** path tracing, radiosity, indirect bounces (the ambient hack stands in for these)
- **Area lights:** only point and directional are needed
- **Importance sampling:** not needed for direct point lights
- **Fitting analytical models to MERL:** if MERL is used at runtime, no need to fit
- **Custom mesh loading from .obj/.fbx:** generate procedurally
- **Material editing UI / ImGui:** keyboard controls suffice
- **Resizable window with viewport adjustment:** fixed window size is fine for v1
- **Cross-platform builds:** Linux only

---

## 6. Implementation Phases

> **Critical principle:** Each phase ends with something runnable and visible. Do NOT proceed to the next phase if the current phase doesn't work. Each phase below has explicit verification criteria.

---

### Phase 0: Get the HW3 Starter Building and Running

**Goal:** Verify the development environment works.

**Steps:**
1. Install Linux dev packages: `build-essential`, `cmake`, `libglew-dev`, `libglfw3-dev`, `libglm-dev`, `mesa-common-dev`, `libglu1-mesa-dev` (adjust for distro)
2. Extract `hw3.zip` to a working directory
3. From the project root, run:
   ```bash
   mkdir build && cd build
   cmake ..
   make
   ```
4. Run the executable: `./build/hw3` from the project root (NOT from `build/`, because shaders are loaded from `src/shader/...` relative to working directory)

**Verification:**
- A window opens (~1000x1000) showing a teal background
- Three RGB-colored axes are visible from the origin
- A tetrahedron is visible at `(-2, 0, 0)`
- A small triangle is visible at `(2, 0, 0)`
- A sphere is visible at the origin
- WASD moves the camera; Up/Down moves vertically; mouse drag rotates camera; scroll zooms

**Done when:** Window opens with all shapes visible and camera controls work.

**If broken:** Document the error and fix it before proceeding. Common fixes:
- Missing dev package → install it
- VM 3D acceleration → toggle on/off in VM settings
- Working directory issue → run from project root, not `build/`

---

### Phase 1: Read the Code

**Goal:** Understand the starter's architecture before modifying it.

**Steps:**
1. Read every file listed in Section 4.1 in order
2. Trace one frame's execution mentally: from `glfwPollEvents` through `App::run` → `App::render` → each shape's `render()` → shader binding → draw call → fragment shader
3. Identify exactly where the existing point light is set (`App.h` lines 58-59) and where it's sent to the shader (`App.cpp` ~lines 246-254)
4. Note the vertex format used by `Mesh`: `{position, normal, color}` — color is per-vertex; for the BRDF project, material parameters will be uniforms instead

**Verification:**
- Can answer: "Where in the code does a frame get rendered?"
- Can answer: "How would I add a new shape class?"
- Can answer: "How would I send a new uniform to the fragment shader?"
- Can answer: "What's the difference between Mesh and Sphere in this codebase?"

**Done when:** Has a clear mental model of the code.

---

### Phase 2: Add Missing Shapes

**Goal:** Have 6 distinct geometric shapes rendering with the existing Phong shader.

**Target shape list:**
1. Sphere (already exists, tessellation-based)
2. Tetrahedron (already exists)
3. Cube (NEW — use `var/cube.txt`)
4. Octahedron (NEW — use `var/octahedron.txt`)
5. Torus (NEW — generate procedurally)
6. Cylinder (NEW — generate procedurally)

**Steps:**

#### 2a. Cube and Octahedron from existing data files
- Mirror the `Tetrahedron` class pattern (already loads from `var/tetrahedron.txt`)
- Create `Cube.h/cpp` and `Octahedron.h/cpp` that load from their respective `.txt` files
- Each should compute per-face normals (flat shading is fine for these)

#### 2b. Procedural Torus
- Create `Torus.h/cpp` that generates a triangle mesh from parametric equations:
  ```
  x = (R + r·cos(v)) · cos(u)
  y = (R + r·cos(v)) · sin(u)
  z = r·sin(v)
  ```
  with `u, v ∈ [0, 2π]`, `R` = major radius, `r` = minor radius
- Generate vertex normals analytically (the radial direction in the cross-section)
- Suggest 32 segments × 16 rings for resolution

#### 2c. Procedural Cylinder
- Create `Cylinder.h/cpp` that generates side faces + two end caps
- Side: `x = r·cos(u), y = r·sin(u), z ∈ [-h/2, h/2]`
- Normals on side: `(cos(u), sin(u), 0)`
- End caps: triangle fan with normal `(0, 0, ±1)`

#### 2d. Place all 6 in the scene
- Modify `App::initializeShadersAndObjects()` to instantiate all 6 with non-overlapping positions
- Suggested layout: arrange in a horizontal row or 2×3 grid, spaced ~3 units apart, all at y=0

**Verification:**
- All 6 shapes visible from the default camera position
- All shapes lit correctly with the existing Phong shader (one hardcoded light)
- Normals look correct (no objects appear inside-out or oddly shaded)
- WASD camera can navigate around all 6

**Done when:** 6 distinct, correctly-lit shapes render in a single window.

---

### Phase 3: Multi-Light Support (Phong)

**Goal:** Upgrade the existing single-light Phong rendering to multiple lights.

**Steps:**

#### 3a. Define light data structures (CPU side)
- Create `include/brdf/Light.h` with:
  ```cpp
  struct PointLight {
      glm::vec3 position;
      glm::vec3 color;
      float intensity;
  };
  
  struct DirectionalLight {
      glm::vec3 direction;   // direction the light points (away from source)
      glm::vec3 color;
      float intensity;
  };
  ```
- In `App.h`, replace `lightPos` and `lightColor` with:
  ```cpp
  std::vector<PointLight> pointLights;
  DirectionalLight sunLight;
  glm::vec3 ambientColor {0.1f, 0.1f, 0.1f};
  ```
- In `App::initializeShadersAndObjects()`, populate with:
  - 1 directional light (e.g., direction `(-0.3, -1.0, -0.2)`, color `(1.0, 0.95, 0.9)`, intensity `2.0`)
  - 2 point lights at varied positions/colors (e.g., warm light at `(8, 5, 5)`, cool light at `(-8, 5, -5)`)

#### 3b. Modify the Phong fragment shader
- In `src/shader/phong.frag.glsl`, define struct uniforms:
  ```glsl
  #define MAX_POINT_LIGHTS 4
  
  struct PointLight { vec3 position; vec3 color; float intensity; };
  struct DirectionalLight { vec3 direction; vec3 color; float intensity; };
  
  uniform PointLight pointLights[MAX_POINT_LIGHTS];
  uniform int numPointLights;
  uniform DirectionalLight sunLight;
  uniform vec3 ambientColor;
  ```
- Restructure `main()` to loop over lights and accumulate Phong contributions

#### 3c. Update `App::render()` to send the new uniforms
- For each shader that uses lighting:
  - `setVec3` for sun direction/color, sun intensity
  - `setInt` for `numPointLights`
  - Loop and `setVec3`/`setFloat` for each point light's `position`, `color`, `intensity` using indexed names like `"pointLights[0].position"`

**Verification:**
- All 6 shapes visibly lit by multiple light sources
- Highlights from different lights appear in different positions on each object
- Disabling a light (set intensity to 0) visibly removes that contribution
- Scene looks more illuminated and visually interesting than the single-light version

**Done when:** Multi-light Phong rendering works on all 6 shapes.

---

### Phase 4: Download MERL Materials

**Goal:** Have 6 MERL `.binary` files placed in the project.

**Steps:**
1. Visit the MERL BRDF database. Original URL: `http://www.merl.com/brdf/` — note this URL may have moved; alternative mirrors include the MIT CSAIL graphics website. The Disney `brdf` GitHub project (`github.com/wdas/brdf`) also documents how to obtain MERL.
2. Download the following 6 materials (or substitute equivalents if specific files are unavailable):
   - `chrome.binary` — sharp specular metal
   - `red-plastic.binary` — colored dielectric with broad highlight
   - `gold-metallic-paint.binary` — colored metal with flake-like response
   - `blue-rubber.binary` — soft matte material
   - `alumina-oxide.binary` — white ceramic, mostly diffuse
   - `green-fabric.binary` — interesting grazing-angle behavior
3. Place them in `materials/` in the project directory (create the directory)
4. Verify each file is approximately 33MB

**Verification:**
- All 6 `.binary` files present in `materials/`
- Each is 32-34 MB in size (approximately `90 × 90 × 180 × 3 × 8 bytes = ~33 MB`)

**Done when:** 6 MERL files are present and roughly the expected size.

---

### Phase 5: CPU MERL Loader

**Goal:** Read MERL `.binary` files into memory and verify the data is sensible. NO graphics yet.

**Steps:**

#### 5a. Implement the file format reader
- Create `include/brdf/MerlBRDF.h` and `src/brdf/MerlBRDF.cpp`
- The MERL `.binary` file format:
  - First 12 bytes: 3 little-endian `int32`s giving the dimensions, expected to be `90, 90, 180`
  - Then `90 × 90 × 180 × 3` little-endian `double`s (3 doubles per cell, for R, G, B)
  - Total: `12 + 90·90·180·3·8 = 12 + ~35M = ~35 MB` (sometimes data is multiplied by an internal scale factor — see step 5c)
- Reference implementation: the official `readBRDF.cpp` from the MERL distribution. Find a copy online and adapt it; do NOT try to reverse-engineer the format from scratch.

#### 5b. Sanity check the loaded data
- Print a few values to verify they're sensible (positive, finite, in roughly [0, 100] range after applying scale factors)
- Specifically: read `red-plastic.binary` and print the value at the specular peak (`θ_h = θ_d = 0`, any `φ_d`). Should be a moderately bright color. Print the value at a grazing angle. Should be different.

#### 5c. Apply the MERL scale factors
- The official MERL data has internal scale factors: red is divided by `1500`, green by `1.15 × 1500`, blue by `1.66 × 1500`
- Apply these scale factors AFTER reading; the `readBRDF.cpp` reference shows exactly how
- Without these, colors will be wildly wrong

#### 5d. Write a tiny test program
- Before integrating with OpenGL, write a `tools/test_merl_load.cpp` that:
  - Loads `red-plastic.binary`
  - Prints the dimensions
  - Prints the BRDF value at a few specific (θ_h, θ_d, φ_d) coordinates
  - Verifies values are positive and finite

**Verification:**
- Test program runs without crashing or errors
- Printed values are positive, finite, and in a reasonable range
- Specular peak value (θ_h ≈ 0) is significantly larger than off-peak values
- Color values look sensible (e.g., red-plastic returns a noticeably red-tinted value)

**Done when:** CPU MERL loader works and verifies on test data.

---

### Phase 6: Rusinkiewicz Coordinate Conversion (CPU first, then GPU)

**Goal:** Have a verified function that converts `(l, v, n)` to MERL table indices.

**Steps:**

#### 6a. Implement on the CPU
- Add to `MerlBRDF.cpp`:
  ```cpp
  glm::vec3 evaluate(const glm::vec3& l, const glm::vec3& v, const glm::vec3& n) const;
  ```
- Inside, perform the math from Section 2.2 of this document:
  1. Compute half vector
  2. Compute θ_h
  3. Build orthonormal frame with h as z-axis
  4. Project l into that frame
  5. Compute θ_d, φ_d
  6. Apply MERL's `sqrt` warp on θ_h
  7. Convert to integer indices
  8. Look up RGB from the loaded array

#### 6b. Test against known cases
- Add to the test program: evaluate `red-plastic` for these specific cases:
  - `l = v = n = (0, 0, 1)` — perfect retroreflection at zenith. Should return a moderately bright value.
  - `l = (sin(45°), 0, cos(45°))`, `v = (-sin(45°), 0, cos(45°))`, `n = (0, 0, 1)` — perfect mirror reflection. Should return the largest value (specular peak).
  - `l = (sin(85°), 0, cos(85°))`, `v = (0, 0, 1)`, `n = (0, 0, 1)` — grazing incidence. Behavior depends on material but values should be different from the above two cases.
- Print the (θ_h, θ_d, φ_d) values for each case to verify the conversion math

#### 6c. Port the conversion math to GLSL
- This will be done in Phase 8 inside the fragment shader. Save the CPU implementation as a reference.

**Verification:**
- CPU test cases produce sensible values
- The specular peak case returns a value significantly larger than the others
- Different `(l, v)` produce different lookup results
- No NaNs, infinities, or wildly out-of-range values

**Done when:** CPU `evaluate(l, v, n)` works correctly.

---

### Phase 7: Upload MERL Material as 3D Texture

**Goal:** Get one MERL material onto the GPU as a 3D texture, ready for shader sampling.

**Steps:**

#### 7a. Add 3D texture upload to `MerlBRDF`
- After loading and applying scale factors, upload data to GPU:
  ```cpp
  GLuint texID;
  glGenTextures(1, &texID);
  glBindTexture(GL_TEXTURE_3D, texID);
  glTexImage3D(GL_TEXTURE_3D,
               0,                          // mip level
               GL_RGB32F,                  // internal format (high precision)
               90, 90, 180,                // width, height, depth (θ_h, θ_d, φ_d)
               0,                          // border
               GL_RGB,                     // format
               GL_FLOAT,                   // type — convert doubles to floats first!
               brdfDataAsFloats.data());
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  ```
- IMPORTANT: convert the `double` data to `float` before upload; GPUs don't generally support double textures
- Store the GL texture ID as a member of the `MerlBRDF` class
- Add a method `bind(GLuint textureUnit)` that activates the texture unit and binds the 3D texture

#### 7b. Verify upload
- Check `glGetError()` after the upload
- Confirm the texture ID is non-zero
- No need to render yet — just verify no errors

**Verification:**
- Code runs without OpenGL errors after the upload
- Texture binding succeeds

**Done when:** One MERL material is loaded into a 3D texture without errors.

---

### Phase 8: BRDF Fragment Shader (the centerpiece)

**Goal:** Implement the rendering equation in a fragment shader, with `f(l, v)` evaluated by MERL lookup.

**Steps:**

#### 8a. Create `src/shader/merl.frag.glsl`
Skeleton:

```glsl
#version 410 core

in vec3 ourFragPos;
in vec3 ourNormal;

out vec4 fragColor;

uniform vec3 viewPos;
uniform sampler3D merlTexture;

#define MAX_POINT_LIGHTS 4
struct PointLight { vec3 position; vec3 color; float intensity; };
struct DirectionalLight { vec3 direction; vec3 color; float intensity; };

uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;
uniform DirectionalLight sunLight;
uniform vec3 ambientColor;
uniform float ambientStrength;

const float PI = 3.14159265358979323846;
const float HALF_PI = 1.57079632679489661923;

// Build orthonormal tangent/bitangent given a normal direction
void buildTangentFrame(vec3 N, out vec3 T, out vec3 B) {
    vec3 ref = (abs(N.z) < 0.9) ? vec3(0,0,1) : vec3(1,0,0);
    T = normalize(cross(ref, N));
    B = normalize(cross(N, T));
}

// Convert (l, v, n) to MERL Rusinkiewicz coordinates and sample the table
vec3 evaluateMERL(vec3 l, vec3 v, vec3 n) {
    vec3 h = normalize(l + v);
    float thetaH = acos(clamp(dot(h, n), -1.0, 1.0));
    
    vec3 T, B;
    buildTangentFrame(h, T, B);
    
    // Project l into the half-vector's tangent frame
    float lx = dot(l, T);
    float ly = dot(l, B);
    float lz = dot(l, h);
    
    float thetaD = acos(clamp(lz, -1.0, 1.0));
    float phiD = atan(ly, lx);
    if (phiD < 0.0) phiD += PI;  // fold using reciprocity
    
    // MERL's nonuniform sampling on theta_h
    float thetaH_warped = sqrt(max(thetaH / HALF_PI, 0.0));
    
    // Convert to texture coordinates [0, 1]
    vec3 uvw = vec3(
        clamp(thetaH_warped, 0.0, 1.0),
        clamp(thetaD / HALF_PI, 0.0, 1.0),
        clamp(phiD / PI, 0.0, 1.0)
    );
    
    return texture(merlTexture, uvw).rgb;
}

// Per-light contribution to the rendering equation
vec3 lightContribution(vec3 l, vec3 v, vec3 n, vec3 lightColor, float intensity) {
    float cosTheta = max(0.0, dot(n, l));
    if (cosTheta <= 0.0) return vec3(0.0);
    vec3 brdf = evaluateMERL(l, v, n);
    return brdf * lightColor * intensity * cosTheta;
}

void main() {
    vec3 n = normalize(ourNormal);
    vec3 v = normalize(viewPos - ourFragPos);
    
    // ===== RENDERING EQUATION =====
    
    vec3 color = ambientStrength * ambientColor;
    
    // Sun (directional light)
    {
        vec3 l = normalize(-sunLight.direction);
        color += lightContribution(l, v, n, sunLight.color, sunLight.intensity);
    }
    
    // Point lights
    for (int k = 0; k < numPointLights; k++) {
        vec3 toLight = pointLights[k].position - ourFragPos;
        float dist = length(toLight);
        vec3 l = toLight / dist;
        float attenuation = 1.0 / (1.0 + 0.05 * dist + 0.005 * dist * dist);
        color += lightContribution(l, v, n, pointLights[k].color,
                                   pointLights[k].intensity * attenuation);
    }
    
    // ===== TONE MAPPING & GAMMA =====
    
    color = color / (color + vec3(1.0));        // Reinhard tone mapping
    color = pow(color, vec3(1.0 / 2.2));        // gamma correction
    
    fragColor = vec4(color, 1.0);
}
```

#### 8b. Compile it through the existing `Shader` infrastructure
- In `App::initializeShadersAndObjects()`, add:
  ```cpp
  pMerlShader = std::make_unique<Shader>("src/shader/mesh.vert.glsl",
                                          "src/shader/merl.frag.glsl");
  ```
- The vertex shader from the starter (`mesh.vert.glsl`) should be reusable as-is (it passes position, normal, and color as varyings; we ignore color in the new shader).

#### 8c. Make ONE shape use the MERL shader
- For now, modify the Sphere or one Mesh instance to use `pMerlShader.get()` instead of `pMeshShader.get()`
- Bind the loaded MERL 3D texture to texture unit 0 in the render loop
- Set the `merlTexture` uniform to `0` (the texture unit)

**Verification:**
- One object renders with MERL data; it should look like a real material (chrome, red plastic, etc.) depending on what was loaded
- Other 5 objects continue to render with Phong (still works as before)
- Moving the camera or light visibly changes the MERL object's appearance
- No black/garbled output

**Done when:** ONE object renders convincingly using the MERL data.

---

### Phase 9: Verify the MERL Object Looks Right

**Goal:** Sanity check before extending to all 6 objects.

**Steps:**
1. Set the MERL object to use `chrome.binary` and verify it looks like polished metal: bright sharp highlight, dim elsewhere
2. Switch to `red-plastic.binary` and verify it looks like plastic: a broad highlight + diffuse red color
3. Switch to `blue-rubber.binary` and verify it looks like rubber: soft, mostly matte, dim
4. Move the light around and verify the highlight slides across the object as expected
5. Compare visually to images of these MERL materials online (e.g., images in the Burley 2012 Disney paper, MERL website samples)

**Verification:**
- Each material is recognizable as the kind of physical thing it represents
- Highlights move correctly with light position
- No coordinate-conversion artifacts (swirly patterns, wrong colors, NaN flickers)

**Done when:** MERL rendering is visually correct and convincing.

**If broken:** Fix Rusinkiewicz conversion bugs before proceeding. Common issues:
- Wrong sign somewhere (highlight on wrong side of object)
- Wrong axis convention (objects look "flipped")
- Missing scale factor (colors too dim or too bright)
- Wrong tangent frame construction (highlight rotates incorrectly with view)

---

### Phase 10: Extend to All 6 Objects

**Goal:** All 6 shapes use MERL materials, each different.

**Steps:**
1. Load all 6 MERL `.binary` files into 6 separate `MerlBRDF` instances at startup
2. Assign each object a different MERL material:
   - Sphere → `chrome.binary`
   - Torus → `red-plastic.binary`
   - Cube → `gold-metallic-paint.binary`
   - Cylinder → `blue-rubber.binary`
   - Tetrahedron → `alumina-oxide.binary`
   - Octahedron → `green-fabric.binary`
3. In the render loop, before drawing each object:
   - Bind that object's MERL 3D texture to texture unit 0
   - Set the `merlTexture` uniform
4. Each object should now render with its assigned material

**Verification:**
- All 6 objects visible
- Each looks distinctly different (metal vs. plastic vs. rubber vs. ceramic, etc.)
- Lighting is consistent across the scene
- No visual artifacts

**Done when:** 6 MERL-rendered objects visible in one scene with distinct materials.

---

### Phase 11: Interactive Light Movement

**Goal:** User can move a light source with keyboard input.

**Steps:**
1. Designate one of the point lights as "controllable"
2. In `App::processKeyInput`, add bindings:
   - `I` / `K` — move light forward/backward in z
   - `J` / `L` — move light left/right in x
   - `U` / `O` — move light up/down in y
3. Update the chosen `pointLights[i].position` based on these inputs
4. Use `timeElapsedSinceLastFrame` to make movement frame-rate-independent
5. Optionally: render a small wireframe sphere at the light's position so the user can see where it is

**Verification:**
- Pressing the designated keys visibly moves the light
- Specular highlights on shiny materials (chrome, gold) shift in real-time
- Diffuse falloff on matte materials (rubber, fabric) updates correctly
- The light icon (if implemented) tracks with the light position

**Done when:** Live light movement produces visible BRDF response on all 6 materials.

---

### Phase 12: Polish

**Goal:** Improve visual quality and stability.

**Steps:**
1. **Tone mapping:** Reinhard is in the shader skeleton from Phase 8. Verify it's working — bright highlights should not clip to pure white.
2. **Gamma correction:** Already in the skeleton. Verify the output isn't washed out or too dark.
3. **Ambient term:** Tune `ambientStrength` and `ambientColor` so dark sides aren't pitch black but aren't washed out either. Suggest `ambientStrength = 0.05`, `ambientColor = vec3(0.7, 0.8, 1.0)` for a slight blue ambient.
4. **Anti-aliasing:** Enable MSAA via GLFW window hints:
   ```cpp
   glfwWindowHint(GLFW_SAMPLES, 4);
   ```
5. **Clean up debug output:** Remove print statements
6. **Verify performance:** Should run at 60+ FPS on modest hardware. If slower, profile.

**Verification:**
- Final render looks clean, with smooth highlights and no obvious banding
- Edges are smoothed (anti-aliased)
- Frame rate is acceptable (>= 30 FPS minimum)

**Done when:** The renderer looks polished and runs smoothly.

---

### Phase 13: README and Documentation

**Goal:** Produce a user-facing README that demonstrates rigor.

**Required sections in README.md:**

1. **Project Overview** — what the project is, in one paragraph
2. **The Rendering Equation** — write it out in LaTeX or readable text, label each term, explain that the BRDF slot is filled by data
3. **Why Data-Driven** — brief discussion of the limitations of analytical BRDFs (Phong's ad-hoc parameters per Hong Qin's slide critique) and why measured data is more accurate
4. **MERL Database** — cite Matusik et al. 2003, briefly describe the 100 measured materials, mention Rusinkiewicz parameterization
5. **Materials Used** — list the 6 materials chosen and why
6. **Build Instructions** — exact commands for Linux build
7. **Controls** — every key, what it does
8. **Implementation Notes** — high-level walkthrough of the shader: rendering equation structure, MERL lookup function, Rusinkiewicz conversion, multi-light loop
9. **Known Limitations** — no global illumination, no shadows, ambient is a hack, etc.
10. **References** — cite Kajiya 1986 (rendering equation), Matusik 2003 (MERL), Rusinkiewicz 1998 (parameterization), Burley 2012 (Disney, mentioned for comparison)
11. **Screenshots** — at least 2-3 images showing the renderer in action with different materials and light positions

**Done when:** README is complete, accurate, and clearly demonstrates understanding of the math and implementation.

---

### Phase 14: Submit

**Goal:** Package and submit.

**Steps:**
1. Verify the project builds cleanly from a fresh clone on a different VM (if possible)
2. Verify all 6 materials and 6 shapes work
3. Verify all controls work
4. Take final screenshots for the README
5. Package per Stony Brook submission guidelines (likely: zip with naming convention `<sbuid>_brdf_project.zip`)
6. Submit to Brightspace before the 5/10 deadline

---

## 7. Acceptance Criteria

For the project to be considered complete:

**Functional:**
- [ ] Builds cleanly with `cmake .. && make` on Linux
- [ ] Runs without crashes
- [ ] Renders 6 distinct geometric shapes
- [ ] Each shape uses a different MERL material
- [ ] Multiple lights illuminate the scene (≥ 1 directional + ≥ 1 point)
- [ ] User can move at least one light interactively
- [ ] Camera controls work (WASD + mouse)

**Visual:**
- [ ] Materials are visually distinct and recognizable as their real-world counterparts
- [ ] Highlights move correctly with light direction
- [ ] No swirly patterns, NaN flickers, or coordinate-conversion artifacts
- [ ] Tone mapping prevents bright highlights from clipping
- [ ] Gamma is correct (not washed out, not too dark)

**Code quality:**
- [ ] Files marked "STOP. Do not modify" are not modified
- [ ] New code is properly organized in `include/brdf/` and `src/brdf/`
- [ ] Shader code is commented, especially the BRDF rendering equation section
- [ ] No leftover debug print statements

**Documentation:**
- [ ] README explains the rendering equation
- [ ] README cites Kajiya, Matusik, Rusinkiewicz
- [ ] README has build instructions
- [ ] README has controls documented
- [ ] README has at least 2 screenshots

---

## 8. Common Pitfalls

A list of mistakes that have been anticipated. Avoid these.

### 8.1 OpenGL specifics
- **Forgetting depth test:** the starter enables it; don't disable
- **Wrong matrix order:** GLSL is column-major; `mat4 * vec4` means matrix on the left
- **Sending wrong size to `glBufferData`:** use `vertices.size() * sizeof(Vertex)`, not just `sizeof(vertices)`
- **Forgetting to bind VAO before drawing:** the starter handles this, but new shapes must too
- **Forgetting `glPatchParameteri` for tessellation:** existing sphere uses it, new tessellation shapes would too
- **Working directory issues:** shaders are loaded from paths relative to the working directory; always run from project root

### 8.2 MERL specifics
- **Forgetting the scale factors:** `red /= 1500; green /= 1.15 * 1500; blue /= 1.66 * 1500`. Without these, colors are wrong.
- **Reading as float instead of double:** MERL stores doubles. Read as `double`, then convert to `float` for GPU upload.
- **Wrong endianness:** MERL files are little-endian. Most x86 systems already are, but be explicit if needed.
- **Wrong dimensions:** Always verify the header reports `90, 90, 180`. If not, the file is corrupted.

### 8.3 Rusinkiewicz coordinate conversion
- **Sign errors in tangent frame:** Test with known cases (specular peak should give `θ_h = 0`)
- **Not folding `φ_d` into `[0, π]`:** MERL exploits reciprocity; if `φ_d` is negative, add π
- **Forgetting the `sqrt` warp on `θ_h`:** this is the nonuniform sampling; without it, the texture is sampled wrong
- **Off-by-one in index calculation:** dimensions are `90 × 90 × 180`, but valid indices are `[0, 89] × [0, 89] × [0, 179]`
- **Tangent frame discontinuity:** building a tangent frame from a single normal has a discontinuity (the "hairy ball" theorem); the `buildTangentFrame` function in the shader skeleton handles this with a conditional reference vector

### 8.4 Shader debugging
- **No `printf` in GLSL:** debug by outputting intermediate values as colors. E.g., `fragColor = vec4(thetaH / HALF_PI, 0, 0, 1)` to visualize `θ_h` as red intensity.
- **Silent shader compile failures:** the `Shader` class throws on compile errors; check stderr
- **Uniform not found:** if you set a uniform that doesn't exist in the shader, it silently does nothing; verify uniform names match exactly
- **Texture not bound:** if you sample a texture that isn't bound to the right unit, you get black; verify with `glGetIntegerv(GL_ACTIVE_TEXTURE, ...)`

### 8.5 Architecture
- **Trying to combine MERL with Disney/Cook-Torrance:** Don't. They fill the same slot. Pick MERL.
- **Adding sliders for roughness/metallic:** These don't exist in MERL. The data is the material.
- **Per-vertex lighting (Gouraud):** Don't. Per-pixel only. The BRDF is too nonlinear for vertex interpolation.
- **Using `aColor` from the vertex format:** It's there but ignored in the MERL shader. Material comes from the texture, not vertex colors.

---

## 9. References

### Cite these in the README:

- **Kajiya, J. T. (1986).** "The Rendering Equation." *SIGGRAPH 1986.* The unifying mathematical framework of all physically-based rendering.

- **Matusik, W., Pfister, H., Brand, M., & McMillan, L. (2003).** "A Data-Driven Reflectance Model." *ACM Transactions on Graphics 22(3).* Introduces the MERL 100 measured BRDF database used in this project.

- **Rusinkiewicz, S. (1998).** "A New Change of Variables for Efficient BRDF Representation." *Eurographics Workshop on Rendering.* Introduces the half-difference coordinate system used to store MERL data.

- **Burley, B. (2012).** "Physically-Based Shading at Disney." *SIGGRAPH 2012 Course Notes.* Discussed for context — Disney designed an analytical BRDF informed by the MERL data this project uses directly.

- **Phong, B. T. (1975).** "Illumination for Computer Generated Pictures." *Communications of the ACM.* The original empirical lighting model that data-driven BRDFs improve upon.

### Code references:

- **Official MERL `readBRDF.cpp`** — distributed with the MERL dataset. Use as reference for the file format and scale factors. Do NOT reverse-engineer.

- **HW3 starter code** — provides OpenGL infrastructure, camera, shape system, and shader compilation. Build on top of this.

---

## END OF SPECIFICATION
