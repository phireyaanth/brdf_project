#include <string>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "app/App.h"
#include "brdf/MerlBRDF.h"
#include "brdf/MerlTexture.h"
#include "shape/CinquefoilKnot.h"
#include "shape/Cube.h"
#include "shape/Cylinder.h"
#include "shape/Line.h"
#include "shape/Mesh.h"
#include "shape/MobiusStrip.h"
#include "shape/Octahedron.h"
#include "shape/Pedestal.h"
#include "shape/RoundedCube.h"
#include "shape/Sphere.h"
#include "shape/Teapot.h"
#include "shape/Tetrahedron.h"
#include "shape/Torus.h"
#include "shape/TrefoilKnot.h"
#include "util/Shader.h"


App & App::getInstance()
{
    static App instance;
    return instance;
}


void App::run()
{
    while (!glfwWindowShouldClose(pWindow))
    {
        // Per-frame logic
        perFrameTimeLogic(pWindow);
        processKeyInput(pWindow);

        // Send render commands to OpenGL server
        // clearColor is set per-view in render() so each showcase shape gets
        // its own backdrop ("own world" feel). Grid view falls back to black.
        glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        render();

        // Check and call events and swap the buffers
        glfwSwapBuffers(pWindow);
        glfwPollEvents();
    }
}


void App::cursorPosCallback(GLFWwindow * window, double xpos, double ypos)
{
    App & app = *reinterpret_cast<App *>(glfwGetWindowUserPointer(window));

    app.mousePos.x = xpos;
    app.mousePos.y = App::kWindowHeight - ypos;

    if (app.mousePressed)
    {
        // Note: Must calculate offset first, then update lastMouseLeftPressPos.
        glm::dvec2 offset = app.mousePos - app.lastMouseLeftPressPos;
        app.lastMouseLeftPressPos = app.mousePos;
        app.camera.processMouseMovement(offset.x, offset.y);
    }
}


void App::framebufferSizeCallback(GLFWwindow * window, int width, int height)
{
    glViewport(0, 0, width, height);
}


void App::keyCallback(GLFWwindow * window, int key, int scancode, int action, int mods)
{

}


void App::mouseButtonCallback(GLFWwindow * window, int button, int action, int mods)
{
    App & app = *reinterpret_cast<App *>(glfwGetWindowUserPointer(window));

    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        if (action == GLFW_PRESS)
        {
            app.mousePressed = true;
            app.lastMouseLeftClickPos = app.mousePos;
            app.lastMouseLeftPressPos = app.mousePos;
        }
        else if (action == GLFW_RELEASE)
        {
            app.mousePressed = false;
        }
    }
}


void App::scrollCallback(GLFWwindow * window, double xoffset, double yoffset)
{
    App & app = *reinterpret_cast<App *>(glfwGetWindowUserPointer(window));
    app.camera.processMouseScroll(yoffset);
}


void App::perFrameTimeLogic(GLFWwindow * window)
{
    App & app = *reinterpret_cast<App *>(glfwGetWindowUserPointer(window));

    double currentFrame = glfwGetTime();
    app.timeElapsedSinceLastFrame = currentFrame - app.lastFrameTimeStamp;
    app.lastFrameTimeStamp = currentFrame;
}


void App::processKeyInput(GLFWwindow * window)
{
    // Camera control
    App & app = *reinterpret_cast<App *>(glfwGetWindowUserPointer(window));

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
        app.camera.processKeyboard(Camera::kLeft, app.timeElapsedSinceLastFrame);
    }

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
        app.camera.processKeyboard(Camera::kRight, app.timeElapsedSinceLastFrame);
    }

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        app.camera.processKeyboard(Camera::kBackWard, app.timeElapsedSinceLastFrame);
    }

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
        app.camera.processKeyboard(Camera::kForward, app.timeElapsedSinceLastFrame);
    }

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    {
        app.camera.processKeyboard(Camera::kUp, app.timeElapsedSinceLastFrame);
    }

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        app.camera.processKeyboard(Camera::kDown, app.timeElapsedSinceLastFrame);
    }

    // F1..F4: toggle individual lights on/off (press-edge debounced).
    auto handleFKey = [&](int key, bool & prev, bool & flag) {
        bool down = glfwGetKey(window, key) == GLFW_PRESS;
        if (down && !prev) flag = !flag;
        prev = down;
    };
    handleFKey(GLFW_KEY_F1, app.prevF1, app.sunEnabled);
    handleFKey(GLFW_KEY_F2, app.prevF2, app.point0Enabled);
    handleFKey(GLFW_KEY_F3, app.prevF3, app.point1Enabled);
    handleFKey(GLFW_KEY_F4, app.prevF4, app.point2Enabled);

    // Showcase mode: number keys 0..7 toggle grid (0) vs single-shape view (1..7).
    // Only register the change on a key transition so holding the key down
    // doesn't repeatedly snap the camera every frame.
    {
        constexpr int kFirstKey = GLFW_KEY_0;
        constexpr int kLastKey  = GLFW_KEY_7;
        for (int k = kFirstKey; k <= kLastKey; ++k)
        {
            if (glfwGetKey(window, k) == GLFW_PRESS)
            {
                int desired = k - GLFW_KEY_0;
                if (desired != app.activeView)
                {
                    app.activeView = desired;
                    app.needsCameraSnap = true;
                }
                break;
            }
        }
    }

    // Phase 11: move pointLights[0] (warm) with I/K (z), J/L (x), U/O (y).
    if (!app.pointLights.empty())
    {
        const float kLightSpeed = 4.0f;
        float dl = kLightSpeed * static_cast<float>(app.timeElapsedSinceLastFrame);
        glm::vec3 & p = app.pointLights[0].position;
        if (glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS) p.z -= dl;  // forward (away from camera)
        if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) p.z += dl;  // backward (toward camera)
        if (glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS) p.x -= dl;  // left
        if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) p.x += dl;  // right
        if (glfwGetKey(window, GLFW_KEY_U) == GLFW_PRESS) p.y += dl;  // up
        if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) p.y -= dl;  // down
    }
}


App::~App() = default;


App::App() : Window(kWindowWidth, kWindowHeight, kWindowName, nullptr, nullptr)
{
    // GLFW boilerplate.
    glfwSetWindowUserPointer(pWindow, this);
    glfwSetCursorPosCallback(pWindow, cursorPosCallback);
    glfwSetFramebufferSizeCallback(pWindow, framebufferSizeCallback);
    glfwSetKeyCallback(pWindow, keyCallback);
    glfwSetMouseButtonCallback(pWindow, mouseButtonCallback);
    glfwSetScrollCallback(pWindow, scrollCallback);

    // Global OpenGL pipeline settings
    glViewport(0, 0, kWindowWidth, kWindowHeight);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glLineWidth(2.0f);
    glPointSize(1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);  // request driver-side MSAA

    initializeShadersAndObjects();
}


void App::initializeShadersAndObjects()
{
    pLineShader = std::make_unique<Shader>("src/shader/line.vert.glsl",
                                           "src/shader/line.frag.glsl");

    pMeshShader = std::make_unique<Shader>("src/shader/mesh.vert.glsl",
                                           "src/shader/phong.frag.glsl");

    pSphereShader = std::make_unique<Shader>("src/shader/sphere.vert.glsl",
                                             "src/shader/sphere.tesc.glsl",
                                             "src/shader/sphere.tese.glsl",
                                             "src/shader/phong.frag.glsl");

    pMerlShader  = std::make_unique<Shader>("src/shader/mesh.vert.glsl",
                                            "src/shader/merl.frag.glsl");

    // Sphere uses the tessellation pipeline; reuse the existing tess shaders
    // and just swap the fragment stage to merl.frag.glsl.
    pSphereMerlShader = std::make_unique<Shader>("src/shader/sphere.vert.glsl",
                                                 "src/shader/sphere.tesc.glsl",
                                                 "src/shader/sphere.tese.glsl",
                                                 "src/shader/merl.frag.glsl");

    // Per-view environments (Phase 12): each showcase shape gets its own
    // sun + point-rig + ambient + background + camera so it feels like its
    // own little showroom. Light positions are absolute world coords; each
    // env's rig is built around the shape's world center.
    //
    // Shape world centers (must match kShapeCenters in render()):
    //   [0] sphere     (-3.0, 1.5, 0.0)
    //   [1] roundedCube(-1.0, 1.5, 0.0)
    //   [2] torus      ( 1.0, 1.5, 0.0)
    //   [3] teapot     ( 3.0, 1.5, 0.0)
    //   [4] trefoil    (-3.0,-1.5, 0.0)
    //   [5] cinquefoil ( 0.0,-1.5, 0.0)
    //   [6] cylinder   ( 3.0,-1.5, 0.0)

    // Grid view (key 0): the original neutral 3-light theater rig + black room.
    gridEnvironment = Environment {
            DirectionalLight {
                    glm::vec3 {-0.3f, -1.0f, -0.2f},
                    glm::vec3 { 1.0f,  0.95f, 0.9f},
                    12.0f
            },
            {
                    PointLight {glm::vec3 {-3.0f, 3.0f, 5.0f}, glm::vec3 {1.0f, 0.6f, 0.3f}, 8.0f},
                    PointLight {glm::vec3 { 0.0f, 3.0f, 5.0f}, glm::vec3 {0.3f, 0.6f, 1.0f}, 6.0f},
                    PointLight {glm::vec3 { 3.0f, 3.0f, 5.0f}, glm::vec3 {0.7f, 0.9f, 1.0f}, 6.0f},
            },
            glm::vec3 {0.02f, 0.02f, 0.02f},
            glm::vec3 {0.0f,  0.0f,  0.0f},   // black room
            glm::vec3 {0.0f,  0.0f,  10.0f},  // wide camera
            -90.0f,
            0.0f,
    };

    // Helper: build a 3-point rig around a shape's world center using
    // (x, y, z) offsets. Sun direction is absolute; ambient is plain RGB.
    auto makeEnv = [](glm::vec3 center,
                      DirectionalLight sun,
                      std::array<PointLight, 3> rigRelative,
                      glm::vec3 ambient,
                      glm::vec3 bg,
                      float pitch = -11.0f,
                      glm::vec3 camOffset = {0.0f, 1.0f, 5.0f}) {
        std::vector<PointLight> abs;
        abs.reserve(3);
        for (auto & pl : rigRelative)
        {
            abs.push_back(PointLight {pl.position + center, pl.color, pl.intensity});
        }
        return Environment {
                sun, std::move(abs), ambient, bg,
                center + camOffset, -90.0f, pitch
        };
    };

    // Shared white 3-point rig + white sun (mirrors the teapot's setup).
    // Per-shape backgrounds and ambients are kept distinct.
    const DirectionalLight kWhiteSun {{-0.3f, -1.0f, -0.2f}, {1.0f, 1.0f, 1.0f}, 10.0f};
    const std::array<PointLight, 3> kWhiteRig {
            PointLight {{ 0.0f, 4.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, 8.0f},   // top
            PointLight {{-4.0f, 0.5f, 2.0f}, {1.0f, 1.0f, 1.0f}, 7.0f},   // left
            PointLight {{ 4.0f, 0.5f, 2.0f}, {1.0f, 1.0f, 1.0f}, 7.0f},   // right
    };

    // [0] Sphere - chrome (mirror): white rig on dark slate-blue.
    shapeEnvironments[0] = makeEnv(
            {-3.0f, 1.5f, 0.0f},
            kWhiteSun, kWhiteRig,
            {0.02f, 0.02f, 0.04f},
            {0.04f, 0.05f, 0.10f}             // dark slate-blue
    );

    // [1] RoundedCube - specular-blue-phenolic: white rig on warm coal.
    shapeEnvironments[1] = makeEnv(
            {-1.0f, 1.5f, 0.0f},
            kWhiteSun, kWhiteRig,
            {0.03f, 0.02f, 0.02f},
            {0.10f, 0.05f, 0.03f}             // warm coal
    );

    // [2] Torus - red plastic: white rig on deep crimson.
    shapeEnvironments[2] = makeEnv(
            {1.0f, 1.5f, 0.0f},
            kWhiteSun, kWhiteRig,
            {0.04f, 0.01f, 0.01f},
            {0.12f, 0.02f, 0.03f}             // deep crimson
    );

    // [3] Teapot - brass: white rig on dark slate-blue.
    shapeEnvironments[3] = makeEnv(
            {3.0f, 1.5f, 0.0f},
            kWhiteSun, kWhiteRig,
            {0.02f, 0.02f, 0.04f},
            {0.04f, 0.05f, 0.10f},            // dark slate-blue
            -8.0f                             // teapot extends upward; less downward tilt
    );

    // [4] TrefoilKnot - pearl-paint: white rig on deep teal.
    shapeEnvironments[4] = makeEnv(
            {-3.0f, -1.5f, 0.0f},
            kWhiteSun, kWhiteRig,
            {0.02f, 0.03f, 0.03f},
            {0.02f, 0.08f, 0.08f}             // deep teal
    );

    // [5] CinquefoilKnot - green acrylic: white rig on forest-dark.
    shapeEnvironments[5] = makeEnv(
            {0.0f, -1.5f, 0.0f},
            kWhiteSun, kWhiteRig,
            {0.02f, 0.04f, 0.02f},
            {0.02f, 0.08f, 0.04f}             // forest dark
    );

    // [6] Cylinder - two-layer-silver: white rig on deep navy.
    shapeEnvironments[6] = makeEnv(
            {3.0f, -1.5f, 0.0f},
            kWhiteSun, kWhiteRig,
            {0.02f, 0.02f, 0.04f},
            {0.02f, 0.04f, 0.10f}             // deep navy
    );

    // Seed the active lighting members from the grid env. render() copies the
    // active env into these on every view change (keys 0..7).
    sunLight     = gridEnvironment.sun;
    pointLights  = gridEnvironment.pointLights;
    ambientColor = gridEnvironment.ambientColor;
    clearColor   = gridEnvironment.backgroundColor;

    // 4 + 3 layout (user-requested):
    //   Top row    (y = +1.5):  Sphere    RoundedCube  Torus    Cylinder
    //   Bottom row (y = -1.5):  Trefoil   Cinquefoil   Teapot
    // All 7 shapes use measured MERL BRDFs via mesh.vert + merl.frag.

    // [0] Sphere - chrome
    shapes.emplace_back(
            std::make_unique<Sphere>(
                    pMerlShader.get(),
                    glm::vec3(0.0f, 0.0f, 0.0f),
                    0.7f,
                    glm::vec3(1.0f),
                    glm::translate(glm::mat4(1.0f), {-3.0f, 1.5f, 0.0f})
            )
    );

    // [1] RoundedCube - blue phenolic
    shapes.emplace_back(
            std::make_unique<RoundedCube>(
                    pMerlShader.get(),
                    glm::scale(
                            glm::translate(glm::mat4(1.0f), {-1.0f, 1.5f, 0.0f}),
                            glm::vec3(0.7f)
                    ),
                    0.45f,
                    64, 64
            )
    );

    // [2] Torus - red plastic
    shapes.emplace_back(
            std::make_unique<Torus>(
                    pMerlShader.get(),
                    0.6f,
                    0.22f,
                    32,
                    16,
                    glm::translate(glm::mat4(1.0f), {1.0f, 1.5f, 0.0f})
            )
    );

    // [3] Teapot - two-layer gold (TOP row's right slot - swapped with cylinder).
    // Origin lowered so the body center sits at y=1.5 like the other top-row shapes.
    {
        glm::mat4 teapotModel =
                glm::translate(glm::mat4(1.0f), {3.0f, 0.75f, 0.0f}) *
                glm::rotate(glm::mat4(1.0f), -glm::half_pi<float>(),
                            glm::vec3(1.0f, 0.0f, 0.0f)) *
                glm::scale(glm::mat4(1.0f), glm::vec3(0.5f));
        shapes.emplace_back(
                std::make_unique<Teapot>(pMerlShader.get(), teapotModel, 12)
        );
    }

    // [4] TrefoilKnot - pearl paint
    shapes.emplace_back(
            std::make_unique<TrefoilKnot>(
                    pMerlShader.get(),
                    glm::scale(
                            glm::translate(glm::mat4(1.0f), {-3.0f, -1.5f, 0.0f}),
                            glm::vec3(0.7f)
                    ),
                    1.0f,
                    0.2f,
                    256, 24,
                    2, 3
            )
    );

    // [5] CinquefoilKnot - green acrylic
    shapes.emplace_back(
            std::make_unique<CinquefoilKnot>(
                    pMerlShader.get(),
                    glm::scale(
                            glm::translate(glm::mat4(1.0f), {0.0f, -1.5f, 0.0f}),
                            glm::vec3(0.6f)
                    ),
                    1.0f,
                    0.28f,
                    256, 24
            )
    );

    // [6] Cylinder - two-layer silver (BOTTOM row's right slot - swapped with teapot)
    shapes.emplace_back(
            std::make_unique<Cylinder>(
                    pMerlShader.get(),
                    0.5f,
                    1.4f,
                    32,
                    glm::translate(glm::mat4(1.0f), {3.0f, -1.5f, 0.0f})
            )
    );

    // Showcase-mode pedestal: a small white-acrylic disk rendered beneath the
    // active shape when the user picks single-shape view (keys 1..7).
    pedestal = std::make_unique<Pedestal>(
            pMerlShader.get(),
            glm::mat4(1.0f),   // model is replaced per-frame in render()
            1.2f, 0.15f, 64
    );
    {
        MerlBRDF pedestalBrdf {"BRDFDatabase/brdfs/white-acrylic.binary"};
        pedestalTexture = std::make_unique<MerlTexture>(pedestalBrdf);
    }

    // Curated 6-material lineup: each one a distinct BRDF family so the scene
    // demonstrates the breadth of measured-reflectance behavior.
    //   chrome                   - pure metallic mirror
    //   specular-blue-phenolic   - lacquered phenolic gloss (sharp peak per face)
    //   red-plastic              - saturated diffuse + crisp specular
    //   pearl-paint              - pearlescent / color-shifting
    //   green-acrylic            - semi-gloss saturated acrylic
    //   two-layer-silver         - silver under clear lacquer (metallic coat)
    static const char * kMerlFiles[7] = {
        "BRDFDatabase/brdfs/chrome.binary",                  // [0] sphere       (top-left)
        "BRDFDatabase/brdfs/specular-blue-phenolic.binary",  // [1] roundedCube  (top)
        "BRDFDatabase/brdfs/red-plastic.binary",             // [2] torus        (top)
        "BRDFDatabase/brdfs/brass.binary",                   // [3] teapot       (top-right) - warm metallic, shiny like chrome but distinct
        "BRDFDatabase/brdfs/pearl-paint.binary",             // [4] trefoil      (bottom-left)
        "BRDFDatabase/brdfs/green-acrylic.binary",           // [5] cinquefoil   (bottom-center)
        "BRDFDatabase/brdfs/two-layer-silver.binary",        // [6] cylinder     (bottom-right)
    };
    merlTextures.resize(shapes.size());
    for (std::size_t i = 0; i < shapes.size(); ++i)
    {
        MerlBRDF brdf {kMerlFiles[i]};
        merlTextures[i] = std::make_unique<MerlTexture>(brdf);
    }
}


void App::render()
{
    auto t = static_cast<float>(timeElapsedSinceLastFrame);

    // Update shader uniforms.
    view = camera.getViewMatrix();
    projection = glm::perspective(glm::radians(camera.zoom),
                                  static_cast<GLfloat>(kWindowWidth) / static_cast<GLfloat>(kWindowHeight),
                                  0.01f,
                                  100.0f);

    pLineShader->use();
    pLineShader->setMat4("view", view);
    pLineShader->setMat4("projection", projection);

    // Shape positions (used by both the lighting offset for showcase mode
    // and the camera-snap logic below). Index aligned with `shapes`.
    static const glm::vec3 kShapeCenters[7] = {
            { -3.0f,  1.5f, 0.0f},   // [0] sphere
            { -1.0f,  1.5f, 0.0f},   // [1] roundedCube
            {  1.0f,  1.5f, 0.0f},   // [2] torus
            // Teapot's model origin is at y=0.75; mesh body extends ~0.75 upward
            // (after -90 X rotation and 0.5 scale), so body center is at y=1.5
            // - same line as the rest of the top row.
            {  3.0f,  1.5f, 0.0f},   // [3] teapot (body center)
            { -3.0f, -1.5f, 0.0f},   // [4] trefoil
            {  0.0f, -1.5f, 0.0f},   // [5] cinquefoil
            {  3.0f, -1.5f, 0.0f},   // [6] cylinder
    };

    // Each view's environment now defines absolute light positions, so we no
    // longer offset by the active shape's center. Apply on view change below.
    auto uploadLitShaderUniforms = [&](Shader & s) {
        s.use();
        s.setMat4("view", view);
        s.setMat4("projection", projection);
        s.setVec3("viewPos", camera.position);
        s.setVec3("ambientColor", ambientColor);

        s.setVec3("sunLight.direction", sunLight.direction);
        s.setVec3("sunLight.color", sunLight.color);
        s.setFloat("sunLight.intensity", sunLight.intensity * (sunEnabled ? 1.0f : 0.0f));

        s.setInt("numPointLights", static_cast<int>(pointLights.size()));
        const bool pointEnabled[3] = {point0Enabled, point1Enabled, point2Enabled};
        for (std::size_t i = 0; i < pointLights.size(); ++i)
        {
            std::string base = "pointLights[" + std::to_string(i) + "].";
            s.setVec3(base + "position", pointLights[i].position);
            s.setVec3(base + "color", pointLights[i].color);
            float intensity = pointLights[i].intensity *
                              ((i < 3 && pointEnabled[i]) ? 1.0f : 0.0f);
            s.setFloat(base + "intensity", intensity);
        }
    };

    uploadLitShaderUniforms(*pMeshShader);
    uploadLitShaderUniforms(*pSphereShader);
    uploadLitShaderUniforms(*pMerlShader);
    uploadLitShaderUniforms(*pSphereMerlShader);
    pMerlShader->use();
    pMerlShader->setInt("merlTexture", 0);
    pSphereMerlShader->use();
    pSphereMerlShader->setInt("merlTexture", 0);

    // (kShapeCenters declared earlier in this function for the lighting offset.)
    // Per-shape pedestal y-offset (relative to shape center) so the disk sits
    // just under the shape's lowest extent. Teapot extends upward from its
    // model origin, so its pedestal sits near center.y.
    static const float kPedestalYOffset[7] = {
            -0.85f,  // sphere     (radius 0.7 + small gap)
            -0.85f,  // roundedCube (radius 0.7 + gap)
            -0.40f,  // torus      (small minor radius)
            -0.65f,  // trefoil
            -1.00f,  // mobius     (large radius)
            -0.85f,  // cylinder
            -0.05f,  // teapot     (extends up from center)
    };

    // View change: apply the active env's full world (lights, ambient, bg,
    // camera). Copying into the live members keeps F1-F4 toggles and the
    // I/J/K/L/U/O interactive light still working on this view's rig.
    if (needsCameraSnap)
    {
        const Environment & env = (activeView == 0)
                ? gridEnvironment
                : shapeEnvironments[activeView - 1];

        sunLight     = env.sun;
        pointLights  = env.pointLights;
        ambientColor = env.ambientColor;
        clearColor   = env.backgroundColor;

        camera.position = env.cameraPosition;
        camera.yaw      = env.cameraYaw;
        camera.pitch    = env.cameraPitch;
        // Refresh cached front/right/up vectors via the public mouse-move hook.
        camera.processMouseMovement(0.0, 0.0);
        // Re-derive view matrix and re-upload to lit shaders for THIS frame.
        view = camera.getViewMatrix();
        auto resetView = [&](Shader & s) { s.use(); s.setMat4("view", view); };
        resetView(*pMeshShader);
        resetView(*pSphereShader);
        resetView(*pMerlShader);
        resetView(*pSphereMerlShader);
        needsCameraSnap = false;
    }

    if (activeView == 0)
    {
        // Grid view: render all shapes (current behavior).
        for (std::size_t i = 0; i < shapes.size(); ++i)
        {
            if (i < merlTextures.size() && merlTextures[i])
            {
                merlTextures[i]->bind(0);
            }
            shapes[i]->render(t);
        }
    }
    else
    {
        // Single-shape view: render only the active shape (no pedestal — the
        // user preferred a clean black-room look without it).
        int idx = activeView - 1;
        if (idx < static_cast<int>(merlTextures.size()) && merlTextures[idx])
        {
            merlTextures[idx]->bind(0);
        }
        shapes[idx]->render(t);
    }
}
