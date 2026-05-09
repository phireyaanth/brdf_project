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
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);  // black room: lights are sole illumination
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

    // Lighting setup: warm directional sun + warm-right key + cool-left rim
    // + cool fill from below-front so flat-faced shapes get more BRDF angle
    // variation per face.
    sunLight = DirectionalLight {
            glm::vec3 {-0.3f, -1.0f, -0.2f},
            glm::vec3 {1.0f, 0.95f, 0.9f},
            12.0f
    };

    // Stage-light row: 3 point lights spaced horizontally above the scene,
    // all at the same height and the same depth, like a row of theater spots
    // on a horizontal bar. The showcase-mode "lights follow active shape"
    // offset keeps this rig centered on whichever shape you're focused on.
    pointLights = {
            PointLight {glm::vec3 {-3.0f, 3.0f, 5.0f},  glm::vec3 {1.0f, 0.6f, 0.3f}, 8.0f},  // left,   warm orange (interactive)
            PointLight {glm::vec3 { 0.0f, 3.0f, 5.0f},  glm::vec3 {0.3f, 0.6f, 1.0f}, 6.0f},  // center, cool blue
            PointLight {glm::vec3 { 3.0f, 3.0f, 5.0f},  glm::vec3 {0.7f, 0.9f, 1.0f}, 6.0f},  // right,  cool sky
    };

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
        "BRDFDatabase/brdfs/chrome.binary",                  // [3] teapot       (top-right) - same chrome as the sphere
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

    // In showcase mode the lights "follow" the active shape - we offset each
    // point-light position by the shape's world center so the rig's relative
    // geometry matches what it would be at the origin in grid mode. The
    // directional sun is direction-only and needs no offset.
    glm::vec3 lightOffset {0.0f};
    if (activeView != 0)
    {
        lightOffset = kShapeCenters[activeView - 1];
    }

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
            s.setVec3(base + "position", pointLights[i].position + lightOffset);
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

    // Snap camera to a good viewing position when the active view just changed.
    if (needsCameraSnap)
    {
        glm::vec3 target;
        if (activeView == 0)
        {
            // Grid mode: original wide camera position.
            target = glm::vec3 {0.0f, 0.0f, 0.0f};
            camera.position = glm::vec3 {0.0f, 0.0f, 10.0f};
            camera.yaw   = -90.0f;
            camera.pitch =   0.0f;
        }
        else
        {
            target = kShapeCenters[activeView - 1];
            // Showcase camera: a bit further back than the original tight framing,
            // and tilted only slightly downward so the shape sits centered.
            camera.position = target + glm::vec3 {0.0f, 1.0f, 5.0f};
            camera.yaw   = -90.0f;   // looking down -Z
            camera.pitch = -11.0f;   // gentle downward tilt
        }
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
