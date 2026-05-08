#include <string>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "app/App.h"
#include "brdf/MerlBRDF.h"
#include "brdf/MerlTexture.h"
#include "shape/Cube.h"
#include "shape/Cylinder.h"
#include "shape/Line.h"
#include "shape/Mesh.h"
#include "shape/Octahedron.h"
#include "shape/Sphere.h"
#include "shape/Teapot.h"
#include "shape/Tetrahedron.h"
#include "shape/Torus.h"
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

    pointLights = {
            PointLight {glm::vec3 {8.0f, 5.0f, 5.0f},   glm::vec3 {1.0f, 0.6f, 0.3f}, 8.0f},
            PointLight {glm::vec3 {-8.0f, 5.0f, -5.0f}, glm::vec3 {0.3f, 0.6f, 1.0f}, 8.0f},
            PointLight {glm::vec3 {0.0f, -3.0f, 4.0f},  glm::vec3 {0.7f, 0.9f, 1.0f}, 4.0f},
    };

    // 2 x 3 grid of shapes centered on the origin in the xy-plane.
    // Top row (y = +1.5):    Sphere   Cube         Torus
    // Bottom row (y = -1.5): Tetra    Octahedron   Cylinder

    // Phase 10: all 6 shapes render with MERL data via mesh.vert + merl.frag.
    // (Sphere was originally a tess-pipeline shape but Mesa LLVMpipe in this VM
    //  silently drops tess output, so Sphere is now a procedural triangle mesh.)
    // Material assignment per BRDF_PROJECT_SPEC.md §5.
    shapes.emplace_back(
            std::make_unique<Sphere>(
                    pMerlShader.get(),
                    glm::vec3(0.0f, 0.0f, 0.0f),
                    0.7f,
                    glm::vec3(1.0f),  // unused with MERL; kept for ctor signature
                    glm::translate(glm::mat4(1.0f), {-3.0f, 1.5f, 0.0f})
            )
    );

    shapes.emplace_back(
            std::make_unique<Cube>(
                    pMerlShader.get(),
                    "var/cube.txt",
                    glm::scale(
                            glm::translate(glm::mat4(1.0f), {0.0f, 1.5f, 0.0f}),
                            glm::vec3(1.4f)
                    )
            )
    );

    shapes.emplace_back(
            std::make_unique<Torus>(
                    pMerlShader.get(),
                    0.6f,
                    0.22f,
                    32,
                    16,
                    glm::translate(glm::mat4(1.0f), {3.0f, 1.5f, 0.0f})
            )
    );

    shapes.emplace_back(
            std::make_unique<Tetrahedron>(
                    pMerlShader.get(),
                    "var/tetrahedron.txt",
                    glm::scale(
                            glm::translate(glm::mat4(1.0f), {-3.0f, -1.5f, 0.0f}),
                            glm::vec3(1.2f)
                    )
            )
    );

    shapes.emplace_back(
            std::make_unique<Octahedron>(
                    pMerlShader.get(),
                    "var/octahedron.txt",
                    glm::scale(
                            glm::translate(glm::mat4(1.0f), {0.0f, -1.5f, 0.0f}),
                            glm::vec3(0.7f)
                    )
            )
    );

    shapes.emplace_back(
            std::make_unique<Cylinder>(
                    pMerlShader.get(),
                    0.5f,
                    1.4f,
                    32,
                    glm::translate(glm::mat4(1.0f), {3.0f, -1.5f, 0.0f})
            )
    );

    // 7th shape: Newell Utah teapot, procedurally generated from Bezier patches.
    // Newell published the teapot in Z-up coordinates so we rotate -90 deg
    // around X to align with our Y-up scene. Sits below the 2x3 grid as a
    // hero piece showing how a measured BRDF varies across rich curvature
    // (body / spout / handle / lid all at different orientations).
    {
        glm::mat4 teapotModel =
                glm::translate(glm::mat4(1.0f), {0.0f, -3.7f, 0.0f}) *
                glm::rotate(glm::mat4(1.0f), -glm::half_pi<float>(),
                            glm::vec3(1.0f, 0.0f, 0.0f)) *
                glm::scale(glm::mat4(1.0f), glm::vec3(0.4f));
        shapes.emplace_back(
                std::make_unique<Teapot>(pMerlShader.get(), teapotModel, 12)
        );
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
        "BRDFDatabase/brdfs/chrome.binary",                  // sphere
        "BRDFDatabase/brdfs/specular-blue-phenolic.binary",  // cube
        "BRDFDatabase/brdfs/red-plastic.binary",             // torus
        "BRDFDatabase/brdfs/pearl-paint.binary",             // tetrahedron
        "BRDFDatabase/brdfs/green-acrylic.binary",           // octahedron
        "BRDFDatabase/brdfs/two-layer-silver.binary",        // cylinder
        "BRDFDatabase/brdfs/pure-rubber.binary",             // teapot - vivid red rubber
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

    auto uploadLitShaderUniforms = [&](Shader & s) {
        s.use();
        s.setMat4("view", view);
        s.setMat4("projection", projection);
        s.setVec3("viewPos", camera.position);
        s.setVec3("ambientColor", ambientColor);

        s.setVec3("sunLight.direction", sunLight.direction);
        s.setVec3("sunLight.color", sunLight.color);
        s.setFloat("sunLight.intensity", sunLight.intensity);

        s.setInt("numPointLights", static_cast<int>(pointLights.size()));
        for (std::size_t i = 0; i < pointLights.size(); ++i)
        {
            std::string base = "pointLights[" + std::to_string(i) + "].";
            s.setVec3(base + "position", pointLights[i].position);
            s.setVec3(base + "color", pointLights[i].color);
            s.setFloat(base + "intensity", pointLights[i].intensity);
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

    // Render. For shapes with an assigned MERL material, bind its 3D texture
    // to unit 0 before issuing the draw call.
    for (std::size_t i = 0; i < shapes.size(); ++i)
    {
        if (i < merlTextures.size() && merlTextures[i])
        {
            merlTextures[i]->bind(0);
        }
        shapes[i]->render(t);
    }
}
